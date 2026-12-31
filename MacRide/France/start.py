"""Start Brostein France on macOS in Unreal Engine 5.9 game mode."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
UE = "/Users/Shared/Epic Games/UE_5.9"


def choose(menu):
    print("Brostein · Frankrike")
    region = None
    for n, (key, route) in enumerate(menu.items(), 1):
        if route["region"] != region:
            region = route["region"]
            print(f"\n{region}")
        print(f"{n:2}. {route['title']}  ·  {route['km']:.1f} km  ({key})")
    print()


def commands(engine, route, watts):
    project = str(HERE / "DrivOslo.uproject")
    build = engine / "Engine/Build/BatchFiles/Mac/Build.sh"
    editor = engine / "Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
    return [
        (engine, ["/usr/bin/xcodebuild", "-version"]),
        (engine, ["/usr/bin/xcrun", "--find", "metal"]),
        (engine, ["/bin/bash", str(build), "DrivOsloEditor", "Mac", "Development",
                  "-Project=" + project, "-WaitMutex", "-NoHotReloadFromIDE"]),
        (HERE, [str(editor), project, "/Engine/Maps/Entry", "-game",
                "-DrivNorge=" + route, f"-DrivManualWatts={watts}", "-DrivPersona=0",
                "-RiderHeight=175", "-RiderBuild=1", "-KitBike=0",
                "-windowed", "-ResX=1440", "-ResY=810", "-NoSplash"]),
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("route", nargs="?", help="route number or ID, e.g. fr-champs")
    parser.add_argument("--list", action="store_true", help="show all routes and exit")
    parser.add_argument("--engine", type=Path, default=os.environ.get("UE_5_9", UE))
    parser.add_argument("--watts", type=int, default=220)
    args = parser.parse_args()
    menu = json.loads((HERE / "france.json").read_bytes())
    if args.route is None or args.list:
        choose(menu)
    if args.list:
        return
    route = args.route or input("Velg rutenummer eller ID [1] ").strip() or "1"
    if route.isdecimal() and 1 <= int(route) <= len(menu):
        route = list(menu)[int(route) - 1]
    if route not in menu:
        parser.error("Ukjent rute. Se --list.")
    if not 0 <= args.watts <= 1800:
        parser.error("Velg 0–1800 watt.")
    if sys.platform != "darwin":
        parser.error("Oppstart krever macOS med Unreal Engine 5.9, Xcode og Metal.")
    engine = args.engine.expanduser().resolve()
    steps = commands(engine, route, args.watts)
    if not Path(steps[2][1][1]).is_file() or not Path(steps[3][1][0]).is_file():
        parser.error("Angi UE_5.9-mappen med --engine.")
    print(f"Brostein · {menu[route]['title']} · {args.watts} W", flush=True)
    for cwd, command in steps:
        if cwd == HERE:
            print("Trykk mellomrom når du ser rytteren.", flush=True)
        subprocess.run(command, cwd=cwd, check=True)


if __name__ == "__main__":
    main()
