"""Generate a DRIV 5.9 Unreal source project from tracked inputs. Python 3.11+, git and pwsh.

Default: the launcher will supply the live CSV, binary terrain and map files.
--offline: include the current complete route set, suitable for cooking on macOS.
Neither mode copies an engine, local app state, Fab products or compiled game code.
"""
import argparse
import json
from pathlib import Path
import re
import runpy
import shutil
import subprocess
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parents[2]
BETA = "DRIV-Beta"
KONG = "DRIV-Kongsveien"
UE = "DRIV-UE-Kilde"
TRACKED = set(subprocess.check_output(
    ["git", "ls-files", "-z"], cwd=ROOT).decode("utf-8").rstrip("\0").split("\0"))


def need(test, message):
    if not test:
        raise RuntimeError(message)


def original(name):
    file = ROOT / name
    need(name in TRACKED and file.resolve() == file and file.is_file(), f"Missing public input: {name}")
    return file


def place(name, dest):
    f = original(name)
    dest.parent.mkdir(exist_ok=True, parents=True)
    shutil.copyfile(f, dest)


def sources(temp, project):
    # Run the same merger as Windows, using an isolated mirror so no loose
    # file or uncommitted local module can be picked up by Get-ChildItem.
    stage = temp / "source"
    for name in sorted(TRACKED):
        if (name.startswith((BETA + "/Source/", KONG + "/Source/", UE + "/Hub/"))
                and name.endswith((".cs", ".h", ".cpp", ".inl"))):
            place(name, stage / name)
    for item in ("SourceChecks.ps1", "Merge-Worlds.ps1", "ManualPlayback.inl", "RouteFinish.inl"):
        place(f"{UE}/{item}", stage / UE / item)
    # .NET file calls in the canonical PowerShell scripts need POSIX separators
    # on Linux/macOS. Only change quoted file paths, never regexes or C++ code.
    script = original(UE + "/Build-Hub.ps1").read_text(encoding="utf-8-sig")
    for part in ("$PSScriptRoot", "$Original", "$Module", "$Project", "$Work"):
        script = re.sub(r'"' + re.escape(part) + r'\\[^"\n]+"',
                        lambda match: match.group().replace("\\", "/"), script)
    script = script.replace("'Project\\Source\\DrivOslo'", "'Project/Source/DrivOslo'")
    script = script.replace("'Project\\Config'", "'Project/Config'")
    entry = stage / UE / "Build-Hub.ps1"
    entry.write_bytes(script.encode())
    merge = stage / UE / "Merge-Worlds.ps1"
    text = merge.read_text(encoding="utf-8-sig")
    merge.write_bytes(text.replace(r"$World\Source\DrivOslo", "$World/Source/DrivOslo").encode())
    work = temp / "build"
    subprocess.run(["pwsh", "-NoProfile", "-NonInteractive", "-File", str(entry),
                    "-Work", str(work), "-GenerateOnly"], cwd=stage, check=True)
    module = work / "Project/Source/DrivOslo"
    need((module / "Kong/KongDrivGameMode.cpp").is_file(), "Missing Kongsveien module")
    shutil.copytree(module, project / "Source/DrivOslo")
    for target in ("DrivOslo", "DrivOsloEditor"):
        name = f"Source/{target}.Target.cs"
        place(f"{BETA}/{name}", project / name)
    for item in ("DrivOslo.uproject", "Config/DefaultEngine.ini", "Config/DefaultGame.ini", "Config/DefaultInput.ini"):
        place(f"{BETA}/{item}", project / item)
    ini = project / "Config/DefaultGame.ini"
    config = ini.read_text(encoding="utf-8-sig")
    need("[/Script/UnrealEd.ProjectPackagingSettings]" in config, "Packaging settings missing")
    # The packaged game must be able to read the same loose content as the editor.
    config = config.replace('+DirectoriesToAlwaysStageAsUFS=(Path="DrivData")',
                            '+DirectoriesToAlwaysStageAsNonUFS=(Path="DrivData")')
    config = config.replace('+DirectoriesToAlwaysStageAsUFS=(Path="DRIVVoice")',
                            '+DirectoriesToAlwaysStageAsNonUFS=(Path="Rides")')
    need('StageAsNonUFS=(Path="Rides")' in config, "Rides would be omitted from Cook")
    ini.write_bytes(config.encode())


