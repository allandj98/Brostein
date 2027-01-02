"""Build the read-only, content-addressed route library before signing."""
import hashlib
import json
import math
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess
import sys


def road_times(path):
    """Read the same generated road-bike data as HubPlanner, without resimulating."""
    source = path.read_text(encoding="utf-8")

    def samples(name):
        row = re.search(rf"\b{name}\[\]\s*=\s*\{{([^}}]+)\}}", source)
        if not row:
            raise ValueError(f"Missing {name} in {path}")
        return [int(n) for n in row[1].split(",")]

    riders = samples("RiderSamples")
    powers = samples("PowerSamples")
    mass = riders.index(90)
    power = powers.index(220)
    times = {}
    # plan-times.mjs emits one JSON-shaped C++ initializer per surface.
    for key, body in re.findall(r'^\{TEXT\("([^"]+)"\),(.+)\},$', source, re.M):
        length, _, _, _, gravel, bikes = json.loads("[" + body.replace("{", "[").replace("}", "]") + "]")
        if not gravel:
            if key in times:
                raise ValueError(f"Duplicate road plan for {key}")
            if (len(bikes) != 3 or any(len(bike) != len(riders) for bike in bikes)
                    or any(len(row) != len(powers) for bike in bikes for row in bike)):
                raise ValueError(f"Invalid planner matrix for {key}")
            times[key] = (length, bikes[0][mass][power], dict(mass=riders, power=powers, seconds=bikes))
    return times


feed, seed, out = map(Path, sys.argv[1:])
repo = Path(__file__).resolve().parents[2]
catalog = json.loads((feed / "catalog.json").read_text())
dependencies = {r["id"]: r["depends"] for r in catalog["routes"]}
mac_routes = runpy.run_path(str(repo / "MacRide/routes.py"))["mac_routes"]
full = os.getenv("BROSTEIN_FULL_CATALOG") == "1"
lines = {r["id"]: r.get("line") for r in catalog["routes"]}
routes = [dict(r, depends=dependencies[r["id"]], line=lines[r["id"]])
          for r in mac_routes(repo / "Ruter/katalog.json", full=full, flanders=os.getenv("BROSTEIN_FLANDERS") == "1")]
if full:
    plans = road_times(repo / "DRIV-UE-Kilde/Hub/HubPlanData.inl")
    for route in routes:
        length, seconds, route["plan"] = plans[route["id"]]
        if length != route["distance_m"]:
            raise ValueError(f"Stale road plan for {route['id']}")
        route["seconds220"] = seconds
photos = {}
if full or os.getenv("BROSTEIN_FRANCE") == "1":
    network = repo / "DRIV-Beta/Route/Network49"
    metadata = {r["id"]: r for r in json.loads((network / "network47.json").read_bytes())}
    packages = {p["id"]: p for p in catalog["packages"]}
    prefixes = ("fr-", "city-", "troll-", "geir-") if full else ("fr-",)
    for card in catalog["routes"]:
        if not card["id"].startswith(prefixes):
            continue
        for key in [card["id"], *card.get("variants", [])]:
            entry = metadata[key]
            if entry["area"] != card["area"] or key in photos:
                raise ValueError(key)
            csv = packages["norge.drivdata." + key + ".csv"]
            rows = (feed / csv["sha256"]).read_bytes().splitlines()
            if len(rows) != entry["rows"] or not 30 <= len(rows) <= 150001:
                raise ValueError(key)
            heights = [float(row.split(b",")[2]) for row in rows]
            ascent = round(sum(max(0, b-a) for a, b in zip(heights, heights[1:])))
            # Windows ships a representative track for each family. Variants
            # have their own two-metre Unreal lane in the same signed package.
            line = lines.get(key)
            if key != card["id"]:
                line = []
                for idx in range(200):
                    row = rows[round(idx * (len(rows) - 1) / 199)]
                    x, y, z = map(float, row.split(b",")[:3])
                    line.append([round(x), -round(y), round(z, 1)])
            routes.append(dict(id=key, title=entry["name"], country=card["country"], region=card["region"], line=line,
                               description=entry["description"], platform="windows", distance_m=2*(len(rows)-1),
                               ascent_m=ascent, depends=card["depends"], seconds220=entry["seconds220"]))
            photos[key] = card["id"]
    if not full and len(photos) != 28:
        raise ValueError("Expected 16 French courses and 12 variants")
if full:
    for route in routes:
        line = route["line"]
        if not line or not 2 <= len(line) <= 512 or not all(
                len(p) == 3 and all(math.isfinite(v) and abs(v) <= 1e7 for v in p) for p in line):
            raise ValueError(f"Invalid map or elevation profile for {route['id']}")
    expected = [key for card in catalog["routes"] for key in [card["id"], *card.get("variants", [])]]
    if len(catalog["routes"]) != 50 or len(set(expected)) != 67 or sorted(expected) != sorted(r["id"] for r in routes):
        raise ValueError("Expected all 50 courses and 17 variants exactly once")
    if not all(type(r["seconds220"]) is int and 0 < r["seconds220"] <= 604800 for r in routes):
        raise ValueError("Invalid 90 kg / 220 W reference time")
required = {dep for route in routes for dep in route["depends"]}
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
    if item["id"] in required:
        add(item["path"], feed / item["sha256"], item)
        required.remove(item["id"])
if required:
    raise ValueError(f"Missing Mac packages: {sorted(required)}")
for name in ("tryvann.csv", "forest.pcm", "numbers.bgra", "oslo.json", "peloton.drv", "rider.drv"):
    add("Norge/DrivData/" + name, seed / "Content/DrivData" / name)
for route in routes:
    photo = f'RoutePhotos/{route["id"]}-1.jpg'
    parent = photos.get(route["id"], route["id"])
    add(photo, repo / "DRIV-UE-Kilde/RoutePhotos" / f"{parent}-1.jpg")
source = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip()
(out / "manifest.json").write_text(json.dumps(dict(schema=1, sequence=catalog["sequence"],
    source=source, routes=routes, files=list(files.values()))))
