"""Build the read-only, content-addressed route library before signing."""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys

feed, seed, out = map(Path, sys.argv[1:])
repo = Path(__file__).resolve().parents[2]
catalog = json.loads((feed / "catalog.json").read_text())
dependencies = {r["id"]: r["depends"] for r in catalog["routes"]}
routes = [dict(r, depends=dependencies[r["id"]])
          for r in json.loads((repo / "Ruter/katalog.json").read_text())["routes"]
          if r["platform"] == "windows"]
if len(routes) != 19 or len(dependencies) != 19:
    raise ValueError("Expected the 19 Beta 3 routes")
objects = out / "objects"
objects.mkdir(parents=True)
files = {}


def add(path, source, expected=None):
    data = source.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if expected and (digest != expected["sha256"] or len(data) != expected["size"]):
        raise ValueError(path)
    if path in files and digest != files[path]["sha256"]:
        raise ValueError(path)
    files[path] = dict(path=path, size=len(data), sha256=digest)
    if not (objects / digest).exists():
        shutil.copyfile(source, objects / digest)


for item in catalog["packages"]:
    add(item["path"], feed / item["sha256"], item)
for name in ("tryvann.csv", "forest.pcm", "numbers.bgra", "oslo.json", "peloton.drv", "rider.drv"):
    add("Norge/DrivData/" + name, seed / "Content/DrivData" / name)
for route in routes:
    photo = f'RoutePhotos/{route["id"]}-1.jpg'
    add(photo, repo / "DRIV-UE-Kilde" / photo)
source = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip()
(out / "manifest.json").write_text(json.dumps(dict(schema=1, sequence=catalog["sequence"],
    source=source, routes=routes, files=list(files.values()))))
