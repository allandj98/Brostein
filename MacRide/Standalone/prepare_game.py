"""Adapt a disposable copy of the Mac seed for an external route library."""
from pathlib import Path
import re
import shutil
import sys

src, dest = (Path(p).resolve() for p in sys.argv[1:])
if dest.is_relative_to(src) or dest.exists():
    raise ValueError("Choose a new build directory outside the input project")
dest.mkdir()
shutil.copyfile(src / "DrivOslo.uproject", dest / "DrivOslo.uproject")
for name in ("Source", "Config", "Content/DrivMaterials"):
    shutil.copytree(src / name, dest / name)
for ini in (dest / "Config").glob("*.ini"):
    text = re.sub(r"(?im)^.*SecurityToken.*$", "", ini.read_text())
    text = text.replace("GlobalDefaultGameMode=/Script/DrivOslo.KongDrivGameMode",
                        "GlobalDefaultGameMode=/Script/DrivOslo.DrivGameMode")
    text = re.sub(r'(?m)^\+DirectoriesToAlwaysStageAsNonUFS=\(Path="(?:Rides|DrivData)"\)$', "", text)
    ini.write_text(text)
if "GlobalDefaultGameMode=/Script/DrivOslo.DrivGameMode" not in (dest/"Config/DefaultEngine.ini").read_text():
    raise ValueError("Missing default game mode")
# The seed reads its loose assets from ProjectContentDir. Cooked Unreal assets
# still use /Game and /Engine. Keep the editor and Windows sources untouched.
for path in (dest / "Source/DrivOslo").rglob("*"):
    if path.suffix in {".cpp", ".h", ".inl"}:
        text = path.read_text()
        if "FPaths::ProjectContentDir()" in text:
            path.write_text(text.replace("FPaths::ProjectContentDir()",
                'FPlatformMisc::GetEnvironmentVariable(TEXT("BROSTEIN_CONTENT"))'))

# macOS replaces TMPDIR when starting a sandboxed helper. Keep the canonical
# parent, owner, mode and no-follow checks in the seed's bridge.
bridge = dest / "Source/DrivOslo/DrivMacBridge.h"
# The release seed predates the atomic replacement fix. Use the tested
# bridge from this checkout for the packaged game.
text = (Path(__file__).resolve().parents[1] / "Bridge/DrivMacBridge.h").read_text()
old_root = 'const char* Root = std::getenv("TMPDIR");'
fallback = 'if (!Root || !*Root) Root = "/tmp";'
if text.count(old_root) != 1 or text.count(fallback) != 1:
    raise ValueError("Unexpected Mac sensor directory check")
bridge.write_text(text.replace(old_root, 'const char* Root = std::getenv("BROSTEIN_SENSOR_ROOT");')
                  .replace(fallback, 'if (!Root || !*Root) return -1;'))
