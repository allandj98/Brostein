#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")/../../.."
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
app="$work/Login.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
xcrun swiftc -swift-version 5 -parse-as-library -D BROSTEIN_PACKAGED \
    -D BROSTEIN_ACCOUNT_PREVIEW -D BROSTEIN_ACCOUNT_TESTS \
    Mac/Live.swift MacRide/{Account,Trainer,SensorSession,Streaming}.swift \
    MacRide/Standalone/{Library,Together,RememberedLogin,Tests/AccountPreview}.swift \
    -o "$app/MacOS/Check"
"$app/MacOS/Check" --guest
echo '{"url":"https://pilot.example.invalid","publishable":"sb_publishable_synthetic_fixture"}' > "$app/Resources/TestBackend.json"
"$app/MacOS/Check"
