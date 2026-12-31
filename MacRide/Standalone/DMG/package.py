"""Package a signed Brostein.app without modifying its contents."""
from hashlib import file_digest
from pathlib import Path
from tempfile import TemporaryDirectory
import os
import plistlib
import subprocess
import sys

try:
    import dmgbuild
    from ds_store import DSStore
except ImportError as error:
    raise SystemExit("Install DMG tools in your build environment with "
                     "python3 -m pip install -r MacRide/Standalone/DMG/requirements.txt") from error

HERE = Path(__file__).resolve().parent
POSITIONS = {"Brostein.app": (175, 271), "Applications": (505, 271)}
NAME = "Brostein-Mac-Pilot.dmg"


def run(*command):
    subprocess.run(command, check=True)


def check_app(app):
    run("codesign", "--verify", "--deep", "--strict", app)
    info = plistlib.loads((app / "Contents/Info.plist").read_bytes())
    if info.get("CFBundleIconFile") != "Brostein.icns":
        raise ValueError("Missing Brostein icon declaration")
    icon = app / "Contents/Resources/Brostein.icns"
    if not icon.read_bytes().startswith(b"icns"):
        raise ValueError("Invalid Brostein icon")
    return icon


def verify(image, mount, icon):
    run("hdiutil", "verify", "-quiet", image)
    run("hdiutil", "attach", "-quiet", "-readonly", "-nobrowse", "-mountpoint", mount, image)
    try:
        app_icon = check_app(mount / "Brostein.app")
        if not (app_icon.read_bytes() == icon.read_bytes() == (mount / ".VolumeIcon.icns").read_bytes()):
            raise ValueError("Volume and app icons must match")
        if os.readlink(mount / "Applications") != "/Applications":
            raise ValueError("Invalid Applications shortcut")
        with DSStore.open(str(mount / ".DS_Store"), "r") as store:
            if any(store[name]["Iloc"] != pos for name, pos in POSITIONS.items()):
                raise ValueError("Unexpected Finder layout")
            if store["."]["icvp"]["backgroundType"] != 2 or not (mount / ".background.tiff").is_file():
                raise ValueError("Missing Retina installation background")
    finally:
        run("hdiutil", "detach", "-quiet", mount)


def package(app):
    if app.name != "Brostein.app":
        raise ValueError("Expected Brostein.app")
    output = app.parent / NAME
    checksum = output.with_suffix(".sha256")
    if output.exists() or checksum.exists():
        raise FileExistsError("Use a new output folder")
    icon = check_app(app)
    with TemporaryDirectory(dir=app.parent) as work:
        image = Path(work) / NAME
        # Finder includes the 32-point title bar in the saved window height.
        dmgbuild.build_dmg(str(image), "Brostein", settings={
            "format": "UDZO",
            "files": [str(app)],
            "symlinks": {"Applications": "/Applications"},
            "icon": str(icon),
            "background": str(HERE / "install.png"),
            "icon_locations": POSITIONS,
            "window_rect": ((150, 140), (680, 440 + 32)),
            "icon_size": 108,
            "text_size": 14,
        })
        run("xcrun", "swift", HERE / "Icon.swift", icon, image)
        mount = Path(work) / "mounted"
        mount.mkdir()
        verify(image, mount, icon)
        with image.open("rb") as stream:
            digest = file_digest(stream, "sha256").hexdigest()
        image.rename(output)
        checksum.write_text(f"{digest}  {NAME}\n", encoding="ascii")
        print(f"Verified {output}")


if __name__ == "__main__":
    if sys.argv[1:] == ["--check-tools"]:
        sys.exit(0)
    if len(sys.argv) != 2:
        raise SystemExit("Usage: package.py /path/to/Brostein.app")
    package(Path(sys.argv[1]).resolve(strict=True))
