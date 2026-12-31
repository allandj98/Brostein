"""Lag en usignert rutekatalog fra Git-kildene uten Unreal eller installert spill."""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import runpy
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
UE = ROOT / "DRIV-UE-Kilde"


def read_source(path):
    """Les delene fra Git også når noen har pakket ut en kopi på maskinen."""
    parts = sorted(path.parent.glob(path.name + ".part[0-9][0-9]"))
    files = parts or [path]
    for f in files:
        if not f.is_file() or f.resolve() != f:
            raise ValueError(f"Mangler ordinær kildefil i prosjektet: {f}")
    data = b"".join(f.read_bytes() for f in files)
    if path.suffix == ".csv":
        return data.replace(b"\r\n", b"\n")
    if path.suffix == ".gz":
        return gzip.decompress(data)
    return data


def prepare(src, pack):
    # Gjenbruk prosjektets kontrollsummer og liste over tillatte kildefiler.
    audit = runpy.run_path(str(UE / "Test-RouteData.py"))
    if audit["verify"](ROOT, False):
        raise ValueError("Rett opp feil i rutedata før pakking.")
    names = set(audit["existing_inputs"]()) | dict(audit["records"]()).keys()
    rides = src / pack["RIDE"]
    road = rides / pack["ROAD"]
    for name in sorted(names):
        path = ROOT / name
        if name.startswith("DRIV-Kongsveien/Content/DrivData/"):
            dest = rides / pack["KONG"] / path.name
        elif name.startswith("DRIV-Beta/Content/DrivData/") and path.suffix in (".bin", ".be", ".csv", ".gz"):
            dest = road / path.name.removesuffix(".gz")
        elif name.startswith("DRIV-Beta/Route/HamarSpania/") and name.endswith(".bin.gz"):
            dest = road / path.stem
        elif name.startswith("DRIV-Beta/Route/Atlas/Maps/") and name.endswith(".dmap"):
            dest = rides / "Maps" / path.name
        elif name == "Web/Oslo.wav":
            dest = road / path.name
        else:
            continue
        data = read_source(path)
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data)
        if path.suffix == ".csv":
            # pack.geometry leser fra tjenestens kildestruktur.
            service = src / "Service" / name
            service.parent.mkdir(parents=True, exist_ok=True)
            service.write_bytes(data)


def check(feed, titles):
    catalog = json.loads((feed / "catalog.json").read_text(encoding="utf-8"))
    packages = catalog["packages"]
    routes = catalog["routes"]
    ids = {p["id"] for p in packages}
    used = {dep for route in routes for dep in route["depends"]}
    if ids != used or len(ids) != len(packages) or [r["id"] for r in routes] != list(titles):
        raise ValueError("Ufullstendig rutekatalog.")
    for item in packages:
        obj = feed / item["sha256"]
        with obj.open("rb") as stream:
            digest = hashlib.file_digest(stream, "sha256").hexdigest()
        if digest != obj.name or obj.stat().st_size != item["size"]:
            raise ValueError(f"Feil innhold i {item['path']}")
    return len(routes), len({p["sha256"] for p in packages})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="Ny mappe utenfor prosjektet")
    parser.add_argument("--sequence", required=True, type=int, help="Katalognummer")
    parser.add_argument("--network49", action="store_true", help="Pakk også rutene i Norge og Frankrike fra 0.4.9")
    args = parser.parse_args()
    output = args.output.resolve()
    if not 1 <= args.sequence <= 2147483647:
        parser.error("Velg et katalognummer fra 1 til 2147483647.")
    if output.is_relative_to(ROOT) or output.exists() or args.output.is_symlink():
        parser.error("Velg en ny mappe utenfor prosjektet.")
    pack = runpy.run_path(str(UE / "Launcher" / "pack.py"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as work:
        tmp = Path(work)
        src, feed = tmp / "src", tmp / "feed"
        prepare(src, pack)
        pack["build"](src, tmp / "slot", feed, tmp / "chunks", args.sequence,
                      include_network=args.network49)
        # A base-only feed remains available for older clients.
        titles = list(pack["TITLES"])
        if args.network49:
            extra = ROOT / "DRIV-Beta/Route/Network49/catalog49.json"
            titles.extend(r["id"] for r in json.loads(extra.read_bytes())["routes"])
        routes, objects = check(feed, titles)
        if args.network49:
            catalog = json.loads((feed / "catalog.json").read_bytes())
            variants = [v for r in catalog["routes"] for v in r.get("variants", [])]
            if len(variants) != len(set(variants)) or set(variants).intersection(titles):
                raise ValueError("Duplisert variant eller rute-ID")
            for route in catalog["routes"]:
                for variant in route.get("variants", []):
                    required = {f"norge.drivdata.{variant}.{ext}" for ext in ("csv", "bin")}
                    if not required.issubset(route["depends"]):
                        raise ValueError(f"Mangler filer for {variant}")
            print(f"{len(variants)} varianter kontrollert")
        feed.rename(output)
    print(f"Usignert katalog med {routes} ruter og {objects} objekter i {output}")


if __name__ == "__main__":
    main()
