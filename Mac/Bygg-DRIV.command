#!/bin/bash
# Build into a fresh directory. Never touch an existing installation or a player's project.
set -euo pipefail
cd "$(dirname "$0")"
if [[ "$(uname -s)" != Darwin ]]; then
    echo "Bygg DRIV.app på en Mac med Xcode." >&2
    exit 1
fi
dest="${1:-../build}"
mkdir -p "$dest"
work="$(mktemp -d "$dest/DRIV-Mac.XXXXXX")"
app="$work/DRIV.app"
res="$app/Contents/Resources"
bin="$app/Contents/MacOS/DRIV"
mkdir -p "$res" "$app/Contents/MacOS"
cp Info.plist "$app/Contents/Info.plist"
plutil -lint "$app/Contents/Info.plist"
python3 - "$res" <<'PY'
from pathlib import Path
import json, shutil, re, runpy, sys
root = Path.cwd().parent
output = Path(sys.argv[1])
catalog = json.loads((root / "Ruter/katalog.json").read_bytes())
# Keep this older launcher on the same 25 IDs as its live channel.
catalog["routes"] = runpy.run_path(str(root / "Ruter/legacy.py"))["base_routes"](catalog)
for route in catalog["routes"]:
    key, folder = route["id"], route["folder"]
    if not re.fullmatch(r"[a-z0-9-]+", key) or folder != f'{route["country"]}/{route["region"]}/{key}' or not re.fullmatch(r"[A-Za-z-]+/[A-Za-z-]+/[a-z0-9-]+", folder):
        raise ValueError(f"Invalid route {key!r}")
    for i in (1, 2):
        src = root / "DRIV-UE-Kilde/RoutePhotos" / f"{key}-{i}.jpg"
        shutil.copyfile(src, output / src.name)
    shutil.copyfile(root / "Ruter" / folder / "profil.svg", output / (key + ".svg"))
(output / "katalog.json").write_text(json.dumps(catalog, ensure_ascii=False), encoding="utf-8")
PY

echo "Tester rutevalg og oppstart med simulert Unreal …"
xcrun --sdk macosx swiftc -swift-version 5 -parse-as-library Runtime.swift Live.swift Tests.swift LiveTests.swift -o "$work/test"
"$work/test"
echo "Bygger for Apple Silicon og Intel …"
for arch in arm64 x86_64; do
    xcrun --sdk macosx swiftc -swift-version 5 -parse-as-library -O -target "$arch-apple-macosx13.0" \
        Runtime.swift Live.swift Launcher.swift -o "$work/driv-$arch"
done
xcrun lipo -create "$work/driv-arm64" "$work/driv-x86_64" -output "$bin"
xcrun lipo "$bin" -verify_arch arm64
xcrun lipo "$bin" -verify_arch x86_64
codesign --force --sign - "$app"
codesign --verify --strict "$app"
"$bin" --check-bundle
ditto -c -k --keepParent "$app" "$work/DRIV-Mac-test.zip"
echo "Startfil: $app"
echo "Lokal testpakke: $work/DRIV-Mac-test.zip"
