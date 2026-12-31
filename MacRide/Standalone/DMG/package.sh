#!/bin/bash
set -euo pipefail
# Keep the packager isolated from Unreal Python and the Bluetooth bridge.
tool="$HOME/.venvs/brostein-dmg/bin/python3"
if [[ ! -x "$tool" ]]; then tool=python3; fi
exec "$tool" "$(dirname "$0")/package.py" "$@"
