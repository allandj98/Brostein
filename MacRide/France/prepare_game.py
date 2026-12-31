"""Build an offline Brostein France developer project from the 049 Git checkout."""
import argparse
import gzip
import hashlib
import io
import json
from pathlib import Path
import re
import runpy
import shutil
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
AREAS = {"paris", "roubaix", "azur", "ventoux", "oisans", "galibier"}
ROAD = "Norge/DrivData"


def need(ok, reason):
    if not ok:
        raise ValueError(reason)


def install_package(network, rides, pkg):
    target = pkg["path"]
    need(re.fullmatch(r"(?:Maps/[a-z]+48\.dmap|Norge/DrivData/(?:[a-z]+48\.bin|fr-[a-z0-9-]+\.(?:bin|csv)))",
                      target), f"Unexpected France data path {target}")
    dest = rides / target
    size = pkg["size"]
    need(0 < size <= 80_000_000, f"Unexpected package size for {target}")
    parts = pkg["files"]
    stem = dest.name if dest.suffix == ".dmap" else dest.name + ".gz"
    expected = [stem] if len(parts) == 1 else [f"{stem}.part{i+1:02}" for i in range(len(parts))]
    need(1 <= len(parts) <= 8 and parts == expected, f"Check package ordering for {target}")
    data = bytearray()
    for part in parts:
        src = network / "data" / part
        need(src.resolve(strict=True) == src and src.is_file(), f"Missing source {src}")
        data += src.read_bytes()
    if stem.endswith(".gz"):
        with gzip.GzipFile(fileobj=io.BytesIO(data)) as archive:
            data = archive.read(size + 1)
    need(len(data) == size and hashlib.sha256(data).hexdigest() == pkg["sha256"],
         f"Size or SHA-256 mismatch for {target}")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with dest.open("xb") as stream:
        stream.write(data)


