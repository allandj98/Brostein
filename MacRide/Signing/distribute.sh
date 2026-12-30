#!/bin/bash
# Run on an authorised release Mac. No private keys leave its signing keychain.
set -euo pipefail
umask 077
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
die() { echo "$*" >&2; exit 1; }

# Only the exact public beta 2, never an arbitrary application or mutable branch.
expected=2d8658cd1bc790a0644276e40f0349ec64ab4cd2f03c3f094158ee9554f38798
bundle=no.driv.mac.ride
check_app() {
  local target="$1"
  codesign --verify --strict --all-architectures "$target"
  xcrun lipo "$target/Contents/MacOS/DRIV" -verify_arch arm64
  xcrun lipo "$target/Contents/MacOS/DRIV" -verify_arch x86_64
  [[ "$(plutil -extract CFBundleIdentifier raw "$target/Contents/Info.plist")" == "$bundle" ]] || die 'Unexpected bundle identifier'
  [[ -s "$target/Contents/Resources/project.json" ]] || die 'Missing project index'
}
check_signature() {
  local target="$1" arch info
  check_app "$target"
  for arch in arm64 x86_64; do
    info=$(codesign --display --verbose=4 --arch "$arch" "$target" 2>&1)
    grep -q '^Authority=Developer ID Application: ' <<<"$info" || die 'Developer ID Application required'
    grep -Fqx "TeamIdentifier=$team" <<<"$info" || die 'Wrong developer team'
    grep -q '^Timestamp=' <<<"$info" || die 'Missing secure timestamp'
    grep -Eq '^CodeDirectory .*flags=.*runtime' <<<"$info" || die 'Hardened Runtime required'
  done
}
check_distribution() {
  check_signature "$1"
  xcrun stapler validate "$1"
  syspolicy_check distribution "$1"
  spctl --assess --type execute --verbose=4 "$1"
}

[[ "$(uname -s)" = Darwin ]] || die 'Use a Mac with Xcode'
case "$1" in
  verify)
    [[ $# = 3 ]] || die 'verify <team-id> <DRIV.app>'
    team="$2"
    [[ "$team" =~ ^[A-Z0-9]{10}$ ]] || die 'Expected a ten-character Apple team ID'
    check_distribution "$3"
    exit 0 ;;
  release)
    [[ $# = 6 ]] || die 'release <team-id> <Developer ID Application identity> <keychain-profile> <original-zip> <new-output-directory>'
    team="$2"; identity="$3"; profile="$4"; archive="$5"; output="$6"
    [[ "$team" =~ ^[A-Z0-9]{10}$ ]] || die 'Expected a ten-character Apple team ID'
    [[ "$identity" == "Developer ID Application: "* && "$identity" == *" ($team)" ]] || die 'Choose a Developer ID Application identity belonging to your team'
    [[ -n "$profile" && "$profile" != -* ]] || die 'Keychain profile required'
    [[ ! -e "$output" && ! -L "$output" ]] || die 'Choose a new output directory' ;;
  *) die 'Usage: distribute.sh release|verify ...' ;;
esac
tmp=$(mktemp -d "$TMPDIR/DRIV-sign.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
cp "$archive" "$tmp/input.zip"
[[ "$(shasum -a 256 "$tmp/input.zip" | cut -d' ' -f1)" == "$expected" ]] || die 'Unknown input archive'
ditto -x -k "$tmp/input.zip" "$tmp/input"
app="$tmp/input/DRIV.app"
check_app "$app"
codesign --force --timestamp --options runtime --sign "$identity" "$app"
check_signature "$app"
ditto -c -k --keepParent "$app" "$tmp/submission.zip"
xcrun notarytool submit "$tmp/submission.zip" --keychain-profile "$profile" --wait --output-format json > "$tmp/result.json"
state=$(plutil -extract status raw "$tmp/result.json")
request=$(plutil -extract id raw "$tmp/result.json")
echo "Apple $request · $state"
[[ "$state" == Accepted ]] || die 'No accepted ticket. Review this submission using notarytool log.'
xcrun stapler staple "$app"
check_distribution "$app"
mkdir "$tmp/result"
filename=DRIV-Launcher-Mac-notarized.zip
ditto -c -k --keepParent "$app" "$tmp/result/$filename"
ditto -x -k "$tmp/result/$filename" "$tmp/roundtrip"
check_distribution "$tmp/roundtrip/DRIV.app"
(cd "$tmp/result" && shasum -a 256 "$filename" > SHA256SUMS.txt)
mkdir "$output"
cp "$tmp/result/$filename" "$tmp/result/SHA256SUMS.txt" "$output/"
echo "Verified distribution archive ready in $output"
