"""Pin the CI-verified France project and bundle its route cards for the Mac launcher."""
from base64 import b64encode
from hashlib import sha256
import json
import math
from pathlib import Path
import re
import stat
import sys
from zipfile import ZipFile

ROOT = "Brostein-France-049/"
ROAD = "Content/Rides/Norge/DrivData/"
REGIONS = {
    "paris": "Paris et Montmartre",
    "roubaix": "Roubaix et Arenberg",
    "azur": "Nice, Monaco et Menton",
    "ventoux": "Mont Ventoux",
    "oisans": "Alpe d’Huez et Oisans",
    "galibier": "Télégraphe et Galibier",
}
CARDS = [
    ("champs", "champs-4"),
    ("montmartre",),
    ("grand-final", "grand-seine"),
    ("roubaix",),
    ("mons",),
    ("enfer", "arenberg"),
    ("riviera", "riviera-retour"),
    ("madone", "madone-monaco"),
    ("corniches",),
    ("bedoin", "bedoin-retour"),
    ("malaucene", "malaucene-retour"),
    ("sault", "sault-retour"),
    ("huez",),
    ("balcons",),
    ("telegraphe", "telegraphe-valloire", "telegraphe-galibier"),
    ("galibier", "galibier-valloire", "galibier-double"),
]


def require(value, message):
    if not value:
        raise ValueError(message)


def route(z, key):
    base = ROOT + ROAD + key
    scene = z.read(base + ".bin").decode("utf-8-sig").splitlines()
    geometry = z.read(base + ".csv").splitlines()
    count = len(geometry)
    tag, route_id, area, rows, title = scene[0].split("\t")
    require(tag == "N47" and route_id == key and 30 <= count <= 150001 and
            int(rows) == count and area in REGIONS and title.strip(), "Invalid route header " + key)
    edges = [r.split("\t") for r in scene if r.startswith("S\t")]
    length = (count - 1) * 2
    require(float(edges[-1][2]) == length, "Inconsistent route length " + key)
    altitude = [float(row.split(b",")[2]) for row in geometry]
    require(all(math.isfinite(a) for a in altitude), "Invalid altitude " + key)
    ascent = round(sum(max(0.0, a - b) for a, b in zip(altitude[1:], altitude)))
    return area, dict(id=key, title=title, country="Frankrike", region=REGIONS[area],
                      platform="mac", description="", distance_m=length, ascent_m=ascent)


def manifest(archive):
    size = archive.stat().st_size
    require(0 < size <= 500_000_000, "Invalid France ZIP size")
    files, cards, ids, names = {}, [], [], set()
    with ZipFile(archive) as z:
        require(sum(i.file_size for i in z.infolist()) <= 800_000_000, "Oversized archive")
        for entry in z.infolist():
            name = entry.filename
            require(name.startswith(ROOT) and "\\" not in name and ":" not in name and
                    all(p not in ("", ".", "..") for p in name.rstrip("/").split("/")) and
                    name.casefold() not in names, "Unexpected ZIP path " + name)
            names.add(name.casefold())
            mode = stat.S_IFMT(entry.external_attr >> 16)
            require(mode in (0, stat.S_IFDIR if entry.is_dir() else stat.S_IFREG),
                    "Unsupported ZIP file type " + name)
            if entry.is_dir():
                continue
            path = name[len(ROOT):]
            require(entry.file_size > 0 and (path in ("DrivOslo.uproject", "Kartkilder.txt",
                    "Frankrike-kartdata.md", "france.json", "start.py", "README.md") or
                    re.fullmatch(r"(?:Source|Config|Content)/.+\.(?:cpp|h|cs|inl|ini|jpg|uasset|json|pcm|bgra|drv|csv|bin|dmap)",
                                 path)), "Unexpected file " + path)
            files[path] = sha256(z.read(entry)).hexdigest()
        required = {"DrivOslo.uproject", "Frankrike-kartdata.md", "Kartkilder.txt", "Content/Rides/Tempo.bgra",
                    "Config/DefaultEngine.ini", "Source/DrivOsloEditor.Target.cs", "Content/DrivData/rider.drv"}
        required.update("Source/DrivOslo/" + f for f in (
            "Network47.h", "Norway47.inl", "FranceScene.inl", "BrosteinFoil.inl",
            "DrivMacUE.h", "DrivMacSample.h", "DrivMacBridge.h", "DrivGameMode.cpp", "DrivTelemetry.cpp"))
        for area in REGIONS:
            required.update((ROAD + area + "48.bin", "Content/Rides/Maps/" + area + "48.dmap"))
        require(required <= files.keys(), "Missing project files " + str(sorted(required - files.keys())))
        for cpp in ("DrivGameMode.cpp", "DrivTelemetry.cpp"):
            require(b"DrivMacInput::Current()" in z.read(ROOT + "Source/DrivOslo/" + cpp),
                    "Missing Mac sensor support in " + cpp)
        for group in CARDS:
            routes, areas = [], set()
            for name in group:
                key = "fr-" + name
                area, item = route(z, key)
                ids.append(key)
                routes.append(item)
                areas.add(area)
            require(len(areas) == 1, "Variant from another map")
            photo = z.read(ROOT + "Content/Rides/RoutePhotos/fr-" + group[0] + "-1.jpg")
            require(photo.startswith(b"\xff\xd8") and len(photo) <= 2_000_000, "Invalid preview")
            cards.append(dict(area=areas.pop(), routes=routes, photo=b64encode(photo).decode("ascii")))
        require(len(cards) == 16 and len(ids) == len(set(ids)) == 28 and
                {c["area"] for c in cards} == REGIONS.keys(), "Incomplete France catalog")
    return dict(package=dict(tag="mac-ride-beta-5", files=files, ids=ids, size=size,
                             sha256=sha256(archive.read_bytes()).hexdigest()), cards=cards)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: make_manifest.py Brostein-France-049.zip France.json")
    result = manifest(Path(sys.argv[1]))
    with Path(sys.argv[2]).open("x", encoding="utf-8", newline="\n") as f:
        json.dump(result, f, ensure_ascii=False, separators=(",", ":"))
        f.write("\n")
    print("PASS France 16 cards, 28 routes, 6 maps,", len(result["package"]["files"]),
          "files, SHA-256", result["package"]["sha256"])
