"""Create the project archive and the allowlist bundled into the Mac launcher."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import json
import sys

project, out = (Path(arg).resolve() for arg in sys.argv[1:])
if project.name != "DRIV-Mac" or not project.is_dir() or out.is_relative_to(project):
    raise ValueError("Use a fresh DRIV-Mac project and a separate output directory")
catalog = Path(__file__).resolve().parents[1] / "Ruter/katalog.json"
ids = sorted(r["id"] for r in json.loads(catalog.read_bytes())["routes"] if r["platform"] == "windows")
if len(ids) != 19 or len(set(ids)) != 19:
    raise RuntimeError("Unexpected route set")
out.mkdir(exist_ok=True, parents=True)
archive = out / "DRIV-Mac-Project.zip"
files = {}
with ZipFile(archive, "x") as bundle:
    for file in sorted(project.rglob("*")):
        if file.is_symlink():
            raise ValueError(file)
        if not file.is_file():
            continue
        name = file.relative_to(project).as_posix()
        if file.parts[len(project.parts)] not in {"Content", "Source", "Config", "DrivOslo.uproject", "Kartkilder.txt"}:
            raise ValueError(name)
        if file.suffix.lower() not in {".uproject", ".ini", ".cs", ".cpp", ".h", ".inl", ".pcm",
                                      ".bgra", ".json", ".drv", ".csv", ".uasset", ".jpg", ".txt"}:
            raise ValueError(name)
        data = file.read_bytes()
        if not data or data.startswith(b"version https://git-lfs.github.com/spec/v1"):
            raise ValueError(name)
        # The archive hash also covers the initial CSVs. LiveStore owns those after installation.
        if not (name.startswith("Content/") and file.suffix == ".csv"):
            files[name] = sha256(data).hexdigest()
        item = ZipInfo("DRIV-Mac/" + name)
        item.create_system = 3
        item.external_attr = 0o100644 << 16
        bundle.writestr(item, data, compress_type=ZIP_DEFLATED)
for required in ("DrivOslo.uproject", "Source/DrivOslo/DrivMacUE.h", "Source/DrivOslo/DrivGameMode.cpp",
                 "Source/DrivOslo/Kong/KongDrivGameMode.cpp", "Content/DrivData/rider.drv"):
    if required not in files:
        raise ValueError(required)
digest = sha256(archive.read_bytes()).hexdigest()
(out / "project.json").write_text(json.dumps(dict(tag="mac-ride-beta-2", size=archive.stat().st_size,
    sha256=digest, files=files, ids=ids), sort_keys=True), encoding="utf8")
print("PASS", len(files), "fixed project files,", len(ids), "routes,", archive.stat().st_size, "bytes", digest)
