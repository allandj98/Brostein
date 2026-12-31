"""Make a new, unsigned route directory using verified GitHub release metadata."""
import json
from pathlib import Path
import shutil
import sys


def compact(source, target, assets):
    published = {a["name"]: a["size"] for a in assets
                 if a["state"] == "uploaded" and a.get("digest") == "sha256:" + a["name"]}
    manifest = json.loads((source / "manifest.json").read_bytes())
    if manifest.get("remote"):
        raise ValueError("Expected a complete offline library")
    # Keep the start screen, common runtime data and Tryvann available offline.
    keep = set(next(r["depends"] for r in manifest["routes"] if r["id"] == "tryvann"))
    keep.add("norge.drivdata.tryvann.csv")
    local = set()
    for f in manifest["files"]:
        path = f["path"]
        if (published.get(f["sha256"]) != f["size"]
                or path.lower().replace("/", ".") in keep
                or not path.endswith((".csv", ".bin", ".dmap", ".base", ".dhd", ".be"))):
            local.add(f["sha256"])
    remote = {f["sha256"] for f in manifest["files"]} - local
    if not remote:
        raise ValueError("No matching GitHub release assets")
    target.mkdir()
    objects = target / "objects"
    objects.mkdir()
    for obj in local:
        if len(obj) != 64 or any(c not in "0123456789abcdef" for c in obj):
            raise ValueError("Invalid object name")
        shutil.copyfile(source / "objects" / obj, objects / obj)
    manifest["remote"] = sorted(remote)
    (target / "manifest.json").write_text(json.dumps(manifest))
    print(f"{len(remote)} objects from GitHub, {len(local)} bundled")


if __name__ == "__main__":
    source, target, inventory = map(Path, sys.argv[1:])
    compact(source, target, json.loads(inventory.read_bytes()))
