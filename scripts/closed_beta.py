"""Offline acceptance checks for the beta library and recorded UE test runs."""
import argparse
import hashlib
import json
import math
import re
from collections import Counter
from pathlib import Path


def check(value, problem):
    if not value:
        raise ValueError(problem)


def read(path):
    return json.loads(path.read_bytes())


def verify_files(directory, rows):
    files = {}
    checked = {}
    for f in rows:
        sha, size, name = f["sha256"], f["size"], f["path"]
        check(re.fullmatch("[0-9a-f]{64}", sha) and 0 < size <= 80_000_000, name)
        check(name not in files and not name.startswith("/") and ".." not in name.split("/"), name)
        files[name] = sha
        if sha not in checked:
            obj = directory / sha
            check(obj.is_file() and not obj.is_symlink(), name)
            with obj.open("rb") as handle:
                check(hashlib.file_digest(handle, "sha256").hexdigest() == sha, name)
            checked[sha] = obj.stat().st_size
        check(checked[sha] == size, name)
    return files


def verify(feed, library, test_inventory):
    catalog = read(feed / "catalog.json")
    cards = catalog["routes"]
    expected = {k: x for x in cards for k in [x["id"], *x.get("variants", [])]}
    check(Counter(x["country"] for x in cards) == {"Norge": 25, "Frankrike": 16, "Spania": 6, "Belgia": 3}, "countries")
    check(len(expected) == 67 and sum(len(x.get("variants", [])) for x in cards) == 17, "variants")
    packages = {x["id"]: x for x in catalog["packages"]}
    check(len(packages) == len(catalog["packages"]), "duplicate package")
    check(set(packages) == {dep for r in cards for dep in r["depends"]}, "missing or unused file")
    windows = verify_files(feed, packages.values())
    manifest = read(library / "manifest.json")
    check(manifest["sequence"] == catalog["sequence"], "sequence")
    mac = verify_files(library / "objects", manifest["files"])
    check(all(mac.get(k) == digest for k, digest in windows.items()), "platform content mismatch")
    routes = manifest["routes"]
    check(len(routes) == len(expected) and {r["id"] for r in routes} == set(expected), "Mac route IDs")
    for r in routes:
        key = r["id"]
        card = expected[key]
        check(set(r["depends"]) == set(card["depends"]) and r["country"] == card["country"], key)
        check(r["distance_m"] > 0 and r["ascent_m"] >= 0 and "RoutePhotos/" + key + "-1.jpg" in mac, key)
        if key.startswith(("city-", "troll-", "geir-", "fr-")):
            sha = mac["Norge/DrivData/" + key + ".csv"]
            rows = (feed / sha).read_bytes().splitlines()
            check(2 * (len(rows) - 1) == r["distance_m"], key + " distance")
            for line in rows:
                xyz = line.split(b",")[:3]
                check(len(xyz) == 3 and all(math.isfinite(float(c)) for c in xyz), key + " position")
    if test_inventory:
        # A loopback fixture for Compact.swift. Never use this as a publication inventory.
        with test_inventory.open("x", encoding="utf8") as dst:
            json.dump([dict(name=f["sha256"], size=f["size"], state="uploaded",
                            digest="sha256:" + f["sha256"]) for f in manifest["files"]], dst)
    print(f"PASS 50 + 17 rides, {len(windows)} desktop dependencies, {len(mac)} Mac files")


def summarize(path):
    check((path / "done.txt").exists() and not (path / "timeout.txt").exists(), "incomplete run")
    check(not (path / "missing.txt").exists() and not list(path.rglob("*.dmp")), "crash or missing control")
    check("Launcher 0, game 0" in (path / "control.log").read_text("utf8", errors="replace"), "exit")
    rides = [p.read_text("utf-8-sig").split("|") for p in path.glob("plan-*.txt")]
    check(rides and all(r[1] == "251" for r in rides), "wrong power")
    samples = [p.read_text("utf-8-sig").split("|") for p in path.glob("fps-*.txt")]
    if samples:
        seconds = sum(float(row[3]) for row in samples)
        frames = sum(int(row[2]) for row in samples)
        check(seconds >= 3600 and len(rides) == 1, "under 60 minutes")
        check(all(row[0] == rides[0][0] for row in samples), "route change")
        print(f"{rides[0][0]} {seconds:.1f} s, {frames / seconds:.2f} fps, {max(float(x[1]) for x in samples):.1f} m")
    else:
        chosen = [s.split(":", 1)[1] for s in (path / "plan.txt").read_text("utf8").splitlines() if s.startswith("click route:")]
        check(len(set(chosen)) == 67 and Counter(chosen) == Counter(row[0] for row in rides), "wrong Unreal IDs")
        print("PASS 67 distinct rides entered, 251 W")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    audit = sub.add_parser("verify")
    audit.add_argument("feed", type=Path)
    audit.add_argument("library", type=Path)
    audit.add_argument("--test-inventory", type=Path)
    sub.add_parser("ride").add_argument("path", type=Path)
    args = parser.parse_args()
    if args.command == "verify":
        verify(args.feed, args.library, args.test_inventory)
    else:
        summarize(args.path)
