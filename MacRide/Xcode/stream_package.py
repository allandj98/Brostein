"""Package the checked-out DRIV launcher for local development in Xcode."""
from hashlib import sha256
import base64
from io import BytesIO
import json
from pathlib import Path
import plistlib
import re
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BETA2 = "2d8658cd1bc790a0644276e40f0349ec64ab4cd2f03c3f094158ee9554f38798"
GAME = "700f26cd1f0b5da32eeb27a53ff476ceac3fdb7cb85956b338c27403d259b2d0"
SOURCES = (
    "Mac/Live.swift", "Mac/Runtime.swift", "MacRide/Account.swift", "MacRide/App.swift",
    "MacRide/France.swift", "MacRide/Checks.swift", "MacRide/Install.swift", "MacRide/SensorSession.swift",
    "MacRide/Streaming.swift", "MacRide/Trainer.swift",
)
PROJECT = "DRIV.xcodeproj/project.pbxproj"
SCHEME = "DRIV.xcodeproj/xcshareddata/xcschemes/DRIV.xcscheme"


def plain(path: Path) -> bytes:
    if not path.is_file() or path.resolve() != path:
        raise ValueError(f"Expected a regular local file: {path}")
    data = path.read_bytes()
    text = data.decode("utf-8")
    if not text.strip() or any(ord(c) < 32 and c not in "\t\n\r" for c in text):
        raise ValueError(f"Expected non-empty text: {path}")
    return data


def project_manifest(launcher: Path) -> bytes:
    # Read a single pinned resource. Neither the app nor any scripts are extracted.
    archive = launcher.read_bytes()
    if sha256(archive).hexdigest() != BETA2:
        raise ValueError("Mac beta 2 launcher checksum mismatch")
    with ZipFile(BytesIO(archive)) as app:
        data = app.read("DRIV.app/Contents/Resources/project.json")
    game = json.loads(data.decode("utf-8"))
    if game["tag"] != "mac-ride-beta-2" or game["sha256"] != GAME or len(set(game["ids"])) != 19:
        raise ValueError("Unexpected Unreal project")
    return data


def sources():
    files = {"Sources/" + Path(path).name: plain(ROOT / path) for path in SOURCES}
    files["Info.plist"] = plain(ROOT / "MacRide/Info.plist")
    info = plistlib.loads(files["Info.plist"])
    if (info["CFBundleShortVersionString"], info["CFBundleVersion"]) != ("0.5.3", "5"):
        raise ValueError("Expected Mac beta 5")
    files["LES-MEG.txt"] = plain(HERE / "LES-MEG-5.txt")
    for name, signature in (("Brostein.icns", b"icns"), ("Tempo.png", b"\x89PNG\r\n\x1a\n")):
        contents = base64.b64decode(b"".join(plain(HERE / (name + ".b64")).split()), validate=True)
        if not contents.startswith(signature):
            raise ValueError("Invalid branding resource " + name)
        files[name] = contents
    files[PROJECT] = plain(HERE / PROJECT)
    project = files[PROJECT].decode("utf-8")
    if any(marker in project for marker in ("PBXShellScriptBuildPhase", "PBXBuildRule", "shellScript",
                                            "XCRemoteSwiftPackageReference", "PBXLegacyTarget")):
        raise ValueError("Unexpected Xcode build action or dependency")
    listed = re.findall(r'\bpath\s*=\s*"?([\w-]+\.swift)"?\s*;', project)
    if sorted(listed) != sorted(Path(path).name for path in SOURCES):
        raise ValueError("Swift sources and Xcode project disagree")
    files[SCHEME] = plain(HERE / SCHEME)
    if ET.fromstring(files[SCHEME]).findall(".//ExecutionAction"):
        raise ValueError("Unexpected scheme action")
    return files


def package(launcher: Path, out: Path, resources: Path):
    manifest = project_manifest(launcher)
    files = sources()
    files["project.json"] = manifest
    files["France.json"] = plain(resources / "France.json")
    france = json.loads(files["France.json"])
    package = france["package"]
    asset = resources / "Brostein-France-049.zip"
    if (package["tag"] != "mac-ride-beta-5" or len(france["cards"]) != 16 or
            len(set(package["ids"])) != 28 or package["size"] != asset.stat().st_size or
            package["sha256"] != sha256(asset.read_bytes()).hexdigest()):
        raise ValueError("France project and launcher metadata disagree")
    resources.mkdir(parents=True, exist_ok=True)
    out.parent.mkdir(parents=True, exist_ok=True)
    dest = resources / "project.json"
    if dest.exists() or dest.is_symlink():
        raise FileExistsError(dest)
    with ZipFile(out, "x") as z:
        for path, data in sorted(files.items()):
            item = ZipInfo("DRIV/" + path)
            item.create_system = 3
            item.external_attr = 0o100644 << 16
            z.writestr(item, data, compress_type=ZIP_DEFLATED)
    with ZipFile(out) as z:
        if z.testzip() or set(z.namelist()) != {"DRIV/" + name for name in files}:
            raise ValueError("Xcode archive verification failed")
        for path, data in files.items():
            if z.read("DRIV/" + path) != data:
                raise ValueError("Xcode source mismatch " + path)
    with dest.open("xb") as stream:
        stream.write(manifest)
    for name in ("Brostein.icns", "Tempo.png"):
        with (resources / name).open("xb") as stream:
            stream.write(files[name])
    print("PASS beta 5 Xcode sources and artwork,", len(files), "non-executable files,", out.stat().st_size, "bytes")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit("Usage: stream_package.py BETA2_LAUNCHER_ZIP DRIV_XCODE_ZIP RESOURCE_DIRECTORY")
    package(*(Path(arg) for arg in sys.argv[1:]))
