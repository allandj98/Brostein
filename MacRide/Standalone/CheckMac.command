#!/bin/bash
# Run with /bin/bash on a stock Mac. Read-only, no login, install or network.
set -u
if [[ "$(uname -s)" != Darwin ]]; then
    echo "Kjør denne sjekken i Terminal på Mac-en."
    exit 2
fi
export PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"
export POWERSHELL_TELEMETRY_OPTOUT=1 POWERSHELL_UPDATECHECK=Off PYTHONDONTWRITEBYTECODE=1
missing=0
need() { echo "Mangler  $*"; missing=1; }
ok() { echo "OK       $*"; }
echo "Brostein 0.5.2 på denne Mac-en"
if [[ "$(uname -m)" == arm64 ]]; then
    ok "Apple Silicon"
elif [[ "$(sysctl -in hw.optional.arm64)" == 1 ]]; then
    need "Start Terminal uten Rosetta og prøv igjen."
else
    need "Spillpakken krever en Mac med Apple Silicon."
fi
version=$(sw_vers -productVersion)
if (( $(echo "$version" | cut -d. -f1) >= 14 )); then
    ok "macOS $version"
else
    need "Oppdater til minst macOS 14."
fi
ue="${1:-/Users/Shared/Epic Games/UE_5.9}"
if [[ -f "$ue/Engine/Build/BatchFiles/Mac/Build.sh" && -f "$ue/Engine/Build/BatchFiles/RunUAT.sh" ]] &&
   grep -Eq '"MajorVersion"[[:space:]]*:[[:space:]]*5[[:space:]]*,' "$ue/Engine/Build/Build.version" &&
   grep -Eq '"MinorVersion"[[:space:]]*:[[:space:]]*9[[:space:]]*,' "$ue/Engine/Build/Build.version"; then
    ok "Unreal Engine 5.9"
else
    need "Fant ikke Unreal Engine 5.9. Sjekk Epic Games Launcher eller oppgi motorens mappe som første argument."
fi
dev=$(xcode-select -p 2>/dev/null || true)
if [[ -x "$dev/usr/bin/xcodebuild" ]] && xcodebuild -checkFirstLaunchStatus >/dev/null 2>&1 &&
   xcrun --sdk macosx --find swiftc >/dev/null 2>&1; then
    ok "Xcode og Swift"
    if xcrun --sdk macosx metal --version </dev/null >/dev/null 2>&1; then
        ok "Metal"
    else
        need "Kontroller Metal Toolchain i Xcode > Settings > Components."
    fi
else
    need "Installer full Xcode, åpne den og fullfør oppsettet. Velg den i Xcode > Settings > Locations."
fi
# Do not trigger the macOS Command Line Tools installer via system stubs.
usable() {
    local tool
    tool=$(command -v "$1") && [[ "$tool" != /usr/bin/* || -n "$dev" ]]
}
if usable python3 && python3 -c 'import sys; sys.exit(sys.version_info < (3,11))' 2>/dev/null; then
    ok "Python 3.11+"
else
    need "Installer Python 3.11 eller nyere."
fi
if usable node && node -e 'process.exit(Number(process.versions.node.split(".")[0]) < 24 ? 1 : 0)' 2>/dev/null; then
    ok "Node 24+"
else
    need "Installer Node.js 24 eller nyere."
fi
if usable pwsh && pwsh -NoProfile -NonInteractive -Command 'exit [int]($PSVersionTable.PSVersion.Major -lt 7)' >/dev/null 2>&1; then
    ok "PowerShell 7+"
else
    need "Installer PowerShell 7 for Mac (pwsh)."
fi
here=$(cd "$(dirname "$0")" && pwd -P)
if [[ -f "$here/Tests/Verify051.sh" && -f "$here/../../Branding/icons.py" ]] &&
    usable git && git -C "$here" ls-files --error-unmatch Tests/Verify051.sh >/dev/null 2>&1; then
    ok "Git-utsjekk av Brostein"
    if usable python3 && /bin/bash "$here/DMG/package.sh" --check-tools >/dev/null 2>&1; then
        ok "DMG-verktøy"
    else
        need "Installer DMG-verktøyene som beskrevet i MacRide/Standalone/README.md."
    fi
else
    need "Kjør fra en full Git-utsjekk av Brostein 0.5.2 med Branding og rutefilene."
fi
echo "Ledig på hjemmedisken: $(df -h "$HOME" | tail -1 | awk '{print $4}')"
echo "Overføring til andre Mac-er (valgfritt)"
if security find-identity -v -p codesigning 2>/dev/null | grep -q '"Developer ID Application: '; then
    ok "Developer ID Application finnes. Notarisering må sjekkes ved levering."
else
    echo "         Fant ikke Developer ID Application. Lokal testing på byggemaskinen er fortsatt mulig."
fi
if [[ "$missing" == 0 ]]; then
    echo "Grunnkrav funnet. Kjør Tests/Verify051.sh for å bygge og teste lokalt."
else
    echo "Sjekken installerte ingenting. Ordne punktene merket Mangler før bygging."
fi
exit "$missing"
