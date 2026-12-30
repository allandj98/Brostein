#!/bin/bash
set -euo pipefail
if [[ $# != 2 || "$1" != /* || "$2" != /* ]]; then
    echo "Usage: bash $0 /path/DrivOslo.app /new/output-directory" >&2
    exit 2
fi
cd "$(dirname "$0")/.."
game=$1
out=$2
content="$game/Contents/UE/DrivOslo/Content"
test -x "$game/Contents/MacOS/DrivOslo"
for file in Paks/DrivOslo-Mac.{pak,ucas,utoc} Paks/global.utoc Rides/Maps/kong.dmap \
    Rides/DRIV-Kongsveien/DrivData/kongsveien.csv Rides/RoutePhotos/kongsveien-1.jpg; do
    [[ -s "$content/$file" ]] || { echo "Missing $file" >&2; exit 1; }
done
codesign --verify --strict "$game"
mkdir "$out"
app="$out/Brostein.app"
plist="$app/Contents/Info.plist"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Helpers"
cp Info.plist "$plist"
for key in CFBundleName CFBundleDisplayName CFBundleExecutable; do
    plutil -replace "$key" -string Brostein "$plist"
done
plutil -replace CFBundleIdentifier -string no.driv.mac.brostein.pilot "$plist"
plutil -replace LSMinimumSystemVersion -string 14.0 "$plist"
xcrun --sdk macosx swiftc -swift-version 5 -parse-as-library -O -target arm64-apple-macosx14.0 \
    -D BROSTEIN_PACKAGED App.swift Account.swift Trainer.swift SensorSession.swift Standalone/Game.swift \
    -o "$app/Contents/MacOS/Brostein"
ditto "$game" "$app/Contents/Helpers/DrivOslo.app"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
ditto -c -k --keepParent "$app" "$out/Brostein-Kongsveien.zip"
