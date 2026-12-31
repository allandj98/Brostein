#!/bin/bash
set -euo pipefail
input=$1
output=$2
work=$(mktemp -d "$RUNNER_TEMP/build.XXXXXX")
app="$work/Brostein.app"
bin="$app/Contents/MacOS/Brostein"
mkdir -p "$output" "$app/Contents/MacOS" "$app/Contents/Resources"
cp MacRide/Info.plist "$app/Contents/Info.plist"
cp "$input/France.json" "$input/project.json" "$input/Tempo.png" "$input/Brostein.icns" "$app/Contents/Resources/"
plutil -lint "$app/Contents/Info.plist"
clang++ -std=c++17 -Wall -Wextra -Werror MacRide/Bridge/check.cpp -o "$work/bridge-test"
"$work/bridge-test"
xcrun --sdk macosx swiftc -swift-version 5 -parse-as-library Mac/Runtime.swift Mac/Live.swift Mac/Tests.swift Mac/LiveTests.swift -o "$work/baseTests"
"$work/baseTests"
for arch in arm64 x86_64; do
  xcrun --sdk macosx swiftc -swift-version 5 -parse-as-library -O -target "$arch-apple-macosx13.0" Mac/Live.swift Mac/Runtime.swift MacRide/*.swift -o "$work/driv-$arch"
done
xcrun lipo -create "$work/driv-arm64" "$work/driv-x86_64" -output "$bin"
xcrun lipo "$bin" -verify_arch arm64
xcrun lipo "$bin" -verify_arch x86_64
codesign --force --sign - "$app"
codesign --verify --strict "$app"
ditto -c -k --keepParent "$app" "$output/DRIV-Launcher-Mac.zip"
ditto -x -k "$output/DRIV-Launcher-Mac.zip" "$work/unpacked"
codesign --verify --strict "$work/unpacked/Brostein.app"
for asset in France.json project.json Tempo.png Brostein.icns; do
  cmp "$input/$asset" "$work/unpacked/Brostein.app/Contents/Resources/$asset"
done
"$work/unpacked/Brostein.app/Contents/MacOS/Brostein" --check "$input/DRIV-Mac-Project.zip"
"$work/unpacked/Brostein.app/Contents/MacOS/Brostein" --check-france "$input/Brostein-France-049.zip"
