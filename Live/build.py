"""Build the read-only beta channel from the verified route package and previews."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
import runpy

ROOT = Path(__file__).resolve().parents[1]
ROUTES = ROOT / "Ruter"
DATA = ROOT / "DRIV-Beta" / "Content" / "DrivData"
ARCHIVE = ROOT / "DRIV-Beta" / "Route" / "HamarSpania"
READ = runpy.run_path(str(ROUTES / "pakk.py"))["read_source"]
FIELDS = ("id", "title", "region", "country", "description", "distance_m", "ascent_m", "platform")
LOCAL = {"driv-kongsveien.drivdata." + f for f in
         ("rider.drv", "peloton.drv", "forest.pcm", "oslo.json", "numbers.bgra")}
ROAD = "Norge/DrivData/"
ALLOWED = re.compile(r"(?:Norge/DrivData/rvv(?:blue|red|yellow)\.be|Maps/[a-z0-9-]+\.dmap|(?:Norge|DRIV-Kongsveien)/DrivData/"
                     r"[a-z0-9-]+(?:\.[0-9]{3}\.dhd|\.(?:bin|csv|base)))")


def build(feed, output, source, sequence):
    if not re.fullmatch("[0-9a-f]{40}", source) or not 0 < sequence < 2**63:
        raise ValueError("Expected a source SHA and a positive run ID")
    if output.is_relative_to(ROOT) or output.exists():
        raise ValueError("Use a new directory outside the project")
    catalog = json.loads((feed / "catalog.json").read_bytes())
    meta = json.loads((ROUTES / "katalog.json").read_bytes())
    selected = runpy.run_path(str(ROUTES / "legacy.py"))["base_routes"](meta)
    active = {r["id"]: r for r in selected}
    if len(catalog["routes"]) != len(active) or set(active) != {r["id"] for r in catalog["routes"]}:
        raise ValueError("Unexpected route set")
    objects = output / "objects"
    objects.mkdir(parents=True)
    entries, routes, ids = {}, [], set()

    def add(path, data, package=None):
        digest = sha256(data).hexdigest()
        if not data or path in entries:
            raise ValueError(path)
        item = dict(path=path, size=len(data), sha256=digest, windows=package is not None)
        if package is not None:
            if digest != package["sha256"] or len(data) != package["size"]:
                raise ValueError(f"Damaged package {path}")
            item["id"] = package["id"]
        entries[path] = item
        if not (objects / digest).exists():
            (objects / digest).write_bytes(data)

    for p in catalog["packages"]:
        path, key, digest = p["path"], p["id"], p["sha256"]
        if key in ids or key != path.lower().replace("/", "."):
            raise ValueError(key)
        ids.add(key)
        if key in LOCAL:
            continue
        if not ALLOWED.fullmatch(path) or not re.fullmatch("[0-9a-f]{64}", digest):
            raise ValueError(path)
        add(path, READ(feed / digest), p)
        if path.endswith(".base"):
            filename = Path(path).stem + ".bin"
            add(ROAD + filename, READ(ARCHIVE / (filename + ".gz")))
    add(ROAD + "tryvann.csv", READ(DATA / "tryvann.csv"))

    for game in catalog["routes"]:
        key = game["id"]
        route = active[key]
        if not re.fullmatch("[a-z0-9-]+", key) or not set(game["depends"]) <= ids:
            raise ValueError(key)
        rec = {field: route[field] for field in FIELDS}
        rec.update(line=game["line"], depends=game["depends"])
        routes.append(rec)
        for n in (1, 2):
            path = f"RoutePhotos/{key}-{n}.jpg"
            add(path, READ(ROOT / "DRIV-UE-Kilde" / path))
        folder = ROUTES / route["folder"]
        if not folder.resolve().is_relative_to(ROUTES) or folder.name != key:
            raise ValueError(key)
        add(f"Profiles/{key}.svg", READ(folder / "profil.svg"))

    manifest = dict(schema=1, sequence=sequence, source=source, files=list(entries.values()), routes=routes)
    data = json.dumps(manifest, ensure_ascii=False, allow_nan=False, separators=(",", ":")).encode()
    (output / "live.json").write_bytes(data)
    print(f"{len(routes)} routes, {len(entries)} files, {len(data)} manifest bytes")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("feed", type=Path)
    cli.add_argument("output", type=Path)
    cli.add_argument("--source", required=True)
    cli.add_argument("--sequence", required=True, type=int)
    options = cli.parse_args()
    build(options.feed.resolve(), options.output.resolve(), options.source, options.sequence)