def install_routes(network, project):
    rides = project / "Content/Rides"
    catalog = json.loads((network / "catalog49.json").read_bytes())
    cards = [r for r in catalog["routes"] if r["id"].startswith("fr-")]
    need(len(cards) == 16 and {r["area"] for r in cards} == AREAS, "Expected the 049 France catalog")
    deps = {key for card in cards for key in card["depends"]}
    packages = [x for x in catalog["packages"] if x["id"] in deps]
    need(len(packages) == len(deps) == len({x["id"] for x in packages}) == 68,
         "Missing or duplicate France packages")
    for pkg in packages:
        install_package(network, rides, pkg)
    menu = {}
    for card in cards:
        area = card["area"]
        need((rides / "Maps" / (area + "48.dmap")).is_file() and
             (rides / ROAD / (area + "48.bin")).is_file(), f"Missing map or terrain for {area}")
        for key in [card["id"], *card.get("variants", [])]:
            need(re.fullmatch(r"fr-[a-z0-9-]+", key) and key not in menu, "Invalid or duplicate route ID")
            # Match Network47.h and DrivGameMode.cpp before offering a course in the menu.
            track = rides / ROAD / key
            rows = len(track.with_suffix(".csv").read_bytes().splitlines())
            with track.with_suffix(".bin").open(encoding="utf-8-sig") as file:
                header = file.readline().rstrip("\n").split("\t")
            need(30 <= rows <= 150001 and len(header) == 5 and header[:4] == ["N47", key, area, str(rows)],
                 f"Course geometry does not match the scene for {key}")
            menu[key] = {"title": header[4], "region": card["region"], "km": (rows - 1) * 0.002}
    need(len(menu) == 28, "Expected 16 routes and 12 variants")
    (project / "france.json").write_text(json.dumps(menu, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    shutil.copyfile(network / "Frankrike-kartdata.md", project / "Frankrike-kartdata.md")
    print(f"{len(menu)} routes, {len(packages)} SHA-256 checks passed, {sum(x['size'] for x in packages)} bytes")
    return cards


def prepare(repo, network, dest):
    # Reuse the checked-in PowerShell generator and its tracked-input allowlist.
    # This deliberately skips make_project.content() and its 19-route online catalog.
    generator = runpy.run_path(str(repo / "MacRide/Project/make_project.py"))
    place = generator["place"]
    dest.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=dest.parent) as scratch:
        temp = Path(scratch)
        project = temp / "Brostein-France"
        generator["sources"](temp, project)
        descriptor = project / "DrivOslo.uproject"
        settings = json.loads(descriptor.read_bytes())
        settings["Description"] = "Brostein - Frankrike"
        descriptor.write_text(json.dumps(settings, indent=2) + "\n", encoding="utf-8")
        module = project / "Source/DrivOslo"
        for name in ("FranceScene.inl", "Network47.h", "Norway47.inl", "BrosteinFoil.inl"):
            need((module / name).is_file(), f"Expected the 049 source checkout. Missing {name}")
        for ini in (project / "Config").glob("*.ini"):
            text = re.sub(r"(?im)^.*SecurityToken.*$", "", ini.read_text(encoding="utf-8-sig"))
            text = text.replace("GlobalDefaultGameMode=/Script/DrivOslo.KongDrivGameMode",
                                "GlobalDefaultGameMode=/Script/DrivOslo.DrivGameMode")
            text = text.replace("ProjectName=DrivOslo", 'ProjectName=Brostein\nProjectDisplayedTitle=NSLOCTEXT("Brostein", "FranceTitle", "Brostein - Frankrike")')
            ini.write_text(text, encoding="utf-8")
        need("GlobalDefaultGameMode=/Script/DrivOslo.DrivGameMode" in
             (project / "Config/DefaultEngine.ini").read_text(encoding="utf-8"), "Missing game mode")
        # The editor reads ProjectContentDir directly. Do not apply the standalone
        # sandbox redirect or touch the installed application, feed or account.
        runpy.run_path(str(repo / "MacRide/Bridge/patch.py"))["patch"](project)
        cards = install_routes(network, project)
        content = project / "Content"
        for item in ("forest.pcm", "numbers.bgra", "oslo.json", "peloton.drv", "rider.drv", "tryvann.csv"):
            place(f"DRIV-Beta/Content/DrivData/{item}", content / "DrivData" / item)
        for name in sorted(generator["TRACKED"]):
            if name.startswith("DRIV-Beta/Content/DrivMaterials/") and name.endswith(".uasset"):
                place(name, content / "DrivMaterials" / Path(name).name)
        need((content / "DrivMaterials/M_DrivColour.uasset").is_file(), "Missing Unreal material")
        place("DRIV-UE-Kilde/Brand/Tempo.bgra", content / "Rides/Tempo.bgra")
        for card in cards:
            for n in (1, 2):
                photo = f"RoutePhotos/{card['id']}-{n}.jpg"
                place("DRIV-UE-Kilde/" + photo, content / "Rides" / photo)
        place("DRIV-Beta/Route/Atlas/Kartkilder.txt", project / "Kartkilder.txt")
        shutil.copyfile(HERE / "start.py", project / "start.py")
        shutil.copyfile(HERE / "README.md", project / "README.md")
        need(not dest.exists() and not dest.is_symlink(), "Destination already exists")
        project.rename(dest)
    print(f'Prepared {dest}\nRun on macOS: python3 "{dest / "start.py"}"')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="new project path outside the Git checkout")
    parser.add_argument("--repo", type=Path, default=HERE.parents[1])
    parser.add_argument("--network", type=Path, help="optional separate Network49 source directory")
    args = parser.parse_args()
    repo = args.repo.resolve(strict=True)
    network = (args.network or repo / "DRIV-Beta/Route/Network49").resolve(strict=True)
    dest = args.destination.resolve()
    need(not args.destination.is_symlink() and not dest.exists() and
         not dest.is_relative_to(repo) and not dest.is_relative_to(network),
         "Choose a new destination outside the repository and the network data")
    prepare(repo, network, dest)


if __name__ == "__main__":
    main()
