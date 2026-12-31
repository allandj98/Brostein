"""Preserve the original channel shared by the Mac test launcher and Live."""
from pathlib import Path
import runpy

ROOT = Path(__file__).resolve().parents[1]


def base_routes(catalog):
    titles = runpy.run_path(str(ROOT / "DRIV-UE-Kilde/Launcher/pack.py"))["TITLES"]
    routes = [r for r in catalog["routes"] if r["platform"] == "windows" and r["id"] in titles]
    if len(titles) != 25 or len(routes) != len(titles) or {r["id"] for r in routes} != set(titles):
        raise ValueError("The legacy channel needs all 25 base routes exactly once")
    return routes
