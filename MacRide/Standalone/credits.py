"""Collect existing map and runtime notices for the Mac pilot."""
from pathlib import Path
import sys
import os


def credits(repo, game, *, flanders=False):
    atlas = (repo / "DRIV-Beta/Route/Atlas/Kartkilder.txt").read_text(encoding="utf-8-sig")
    installer = (repo / "DRIV-UE-Kilde/Installer/DRIV.txt").read_text(encoding="utf-8-sig")
    runtime = (game / "Contents/UE/NOTICES.txt").read_text(encoding="utf-8-sig")
    # Exclude Windows installation instructions and routes absent from the Mac catalog.
    full = os.getenv("BROSTEIN_FULL_CATALOG") == "1"
    if full:
        atlas += "\n" + (repo / "DRIV-Beta/Route/Network49/Norge-kartdata.md").read_text()
    else:
        atlas, _ = atlas.split("\nCalpe / Marina Alta" if flanders else "\nBelgia - Ronde van Vlaanderen\n")
    if full or os.getenv("BROSTEIN_FRANCE") == "1":
        atlas += "\n" + (repo / "DRIV-Beta/Route/Network49/Frankrike-kartdata.md").read_text()
    _, details = installer.split("KART OG KILDER    /    MAP DATA AND CREDITS\n")
    start, rest = details.split("\nOslo Free Ride (coming soon)\n")
    _, end = rest.split("\nMaridalen – lang runde / Gressbanen – Maridalen\n")
    details = start + "\nMaridalen – lang runde / Gressbanen – Maridalen\n" + end
    required = ["OpenStreetMap", "Kartverket", "Statens vegvesen", "Copernicus", "Unreal® Engine"]
    if not runtime.strip() or not all(name in details for name in required):
        raise ValueError("Review source notices before packaging")
    return "\n\n".join(section.strip() for section in (atlas, details, runtime)) + "\n"


if __name__ == "__main__":
    destination = Path(sys.argv[2])
    destination.write_text(credits(Path(__file__).resolve().parents[2], Path(sys.argv[1]), flanders=os.getenv("BROSTEIN_FLANDERS") == "1"), encoding="utf-8")
