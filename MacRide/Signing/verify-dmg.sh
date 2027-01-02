#!/bin/bash
# Check the distributed DMG without installing or starting the app.
set -euo pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
umask 077
if [[ $# != 2 || ! -f "$1" || "$1" != *.dmg || ! "$2" =~ ^[0-9a-f]{64}$ ]]; then
    echo "Bruk: bash verify-dmg.sh Brostein.dmg forventet_sha256" >&2
    exit 2
fi
case "$1" in
    /*) image=$1 ;;
    *) image=$PWD/$1 ;;
esac
actual=$(shasum -a 256 < "$image")
if [[ ${actual%% *} != "$2" ]]; then
    echo "Feil SHA-256. Avbryter før montering." >&2
    exit 1
fi
echo "SHA-256 OK"
hdiutil verify -quiet "$image"
spctl --assess --type open --context context:primary-signature "$image"
mountpoint=$(mktemp -d "${TMPDIR:-/tmp}/brostein.XXXXXXXX")
mounted=false
cleanup() {
    if $mounted; then hdiutil detach -quiet "$mountpoint" || exit 1; fi
    rmdir "$mountpoint"
}
trap cleanup EXIT
hdiutil attach -quiet -readonly -nobrowse -mountpoint "$mountpoint" "$image"
mounted=true
app="$mountpoint/Brostein.app"
test -d "$app" && test ! -L "$app" || { echo "Ugyldig Brostein.app" >&2; exit 1; }
test -x "$app/Contents/Helpers/DrivOslo.app/Contents/MacOS/DrivOslo"
codesign --verify --deep --strict --all-architectures "$app"
spctl --assess --type execute "$app"
echo "Gatekeeper godtok diskbildet og appen. Prøv deretter installasjon og tur i Finder."
