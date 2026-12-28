#!/usr/bin/env bash
# Run from the game directory so relative paths to Content resolve.
set -eu
cd "$(dirname "$0")/../DRIV-Beta"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

passed=0
failed=0
for source in Tests/test_*.cpp; do
  echo "Testing $source"
  if clang++ -std=c++20 -I../DRIV-Start/Modell "$source" -o "$work/test" && "$work/test"; then
    passed=$((passed + 1))
  else
    echo "FAILED: $source" >&2
    failed=$((failed + 1))
  fi
done
echo "C++ tests: $passed passed, $failed failed"
[[ $failed == 0 && $passed -gt 0 ]]
