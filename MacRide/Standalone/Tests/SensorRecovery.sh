#!/bin/bash
# Exercise the packaged session code without the player's cache, Bluetooth or a live backend.
set -euo pipefail
umask 077
cd "$(dirname "$0")/../../.."
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
xcrun swiftc -swift-version 5 -parse-as-library -D BROSTEIN_PACKAGED \
    Mac/Live.swift MacRide/{Trainer,SensorSession}.swift \
    MacRide/Standalone/Tests/SensorRecovery.swift -o "$work/check"
python3 - "$work/check" <<'PY'
import subprocess, sys
subprocess.run([sys.argv[1]], timeout=45, check=True)
PY
