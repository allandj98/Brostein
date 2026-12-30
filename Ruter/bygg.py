"""Oppdater ruteoversikten eller sjekk den mot spillkildene uten å skrive filer."""
import argparse
import json
from pathlib import Path
import re
import runpy
import subprocess

from profil import render

BASE = Path(__file__).resolve().parent
ROOT = BASE.parent
PHOTO = "DRIV-UE-Kilde/RoutePhotos"
PACK = runpy.run_path(str(ROOT / "DRIV-UE-Kilde/Launcher/pack.py"))
TITLES = PACK["TITLES"]


def fmt(m):
    return f"{m} m" if m < 1000 else f"{m / 1000:.3f}".rstrip("0").rstrip(".").replace(".", ",") + " km"


def source(link):
    if not re.fullmatch(r"[a-zA-Z0-9_./-]+", link) or ".." in link.split("/"):
        raise ValueError(f"Ugyldig kilde {link}")
    path = ROOT / link
    if not path.exists() or path.resolve() != path or not path.is_relative_to(ROOT):
        raise ValueError(f"Mangler kilde {link}")
    return link


def route_page(r, meta):
    base = "../../../../"
    name = r["title"]
    desc = meta["description"]
    note = meta.get("notes", "")
    photos = " ".join(f'<img src="{base}{f}" alt="{name} · {i}" width="48%">' for i, f in enumerate(r["photos"], 1))
    rows = []
    for text, url in {"Kjørelinje": r["course"], **meta["sources"]}.items():
        rows.append(f'| {text} | [{Path(url).name}]({base}{source(url)}) |')
    label = "Kun nettversjon" if r["platform"] == "web" else f'{r["country"]} · {r["region"]}'
    parts = [
        f"[Alle ruter](../../../)  /  {label}",
        "# " + name,
        desc,
        photos,
        f'![Trasé og høydeprofil for {name}](profil.svg)',
        note,
        "## Rediger ruten",
        "| Del | Kildefil eller mappe |\n| --- | --- |\n" + "\n".join(rows),
        "[Beskrivelse og kilder](rute.json) · [Forenklet spor](spor.json) · [Arbeidsflyt og kreditering](../../../BIDRA.md)",
    ]
    return "\n\n".join(filter(None, parts)) + "\n"


def overview(routes):
    windows = [r for r in routes if r["platform"] == "windows"]
    lines = [
        "# DRIV · Ruter", "",
        f"Velg en av de {len(windows)} rutene i Unreal for Windows for å se spillbilder, trasé, høydeprofil og redigerbare kilder. "
        "Fjellrutene fra nettversjonen står for seg nederst.", "",
        "[Endre eller bygge ruter](BIDRA.md) · [Katalog for apper](katalog.json) · [Fritt rutevalg i Oslo under utvikling](../DRIV-Beta/Route/FreeRide/)", "",
    ]
    last = None
    for r in routes:
        group = "Kun i nettversjonen" if r["platform"] == "web" else r["country"]
        if group != last:
            if last:
                lines.append("")
            lines.extend([f"## {group}", "", "| Område | Rute | Distanse | Stigning |",
                          "| --- | --- | ---: | ---: |"])
            last = group
        region = r["region"]
        lines.append(f'| {region} | [{r["title"]}]({r["folder"]}/) | {fmt(r["distance_m"])} | {r["ascent_m"]} m |')
    lines.extend(["", "Tallene gjelder én runde eller veien til mål. Ekstra drag og valgfri retur kommer i tillegg. "
                  "Traséene er tilpasset spillet og skal ikke brukes til navigasjon ute.", "",
                  "Kartdata © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright) (ODbL). "
                  "Se [kartkilder](../DRIV-Beta/Route/Atlas/Kartkilder.txt) og [øvrige kilder](BIDRA.md#kilder).", ""])
    return "\n".join(lines)


def collect():
    mountains = json.loads(subprocess.check_output(["node", str(BASE / "fjell.mjs")], cwd=ROOT))
    seen, routes, files = set(), [], {}
    for path in sorted(BASE.glob("*/*/*/rute.json")):
        folder = path.parent
        group, region, key = folder.relative_to(BASE).parts
        desc = json.loads(path.read_bytes())
        if key in seen or desc["id"] != key or not desc["description"].strip():
            raise ValueError(f"Ugyldig eller duplisert rute {path}")
        seen.add(key)
        if group == "Nett":
            geometry = mountains[key].copy()
            photo, country, platform = "Web/mountains", "Norge", "web"
        else:
            curve = PACK["geometry"](key, ROOT)
            geometry = dict(title=TITLES[key], distance_m=round(curve["km"] * 1000),
                            ascent_m=curve["ascent"], line=curve["line"])
            photo, country, platform = PHOTO, group, "windows"
        line = geometry.pop("line")
        if len(line) != 180:
            raise ValueError(f"Ugyldig spor {key}")
        route = dict(id=key, country=country, region=region, platform=platform,
                     **geometry, description=desc["description"], folder=folder.relative_to(BASE).as_posix(),
                     course=source(desc["course"]), photos=[source(f"{photo}/{key}-{i}.jpg") for i in (1, 2)])
        routes.append(route)
        files[folder / "README.md"] = route_page(route, desc)
        files[folder / "profil.svg"] = render(route["title"], line, route["distance_m"], route["ascent_m"])
        track = dict(id=key, distance_m=route["distance_m"], ascent_m=route["ascent_m"], line=line)
        files[folder / "spor.json"] = json.dumps(track, separators=(",", ":"), allow_nan=False) + "\n"
    if seen != set(TITLES) | set(mountains):
        raise ValueError(f"Rutene avviker fra spillet: {seen ^ (set(TITLES) | set(mountains))}")
    routes.sort(key=lambda r: (r["platform"] == "web", r["country"], r["region"] != "Oslo", r["region"], r["distance_m"]))
    files[BASE / "katalog.json"] = json.dumps(dict(schema=1, routes=routes), indent=2, ensure_ascii=False) + "\n"
    files[BASE / "README.md"] = overview(routes)
    return files, routes


def compare(routes, feed):
    catalog = json.loads((feed / "catalog.json").read_bytes())
    active = {r["id"]: r for r in routes if r["platform"] == "windows"}
    if set(active) != {r["id"] for r in catalog["routes"]} or len(active) != len(catalog["routes"]):
        raise ValueError("Ulike ruter i pakkene og oversikten")
    for game in catalog["routes"]:
        r = active[game["id"]]
        track = json.loads((BASE / r["folder"] / "spor.json").read_bytes())
        if (any(game[k] != r[k] for k in ("country", "region", "title"))
                or round(game["km"] * 1000) != r["distance_m"]
                or game["ascent"] != r["ascent_m"] or game["line"] != track["line"]):
            raise ValueError(f'Rutekatalogen avviker for {r["id"]}')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--check", action="store_true", help="Kontroller uten å skrive")
    cli.add_argument("--feed", type=Path, help="Sammenlign med en mappe med catalog.json")
    args = cli.parse_args()
    files, routes = collect()
    for path, content in files.items():
        if args.check:
            if not path.is_file() or path.read_text(encoding="utf-8") != content:
                raise SystemExit(f"Kjør bygg.py på nytt for å oppdatere {path}")
        else:
            path.write_bytes(content.encode("utf-8"))
    if args.feed:
        compare(routes, args.feed)
    print(f"OK: {len(TITLES)} Windows, {len(routes) - len(TITLES)} nett, {len(files)} filer")


if __name__ == "__main__":
    main()
