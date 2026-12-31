"""Build the Mac icon, or refresh the checked-in Windows ICO on a Mac."""
import argparse
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

SOURCE = Path(__file__).resolve().with_name("Brostein.png")
WINDOWS = SOURCE.parent.parent / "DRIV-Start/Modell/DRIV.ico"


def resize(size, output):
    subprocess.run(["sips", "-z", str(size), str(size), SOURCE, "--out", output],
                   stdout=subprocess.DEVNULL, check=True)


def windows_icon(directory):
    # Windows encodes a 256-pixel side as zero. Keep the existing seven sizes.
    sizes = (16, 24, 32, 48, 64, 128, 256)
    entries = bytearray(struct.pack("<HHH", 0, 1, len(sizes)))
    images = bytearray()
    for size in sizes:
        filename = directory / f"{size}.png"
        resize(size, filename)
        data = filename.read_bytes()
        offset = 6 + 16 * len(sizes) + len(images)
        entries.extend(struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0,
                                   1, 32, len(data), offset))
        images.extend(data)
    WINDOWS.write_bytes(entries + images)


def mac_icon(directory, output):
    iconset = directory / "Brostein.iconset"
    iconset.mkdir()
    for size in (16, 32, 128, 256, 512):
        resize(size, iconset / f"icon_{size}x{size}.png")
        resize(size * 2, iconset / f"icon_{size}x{size}@2x.png")
    subprocess.run(["iconutil", "-c", "icns", iconset, "-o", output], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--mac", type=Path, metavar="OUTPUT.icns")
    target.add_argument("--windows", action="store_true")
    args = parser.parse_args()
    with TemporaryDirectory() as temp:
        if args.windows:
            windows_icon(Path(temp))
        else:
            mac_icon(Path(temp), args.mac)
