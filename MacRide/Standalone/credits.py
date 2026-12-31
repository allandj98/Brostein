"""Collect existing map and runtime notices for the 19-route pilot."""
from pathlib import Path
import sys


def credits(repo, game):
    atlas = (repo / "DRIV-Beta/Route/Atlas/Kartkilder.txt").read_text(encoding="utf-8-sig")
    installer = (repo / "DRIV-UE-Kilde/Installer/DRIV.txt").read_text(encoding="utf-8-sig")
    runtime = (game / "Contents/UE/NOTICES.txt").read_text(encoding="utf-8-sig")
    # Exclude Windows installation instructions and routes absent from the Mac catalog.
    atlas, _ = atlas.split("\nBelgia - Ronde van Vlaanderen\n")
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
    destination.write_text(credits(Path(__file__).resolve().parents[2], Path(sys.argv[1])), encoding="utf-8")
