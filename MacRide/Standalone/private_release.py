"""Build, sign and notarize a private Mac ZIP. Never publishes or installs it."""
import argparse
from hashlib import file_digest
import json
import os
from pathlib import Path
import platform
import plistlib
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.dont_write_bytecode = True
from rooms_catalog import catalog

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
HELPER = Path("Contents/Helpers/DrivOslo.app")
ZIP = "Brostein-0.5.2.0-Mac-arm64.zip"
MACH = {bytes.fromhex(n) for n in ("feedface", "cefaedfe", "feedfacf", "cffaedfe",
                                   "cafebabe", "bebafeca", "cafebabf", "bfbafeca")}


def check(condition, message):
    if not condition:
        raise ValueError(message)


def run(*args, capture=False):
    # System tools only. Do not inject PATH lookups into signing commands.
    binary = "/usr/sbin/spctl" if args[0] == "spctl" else "/usr/bin/" + args[0]
    result = subprocess.run([binary, *args[1:]], cwd=REPO,
                            capture_output=capture, text=True, check=True)
    if capture:
        return result.stdout + (result.stderr if args[0] == "codesign" else "")


def endpoint(env):
    host = env.get("BROSTEIN_ROOM_HOST", "").lower()
    check(re.fullmatch(r"[a-z0-9.-]+", host) and "." in host and
          not host.endswith((".localhost", ".invalid", ".example", ".test", ".local")) and
          not re.fullmatch(r"[0-9.]+", host), "Set BROSTEIN_ROOM_HOST to the private server DNS name.")
    port = int(env.get("BROSTEIN_ROOM_PORT", "45670"))
    catalog({"files": [], "routes": []}, host, port)
    return host, port


def validate(app, revision, host, port):
    info = plistlib.loads((app / "Contents/Info.plist").read_bytes())
    for key, expected in {"CFBundleIdentifier": "no.driv.mac.brostein.pilot",
                          "CFBundleExecutable": "Brostein", "CFBundleShortVersionString": "0.5.2",
                          "CFBundleVersion": "502.0", "LSMinimumSystemVersion": "14.0"}.items():
        check(info.get(key) == expected, "Unexpected app " + key)
    for file in (Path("Contents/MacOS/Brostein"), HELPER / "Contents/MacOS/DrivOslo"):
        check((app / file).is_file(), "Missing executable " + str(file))
    resources = app / "Contents/Resources"
    routes = json.loads((resources / "Routes/manifest.json").read_bytes())
    rooms = json.loads((resources / "Rooms.json").read_bytes())
    check(routes.get("source") == revision and not routes.get("remote"), "Expected this checkout's offline build.")
    check(len(routes["routes"]) == 67 and "tryvann" in rooms["courses"] and
          rooms == catalog(routes, host, port), "Different room endpoint, routes or revisions.")
    check(not ((resources / "TestBackend.json").exists() and (resources / "WebsiteClient.json").exists()),
          "Mixed account environments.")


def targets(root):
    # Sign leaves before containers. Symlink aliases in versioned frameworks
    # already point to these leaves. Never follow aliases outside the package.
    items = []
    for path in root.rglob("*"):
        if path.is_symlink():
            check(not os.path.isabs(os.readlink(path)) and path.resolve(strict=True).is_relative_to(root),
                  "External or absolute symlink in app.")
        elif path.is_dir():
            if path.suffix in (".app", ".framework", ".xpc", ".appex", ".plugin") or (
                    path.suffix == ".bundle" and (path / "Contents/MacOS").is_dir()):
                items.append(path)
        elif path.is_file():
            # Unreal also embeds executables without a file extension.
            with path.open("rb") as handle:
                if handle.read(4) in MACH:
                    items.append(path)
        else:
            raise ValueError("Unsupported filesystem object in app.")
    # A bundle's executable is signed when its container is sealed.
    main = {root / "Contents/MacOS/Brostein", root / HELPER / "Contents/MacOS/DrivOslo"}
    return sorted(set(items) - main, key=lambda p: (-len(p.parts), str(p))) + [root]


def sign(app, identity):
    for target in targets(app):
        options = []
        if target == app / HELPER:
            options = ["--entitlements", HERE / "Game.entitlements"]
        run("codesign", "--force", "--options", "runtime", "--timestamp", "--sign", identity,
            *options, target)


