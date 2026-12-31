#!/bin/bash
set -euo pipefail
if [[ $# != 3 || "$1" != /* || "$2" != /* || "$3" != /* ]]; then
    echo "Usage: bash $0 /path/DrivOslo.app /new/output-directory /path/to/seed" >&2
    exit 2
fi
cd "$(dirname "$0")/.."
bash Standalone/DMG/package.sh --check-tools
game=$1
out=$2
content="$game/Contents/UE/DrivOslo/Content"
test -x "$game/Contents/MacOS/DrivOslo"
python3 - "$game/Contents/MacOS/DrivOslo" <<'PYTHON'
import sys
from pathlib import Path
binary = Path(sys.argv[1]).read_bytes()
if b"BROSTEIN_SENSOR_ROOT" not in binary or not any(
    "BROSTEIN_CONTENT".encode(enc) in binary for enc in ("utf-16le", "utf-32le", "ascii")
):
    raise SystemExit("Rebuild the game using prepare_game.py")
PYTHON
for file in Paks/DrivOslo-Mac.{pak,ucas,utoc} Paks/global.utoc; do
    [[ -s "$content/$file" ]] || { echo "Missing $file" >&2; exit 1; }
done
codesign --verify --strict "$game"
mkdir "$out"
app="$out/Brostein.app"
plist="$app/Contents/Info.plist"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Helpers"
mkdir -p "$app/Contents/Resources"
python3 ../Branding/icons.py --mac "$app/Contents/Resources/Brostein.icns"
cp Info.plist "$plist"
plutil -insert CFBundleIconFile -string Brostein.icns "$plist"
for key in CFBundleName CFBundleDisplayName CFBundleExecutable; do
    plutil -replace "$key" -string Brostein "$plist"
done
plutil -replace CFBundleIdentifier -string no.driv.mac.brostein.pilot "$plist"
plutil -replace LSMinimumSystemVersion -string 14.0 "$plist"
xcrun --sdk macosx swiftc -swift-version 5 -parse-as-library -O -target arm64-apple-macosx14.0 \
    -D BROSTEIN_PACKAGED App.swift Account.swift Trainer.swift SensorSession.swift ../Mac/Live.swift Streaming.swift Standalone/Game.swift Standalone/Library.swift \
    -o "$app/Contents/MacOS/Brostein"
python3 ../Ruter/pakk.py "$out/feed" --sequence 1
python3 Standalone/library.py "$out/feed" "$3" "$app/Contents/Resources/Routes"
python3 Standalone/credits.py "$game" "$app/Contents/Resources/Kartkilder.txt"
ditto "$game" "$app/Contents/Helpers/DrivOslo.app"
python3 Standalone/bundle_paths.py "$app/Contents/Helpers/DrivOslo.app/Contents/MacOS/DrivOslo"
codesign --force --sign - --entitlements Standalone/Game.entitlements "$app/Contents/Helpers/DrivOslo.app"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
ditto -c -k --keepParent "$app" "$out/Brostein-Mac.zip"
bash Standalone/DMG/package.sh "$app"
