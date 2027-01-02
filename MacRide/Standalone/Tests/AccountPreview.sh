#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")/../../.."
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
app="$work/Login.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
sources=(Mac/Live.swift MacRide/{Account,Trainer,SensorSession,Streaming}.swift
    MacRide/Standalone/{Library,Together,Tests/AccountPreview}.swift)
xcrun swiftc -swift-version 5 -parse-as-library -D BROSTEIN_PACKAGED -D BROSTEIN_ACCOUNT_TESTS \
    "${sources[@]}" -o "$work/Standard"
"$work/Standard"
xcrun swiftc -swift-version 5 -parse-as-library -D BROSTEIN_PACKAGED \
    -D BROSTEIN_ACCOUNT_PREVIEW -D BROSTEIN_ACCOUNT_TESTS \
    "${sources[@]}" MacRide/Standalone/RememberedLogin.swift \
    -o "$app/MacOS/Check"
"$app/MacOS/Check" --guest
echo '{"url":"https://pilot.example.invalid","publishable":"sb_publishable_synthetic_fixture"}' > "$app/Resources/TestBackend.json"
"$app/MacOS/Check"

site="$work/Website.app/Contents"
mkdir -p "$site/MacOS" "$site/Resources"
xcrun swiftc -swift-version 5 -parse-as-library -D BROSTEIN_PACKAGED \
    -D BROSTEIN_WEBSITE_PASSWORD -D BROSTEIN_ACCOUNT_TESTS \
    "${sources[@]}" MacRide/Standalone/RememberedLogin.swift -o "$site/MacOS/Check"
cp "$app/Resources/TestBackend.json" "$site/Resources/TestBackend.json"
"$site/MacOS/Check" --guest
mv "$site/Resources/TestBackend.json" "$work/sandbox.json"
python3 - "$site/Resources/WebsiteClient.json" <<'PYTEST'
import json, re, sys
from pathlib import Path
origin = re.search(r'static let origin = "([^"]+)"', Path("MacRide/Account.swift").read_text())[1]
Path(sys.argv[1]).write_text(json.dumps(dict(url=origin, publishable="sb_publishable_synthetic_fixture")))
PYTEST
"$site/MacOS/Check"
