#!/bin/bash
# Private development build, no deployment or replacement of an installed app.
set -euo pipefail
umask 077
if [[ $# != 2 || "$1" != /* || "$2" != /* || -e "$2" ]]; then
    echo "Usage: bash $0 /path/to/UE_5.9 /absolute/new-build-directory" >&2
    exit 2
fi
cd "$(dirname "$0")/../../.."
for tool in xcrun python3 node git pwsh; do command -v "$tool" >/dev/null; done
test -x "$1/Engine/Build/BatchFiles/Mac/Build.sh" || test -f "$1/Engine/Build/BatchFiles/Mac/Build.sh"
bash MacRide/Standalone/DMG/package.sh --check-tools
out="$2"
mkdir "$out"
df -h "$out"
# Pin the one optional integration configuration, independent of signing or
# production delivery credentials. Run UE against offline data for this test.
unset BROSTEIN_ASSETS BROSTEIN_FULL_CATALOG BROSTEIN_FRANCE BROSTEIN_FLANDERS
bash MacRide/Standalone/Tests/Together.sh
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/Streaming.swift MacRide/Standalone/{Game,Library}.swift \
    MacRide/Standalone/Tests/RideKeys.swift -o "$out/ride-keys"
"$out/ride-keys"
python3 MacRide/Project/make_project.py "$out/seed"
python3 MacRide/Bridge/patch.py "$out/seed"
BROSTEIN_FULL_CATALOG=1 bash MacRide/Standalone/Cook.sh "$1" "$out/seed" "$out/build"
app="$out/build/release/Brostein.app"
resources="$app/Contents/Resources"
routes="$resources/Routes"
cmp Web/Oslo.wav "$app/Contents/Helpers/DrivOslo.app/Contents/UE/DrivOslo/Content/Rides/Norge/DrivData/Oslo.wav"
python3 - "$resources" <<'PYTHON'
import json, sys
from pathlib import Path
folder = Path(sys.argv[1])
manifest = json.loads((folder / "Routes/manifest.json").read_bytes())
rooms = json.loads((folder / "Rooms.json").read_bytes())
ids = {r["id"] for r in manifest["routes"]}
assert not manifest.get("remote") and len(ids) == 67 and ids == set(rooms["courses"])
PYTHON
python3 scripts/closed_beta.py verify "$out/build/release/feed" "$routes" --test-inventory "$out/mirror.json"
python3 MacRide/Standalone/compact.py "$routes" "$out/compact-data" "$out/mirror.json"
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/Streaming.swift MacRide/Standalone/{Library,Tests/Compact}.swift -o "$out/compact"
"$out/compact" "$routes" "$out/compact-data"
python3 MacRide/Standalone/library.py "$out/build/release/feed" "$out/seed" "$out/legacy"
mkdir -p "$out/old.app/Contents/Resources"
ln -s "$out/legacy" "$out/old.app/Contents/Resources/Routes"
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/{Trainer,SensorSession,Streaming}.swift \
    MacRide/Standalone/{Library,Tests/Update}.swift -o "$out/update"
"$out/update" "$out/old.app" "$app"
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/Streaming.swift MacRide/Standalone/{Game,Library,Smoke}.swift -o "$out/smoke"
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/{Trainer,SensorSession,Streaming}.swift \
    MacRide/Standalone/{Game,Library,Tests/Sensors}.swift -o "$out/sensors"
cd "$out"
"$out/smoke" "$app" --launch --group
"$out/sensors" "$app" --all
codesign --verify --deep --strict "$app"
echo "Private development tests finished. Apple distribution and physical rides are separate."
