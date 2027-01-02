#!/bin/bash
# Private loopback only. No Foundation network fetch, Bluetooth, cloud account,
# active diary, UE engine, Developer ID or mounted app required.
set -euo pipefail
umask 077
cd "$(dirname "$0")/../../.."
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
python3 -m unittest discover -s MacRide/Standalone/Tests
mkdir "$work/tmp"
xcrun clang++ -std=c++20 -Wall -Wextra -Werror -O2 MacRide/Standalone/Tests/RideAudio.cpp -o "$work/ride-audio"
"$work/ride-audio"
export TMPDIR="$work/tmp"
bash -n MacRide/Standalone/CheckMac.command
bash MacRide/Standalone/Tests/AccountPreview.sh
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library -typecheck \
    Mac/Live.swift MacRide/Streaming.swift MacRide/Standalone/{Game,Library,Smoke}.swift
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/Streaming.swift MacRide/Standalone/{Game,Library,Tests/Kit}.swift -o "$work/kit"
"$work/kit"
xcrun clang++ -std=c++20 -Wall -Wextra -Werror MacRide/Bridge/check.cpp -o "$work/bridge"
"$work/bridge"
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/{Account,Trainer,SensorSession,Streaming}.swift \
    MacRide/Standalone/{Game,Library,Together,Controls,Strava,Tests/TestTogether}.swift -o "$work/check"
node --input-type=module - "$work/check" "$work" <<'NODE'
import {spawn} from 'node:child_process';
import {openTogether} from './Online/rooms5a/together.mjs';
import courses from './Online/rooms5a/courses.mjs';
const service=await openTogether({host:'127.0.0.1', port:0, countdown:1});
try {
    const child=spawn(process.argv[2],[process.argv[3],String(service.port),courses.find(c=>c.id==='tryvann').version],
                      {stdio:'inherit',timeout:40000});
    const status=await new Promise((resolve,reject)=>child.on('error',reject).on('exit',resolve));
    if(status!==0) throw Error('Swift private room test failed');
} finally {await service.close()}
NODE
python3 MacRide/Standalone/Tests/check_fit.py "$work"