def content(temp, project, offline):
    assets = project / "Content"
    rides = assets / "Rides"
    road = rides / "Norge/DrivData"
    city = rides / f"{KONG}/DrivData"
    if offline:
        prep = runpy.run_path(str(original("Ruter/pakk.py")))
        pack = runpy.run_path(str(original(UE + "/Launcher/pack.py")))
        prep["prepare"](temp / "pack", pack)
        packed = temp / "pack" / pack["RIDE"]
        # Exclude Web audio and unrelated package objects. Route geometry,
        # terrain, atlases and scenery are data, identical to the live feed.
        for sub in ("Norge/DrivData", KONG + "/DrivData", "Maps"):
            for f in sorted((packed / sub).iterdir()):
                if f.suffix in (".csv", ".bin", ".dmap"):
                    dst = rides / sub / f.name
                    dst.parent.mkdir(exist_ok=True, parents=True)
                    shutil.copyfile(f, dst)
    for world, path in ((BETA, assets / "DrivData"), (KONG, city)):
        for name in ("forest.pcm", "numbers.bgra", "oslo.json", "peloton.drv", "rider.drv", "tryvann.csv"):
            place(f"{world}/Content/DrivData/{name}", path / name)
    for name in sorted(TRACKED):
        if name.startswith(f"{BETA}/Content/DrivMaterials/") and name.endswith(".uasset"):
            place(name, assets / "DrivMaterials" / Path(name).name)
    cards = json.loads(original("Ruter/katalog.json").read_bytes())["routes"]
    routes = [r["id"] for r in cards if r["platform"] == "windows"]
    need(len(set(routes)) == len(routes) == 19, "Unexpected Unreal route catalog")
    mode = (project / "Source/DrivOslo/DrivGameMode.cpp").read_text(encoding="utf-8")
    for route in routes:
        need(re.fullmatch("[a-z0-9-]+", route), "Unexpected route key")
        if route not in {"kongsveien", "tryvann"}:
            need(f'"{route}"' in mode, f"Route not supported by mode: {route}")
        for n in [1, 2]:
            photo = f"RoutePhotos/{route}-{n}.jpg"
            place(f"{UE}/{photo}", rides / photo)
    place(BETA + "/Route/Atlas/Kartkilder.txt", project / "Kartkilder.txt")
    if offline:
        for name in ("city.bin", "kongsveien.csv", "trees.bin", "trams.bin", "rider.drv"):
            need((city / name).is_file(), f"No Kongsveien {name}")
        for name in ("kopparen-land.bin", "lysebotn.csv", "tryvann-tarn.csv", "torrox-relief.bin",
                     "hamar-arena.bin", "hamar-flora.bin", "gasbu-arena.bin",
                     *(f"hamar-extra{i}.bin" for i in range(6))):
            need((road / name).is_file(), f"Missing road data {name}")
        for route in routes:
            if route.startswith(("hamar-", "torrox-")):
                suffixes = [".bin", ".csv"]
                if route.startswith("torrox-"):
                    suffixes.extend(("-places.bin", "-green.bin"))
                for suffix in suffixes:
                    need((road / (route + suffix)).is_file(), f"Missing {route}{suffix}")
        need((rides / "Maps/oslo.dmap").is_file(), "Missing map atlas")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--offline", action="store_true")
    args = parser.parse_args()
    dest = args.destination.resolve()
    need(not dest.exists() and not args.destination.is_symlink() and not dest.is_relative_to(ROOT),
         "Choose a fresh output directory outside the Git checkout")
    dest.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=dest.parent) as scratch:
        temp = Path(scratch)
        project = temp / "DRIV-Mac"
        sources(temp, project)
        content(temp, project, args.offline)
        names = set()
        size = 0
        for f in project.rglob("*"):
            if not f.is_file():
                continue
            name = f.relative_to(project).as_posix().casefold()
            need(name not in names and not f.is_symlink() and f.stat().st_size,
                 f"Ambiguous or empty project path {name}")
            need(f.suffix.lower() in {".uproject", ".ini", ".cs", ".cpp", ".h", ".inl", ".pcm",
                                      ".bgra", ".json", ".drv", ".csv", ".bin", ".dmap", ".uasset",
                                      ".jpg", ".txt"}, f"Unexpected file type {name}")
            names.add(name)
            size += f.stat().st_size
        need("content/drivmaterials/m_drivcolour.uasset" in names, "Missing Unreal material")
        project.rename(dest)
        print(f"DRIV Unreal 5.9, {len(names)} public files, {size} bytes, 19 route modes, "
              f"{'offline' if args.offline else 'live data required'}")


if __name__ == "__main__":
    main()
