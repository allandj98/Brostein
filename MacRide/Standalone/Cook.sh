#!/bin/bash
set -euo pipefail
if [[ $# != 3 || "$1" != /* || "$2" != /* || "$3" != /* ]]; then
    echo "Usage: bash $0 /path/to/UE_5.9 /path/to/DRIV-Mac /new/output-directory" >&2
    exit 2
fi
cd "$(dirname "$0")"
bash DMG/package.sh --check-tools
tools="$1/Engine/Build/BatchFiles"
mkdir "$3"
python3 prepare_game.py "$2" "$3/DRIV-Mac"
project="$3/DRIV-Mac/DrivOslo.uproject"
for target in DrivOslo DrivOsloEditor; do
    bash "$tools/Mac/Build.sh" "$target" Mac Development -Project="$project" -Architecture=arm64 -MaxParallelActions=8 -NoUBA
done
bash "$tools/RunUAT.sh" BuildCookRun -project="$project" -noP4 -unattended -utf8output \
    -platform=Mac -architecture=arm64 -clientconfig=Development -skipbuild -skipbuildeditor \
    -cook -map=/Engine/Maps/Entry -stage -pak -package -archive -archivedirectory="$3/Output" \
    '-AdditionalCookerOptions=-unattended -NoSound -NoAnalytics -NoSplash'
bash Build.sh "$3/Output/Mac/DrivOslo.app" "$3/release" "$2"