def verify(app, team):
    run("codesign", "--verify", "--deep", "--strict", "--all-architectures", app)
    for target, executable in [(app, "Brostein"), (app / HELPER, "DrivOslo")]:
        run("xcrun", "lipo", target / "Contents/MacOS" / executable, "-verify_arch", "arm64")
        data = run("codesign", "--display", "--verbose=4", "--arch", "arm64", target, capture=True)
        check("TeamIdentifier=" + team in data.splitlines() and
              "Authority=Developer ID Application: " in data and "Timestamp=" in data and
              re.search(r"CodeDirectory .*flags=.*runtime", data), "Invalid Developer ID signature.")
    entitlements = run("codesign", "--display", "--entitlements", "-", "--xml", app / HELPER, capture=True)
    check("<?xml" in entitlements and "</plist>" in entitlements, "Missing helper sandbox.")
    embedded = entitlements[entitlements.index("<?xml"):entitlements.index("</plist>") + 8]
    check(plistlib.loads(embedded.encode()) == plistlib.loads((HERE / "Game.entitlements").read_bytes()),
          "Unexpected Unreal helper permissions.")


def distribute(source, out, identity, profile, revision, host, port, *, sparkle=None):
    team = identity[-11:-1]
    validate(source, revision, host, port)
    run("codesign", "--verify", "--deep", "--strict", source)
    with TemporaryDirectory(dir=out) as folder:
        stage = Path(folder)
        app = stage / "Brostein.app"
        run("ditto", source, app)
        if sparkle:
            import updates
            signing_key = updates.configure(app, sparkle)
        elif (app / "Contents/Frameworks/Sparkle.framework").exists():
            raise ValueError("The updater must be configured before distribution")
        sign(app, identity)
        verify(app, team)
        submission = stage / "submit.zip"
        run("ditto", "-c", "-k", "--keepParent", app, submission)
        result = json.loads(run("xcrun", "notarytool", "submit", submission, "--wait",
                                "--keychain-profile", profile, "--output-format", "json", capture=True))
        print("Apple", result.get("id"), result.get("status"))
        check(result.get("status") == "Accepted", "Not accepted. Inspect the submission using notarytool log.")
        run("xcrun", "stapler", "staple", app)
        delivery = stage / "Delivery"
        delivery.mkdir()
        archive = delivery / ZIP
        run("ditto", "-c", "-k", "--keepParent", app, archive)
        run("ditto", "-x", "-k", archive, stage / "verify")
        final = stage / "verify/Brostein.app"
        validate(final, revision, host, port)
        verify(final, team)
        run("xcrun", "stapler", "validate", final)
        run("syspolicy_check", "distribution", final)
        run("spctl", "--assess", "--type", "execute", "--verbose=4", final)
        with archive.open("rb") as handle:
            digest = file_digest(handle, "sha256").hexdigest()
        (delivery / "SHA256SUMS.txt").write_text(f"{digest}  {ZIP}\n", encoding="ascii")
        if sparkle:
            info = plistlib.loads((final / "Contents/Info.plist").read_bytes())
            check(info["SUPublicEDKey"] == signing_key, "Unexpected Sparkle key")
            signer = [sparkle / "bin/sign_update", "--account", updates.ACCOUNT]
            updates.feed(archive, info, revision, signer)
        delivery.rename(out / "Delivery")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--identity", required=True)
    parser.add_argument("--profile", required=True, help="Existing notarytool Keychain profile name")
    parser.add_argument("--submit-to-apple", required=True, action="store_true")
    args = parser.parse_args()
    check(sys.platform == "darwin" and platform.machine() == "arm64", "Use an Apple Silicon Mac.")
    check(re.fullmatch(r"Developer ID Application: .+ \([A-Z0-9]{10}\)", args.identity), "Invalid Developer ID.")
    check(args.profile.strip() and not args.profile.startswith("-"), "Missing Keychain profile.")
    host, port = endpoint(os.environ)
    out = args.output.resolve()
    check(not args.output.is_symlink() and not out.exists() and not out.is_relative_to(REPO),
          "Use a fresh output path outside the repository.")
    check('"' + args.identity + '"' in run("security", "find-identity", "-v", "-p", "codesigning", capture=True),
          "Signing identity not found in Keychain.")
    revision = run("git", "rev-parse", "HEAD", capture=True).strip()
    check(not run("git", "status", "--porcelain", capture=True), "Use a clean checkout of the reviewed commit.")
    os.environ.update(PYTHONDONTWRITEBYTECODE="1", BROSTEIN_ROOM_HOST=host)
    subprocess.run(["/bin/bash", HERE / "Tests/Verify051.sh", args.engine.resolve(strict=True), out],
                   check=True, cwd=REPO)
    check(revision == run("git", "rev-parse", "HEAD", capture=True).strip() and
          not run("git", "status", "--porcelain", capture=True), "Checkout changed during the build.")
    distribute(out / "build/release/Brostein.app", out, args.identity, args.profile, revision, host, port)
    print("Verified private archive", out / "Delivery" / ZIP)


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        sys.exit(f"Stopped at {Path(error.cmd[0]).name} (exit {error.returncode}). No verified package.")
    except (OSError, ValueError, KeyError, plistlib.InvalidFileException) as error:
        sys.exit(str(error))
