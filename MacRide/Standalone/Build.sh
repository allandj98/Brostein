#!/bin/bash
set -euo pipefail
if [[ $# != 3 || "$1" != /* || "$2" != /* || "$3" != /* ]]; then
    echo "Usage: bash $0 /path/DrivOslo.app /new/output-directory /path/to/seed" >&2
    exit 2
fi
cd "$(dirname "$0")/.."
bash Standalone/DMG/package.sh --check-tools
if [[ "${BROSTEIN_FULL_CATALOG:-}" == 1 ]]; then
    export BROSTEIN_FLANDERS=1 BROSTEIN_FRANCE=1
fi
accountFlags=(-D BROSTEIN_PACKAGED)
if [[ "${BROSTEIN_WEBSITE_PASSWORD:-}" == 1 ]]; then
    if [[ -z "${BROSTEIN_WEBSITE_CLIENT:-}" || -n "${BROSTEIN_TEST_ACCOUNT:-}" || "${BROSTEIN_ACCOUNT_PREVIEW:-}" == 1 || "${BROSTEIN_PERSONAL_STRAVA:-}" == 1 ]]; then
        echo "Website login requires only the public website client." >&2
        exit 2
    fi
    accountFlags+=(-D BROSTEIN_WEBSITE_PASSWORD Standalone/RememberedLogin.swift)
elif [[ "${BROSTEIN_ACCOUNT_PREVIEW:-}" == 1 ]]; then
    if [[ -z "${BROSTEIN_TEST_ACCOUNT:-}" || -n "${BROSTEIN_WEBSITE_CLIENT:-}" || "${BROSTEIN_PERSONAL_STRAVA:-}" == 1 ]]; then
        echo "Account preview requires an isolated test backend without website or Strava configuration." >&2
        exit 2
    fi
    accountFlags+=(-D BROSTEIN_ACCOUNT_PREVIEW Standalone/RememberedLogin.swift)
fi
if [[ -n "${BROSTEIN_SPARKLE_ARCHIVE:-}" ]]; then
    sdk="$2-sparkle"
    python3 Standalone/updates.py unpack "$BROSTEIN_SPARKLE_ARCHIVE" "$sdk"
    accountFlags+=(-D BROSTEIN_UPDATES -F "$sdk" -Xlinker -rpath -Xlinker @executable_path/../Frameworks Standalone/Updates.swift)
fi
game=$1
out=$2
content="$game/Contents/UE/DrivOslo/Content"
test -x "$game/Contents/MacOS/DrivOslo"
python3 - "$game/Contents/MacOS/DrivOslo" <<'PYTHON'
import sys
import os
from pathlib import Path
binary = Path(sys.argv[1]).read_bytes()
if not any("BrosteinSync".encode(enc) in binary for enc in ("utf-16le", "utf-32le", "ascii")):
    raise SystemExit("Rebuild the game with Ride Together support")
if b"BROSTEIN_VIEW" not in binary or b"BROSTEIN_SENSOR_ROOT" not in binary or not any(
    "BROSTEIN_CONTENT".encode(enc) in binary for enc in ("utf-16le", "utf-32le", "ascii")
):
    raise SystemExit("Rebuild the game using prepare_game.py")
if os.getenv("BROSTEIN_FULL_CATALOG") == "1":
    for marker in ("calpecosta", "calpevall", "calperates", "city-", "geir-", "troll-"):
        if not any(marker.encode(enc) in binary for enc in ("utf-16le", "utf-32le", "ascii")):
            raise SystemExit(f"Rebuild the Mac game with the complete catalog (missing {marker})")
if os.getenv("BROSTEIN_FLANDERS") == "1":
    for marker in ("rvvblue", "rvvyellow", "rvvred", "belgia", ".be"):
        if not any(marker.encode(enc) in binary for enc in ("utf-16le", "utf-32le", "ascii")):
            raise SystemExit(f"Rebuild the Mac game with Flanders support (missing {marker})")
if os.getenv("BROSTEIN_FRANCE") == "1":
    if not any("fr-grand-seine".encode(enc) in binary for enc in ("utf-16le", "utf-32le", "ascii")):
        raise SystemExit("Rebuild the Mac game with France support")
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
cp ../DRIV-Start/Utstyr.csv "$app/Contents/Resources/Utstyr.csv"
cp ../DRIV-UE-Kilde/RoutePhotos/tryvann-1.jpg "$app/Contents/Resources/Welcome.jpg"
python3 ../Branding/icons.py --mac "$app/Contents/Resources/Brostein.icns"
cp Info.plist "$plist"
if [[ "${BROSTEIN_PERSONAL_STRAVA:-}" == 1 ]]; then
    plutil -insert BrosteinPersonalStrava -bool YES "$plist"
fi
plutil -insert CFBundleIconFile -string Brostein.icns "$plist"
for key in CFBundleName CFBundleDisplayName CFBundleExecutable; do
    plutil -replace "$key" -string Brostein "$plist"
done
if [[ "${BROSTEIN_FULL_CATALOG:-}" == 1 ]]; then
    plutil -replace CFBundleShortVersionString -string 0.5.2 "$plist"
    plutil -replace CFBundleVersion -string 502.0 "$plist"
fi
plutil -replace CFBundleIdentifier -string no.driv.mac.brostein.pilot "$plist"
plutil -replace NSBluetoothAlwaysUsageDescription -string "Brostein leser watt, puls, kadens og girknapper. Du kan velge å styre en FTMS-rulle i Naturlig eller ERG." "$plist"
plutil -replace NSBluetoothPeripheralUsageDescription -string "Brostein bruker valgte sensorer, girknapper og eventuell rullestyring." "$plist"
plutil -replace LSMinimumSystemVersion -string 14.0 "$plist"
if [[ -n "${BROSTEIN_SPARKLE_ARCHIVE:-}" ]]; then
    python3 Standalone/updates.py embed "$app" "$sdk"
fi
xcrun --sdk macosx swiftc -swift-version 5 -parse-as-library -O -target arm64-apple-macosx14.0 \
    "${accountFlags[@]}" App.swift Account.swift Trainer.swift SensorSession.swift ../Mac/Live.swift Streaming.swift Standalone/Game.swift Standalone/Library.swift Standalone/Together.swift Standalone/Controls.swift Standalone/Strava.swift \
    -o "$app/Contents/MacOS/Brostein"
if [[ "${BROSTEIN_FRANCE:-}" == 1 ]]; then
    python3 ../Ruter/pakk.py "$out/feed" --sequence 8 --network49
else
    python3 ../Ruter/pakk.py "$out/feed" --sequence 1
fi
routes="$app/Contents/Resources/Routes"
if [[ -n "${BROSTEIN_ASSETS:-}" ]]; then
    python3 Standalone/library.py "$out/feed" "$3" "$out/offline"
    python3 Standalone/compact.py "$out/offline" "$routes" "$BROSTEIN_ASSETS"
else
    python3 Standalone/library.py "$out/feed" "$3" "$routes"
fi
python3 Standalone/rooms_catalog.py "$routes/manifest.json" "$app/Contents/Resources/Rooms.json"
python3 Standalone/identity.py "$app/Contents/Resources"
python3 Standalone/credits.py "$game" "$app/Contents/Resources/Kartkilder.txt"
ditto "$game" "$app/Contents/Helpers/DrivOslo.app"
# Same local track and relative path as the Windows lobby. Sign after copying.
music="$app/Contents/Helpers/DrivOslo.app/Contents/UE/DrivOslo/Content/Rides/Norge/DrivData"
mkdir -p "$music"
cp ../Web/Oslo.wav "$music/Oslo.wav"
python3 Standalone/bundle_paths.py "$app/Contents/Helpers/DrivOslo.app/Contents/MacOS/DrivOslo"
codesign --force --sign - --entitlements Standalone/Game.entitlements "$app/Contents/Helpers/DrivOslo.app"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
ditto -c -k --keepParent "$app" "$out/Brostein-Mac.zip"
bash Standalone/DMG/package.sh "$app"
