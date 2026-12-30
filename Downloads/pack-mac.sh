#!/bin/bash
# Build a universal launcher. No engine, private project, player or local build settings.
set -euo pipefail
cd "$(dirname "$0")/.."
work="$(mktemp -d "${RUNNER_TEMP:-/tmp}/driv-pack.XXXXXX")"
dest="${1:?out directory}"
mkdir -p "$dest"
bash Mac/Bygg-DRIV.command "$work/build"
root="$work/DRIV"
src="$root/Kilde"
mkdir -p "$src/Mac" "$src/Ruter" "$src/DRIV-UE-Kilde/RoutePhotos"
ditto "$work"/build/DRIV-Mac.*/DRIV.app "$root/DRIV.app"
cp Mac/{Info.plist,Launcher.swift,Live.swift,LiveTests.swift,Runtime.swift,Tests.swift,Bygg-DRIV.command,README.md} "$src/Mac/"
cp Ruter/katalog.json "$src/Ruter/"
python3 - "$src" <<'PY'
import json,shutil,sys
from pathlib import Path
dest=Path(sys.argv[1])
for r in json.loads(Path('Ruter/katalog.json').read_bytes())['routes']:
    if r['platform']!='windows': continue
    for f in [Path('Ruter',r['folder'],'profil.svg')] + [Path('DRIV-UE-Kilde','RoutePhotos',r['id']+f'-{n}.jpg') for n in [1,2]]:
        assert f.resolve().is_relative_to(Path.cwd()) if sys.version_info >= (3,9) else Path.cwd() in f.resolve().parents
        (dest/f).parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(f,dest/f)
PY
cp Downloads/Mac.txt "$root/Les meg.txt"
file="$dest/DRIV-Launcher-Mac.zip"
ditto -c -k --keepParent "$root" "$file"
mkdir "$work/test"
ditto -x -k "$file" "$work/test"
app="$work/test/DRIV/DRIV.app"
codesign --verify --strict "$app"
xcrun lipo "$app/Contents/MacOS/DRIV" -verify_arch arm64 x86_64
"$app/Contents/MacOS/DRIV" --check-bundle
"$app/Contents/MacOS/DRIV" --check-live
# Also verify the source build works entirely from the unpacked download.
bash "$work/test/DRIV/Kilde/Mac/Bygg-DRIV.command" "$work/rebuilt"
shasum -a 256 "$file"
