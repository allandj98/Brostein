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


NETWORK = "DRIV-Beta/Route/Network49"
AREAS = {"oslo": "Oslo", "geir": "Geiranger", "troll": "Trollstigen", "paris": "Paris",
         "roubaix": "Roubaix", "azur": "Riviera", "ventoux": "Ventoux",
         "oisans": "Oisans", "galibier": "Galibier"}


def network_cards():
    """The desktop pack and these cards share the same route IDs and previews."""
    catalog = json.loads((ROOT / NETWORK / "catalog49.json").read_bytes())
    rides = json.loads((ROOT / NETWORK / "network47.json").read_bytes())
    details = {r["id"]: r for r in rides}
    packages = {p["id"]: p for p in catalog["packages"]}
    ids = [k for r in catalog["routes"] for k in [r["id"], *r["variants"]]]
    if (len(set(ids)) != len(ids) or set(ids) != details.keys() or len(ids) != len(rides)
            or len(packages) != len(catalog["packages"])):
        raise ValueError("Ulike eller dupliserte ruter i Network49")

    def course(key, parent):
        if not re.fullmatch(r"[a-z0-9-]+", key) or details[key]["parent"] != parent:
            raise ValueError(f"Ugyldig rute eller variant {key}")
        for ext in ("csv", "bin"):
            dep = f"norge.drivdata.{key}.{ext}"
            if dep not in card["depends"] or dep not in packages:
                raise ValueError(f"Mangler avhengighet {dep}")
            for part in packages[dep]["files"]:
                source(f"{NETWORK}/data/{part}")
        if packages[f"norge.drivdata.{key}.csv"]["files"] != [key + ".csv.gz"]:
            raise ValueError(f"Uventet kjørelinje {key}")
        return source(f"{NETWORK}/data/{key}.csv.gz")

    result = {}
    for card in catalog["routes"]:
        key, country = card["id"], card["country"]
        if country not in ("Norge", "Frankrike") or key in TITLES or len(card["line"]) != 200:
            raise ValueError(f"Ugyldig rutekort {key}")
        desc = dict(id=key, description=details[key]["description"], course=course(key, ""),
                    sources={"Rutekatalog": f"{NETWORK}/catalog49.json",
                             "Turvalg": f"{NETWORK}/network47.json",
                             "Kartgrunnlag": f"{NETWORK}/{country}-kartdata.md"})
        desc["variants"] = [dict(id=v, title=details[v]["name"], description=details[v]["description"],
                                 distance_m=2 * (details[v]["rows"] - 1), course=course(v, key))
                            for v in card["variants"]]
        folder = BASE / country / AREAS[card["area"]] / key
        result[folder / "rute.json"] = (card, desc)
    return result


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
    variants = meta.get("variants", [])
    options = [f'| [{v["title"]}]({base}{source(v["course"])}) | {v["description"]} | {fmt(v["distance_m"])} |'
               for v in variants]
    parts = [
        f"[Alle ruter](../../../)  /  {label}",
        "# " + name,
        desc,
        photos,
        f'![Trasé og høydeprofil for {name}](profil.svg)',
        note,
        "## Varianter" if variants else "",
        "| Kjørelinje | Trasé | Distanse |\n| --- | --- | ---: |\n" + "\n".join(options) if variants else "",
        "## Rediger ruten",
        "| Del | Kildefil eller mappe |\n| --- | --- |\n" + "\n".join(rows),
        "[Beskrivelse og kilder](rute.json) · [Forenklet spor](spor.json) · [Arbeidsflyt og kreditering](../../../BIDRA.md)",
    ]
    return "\n\n".join(filter(None, parts)) + "\n"


def overview(routes):
    windows = [r for r in routes if r["platform"] == "windows"]
    variants = sum(len(r.get("variants", [])) for r in windows)
    lines = [
        "# Brostein · Ruter", "",
        f"Velg en av de {len(windows)} rutene i Unreal for Windows for å se spillbilder, trasé, høydeprofil og redigerbare kilder. "
        f"Rutekortene viser også {variants} varianter med egne kjørelinjer. "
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
        count = len(r.get("variants", []))
        extra = f' · [{count} {"variant" if count == 1 else "varianter"}]({r["folder"]}/#varianter)' if count else ""
        lines.append(f'| {region} | [{r["title"]}]({r["folder"]}/){extra} | {fmt(r["distance_m"])} | {r["ascent_m"]} m |')
    lines.extend(["", "Tallene gjelder én runde eller veien til mål. Ekstra drag og valgfri retur kommer i tillegg. "
                  "Traséene er tilpasset spillet og skal ikke brukes til navigasjon ute.", "",
                  "Kartdata © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright) (ODbL). "
                  "Se [kartkilder](../DRIV-Beta/Route/Atlas/Kartkilder.txt) og [øvrige kilder](BIDRA.md#kilder).", ""])
    return "\n".join(lines)


def collect():
    mountains = json.loads(subprocess.check_output(["node", str(BASE / "fjell.mjs")], cwd=ROOT))
    seen, routes, files = set(), [], {}
    network = network_cards()
    for path in sorted(set(BASE.glob("*/*/*/rute.json")) | network.keys()):
        folder = path.parent
        group, region, key = folder.relative_to(BASE).parts
        if path in network:
            card, desc = network[path]
            files[path] = json.dumps(desc, indent=2, ensure_ascii=False) + "\n"
        else:
            desc = json.loads(path.read_bytes())
        if key in seen or desc["id"] != key or not desc["description"].strip():
            raise ValueError(f"Ugyldig eller duplisert rute {path}")
        seen.add(key)
        if path in network:
            region = card["region"]
            geometry = dict(title=card["title"], distance_m=round(card["km"] * 1000),
                            ascent_m=card["ascent"], line=card["line"], variants=desc["variants"])
            photo, country, platform = PHOTO, group, "windows"
        elif group == "Nett":
            geometry = mountains[key].copy()
            photo, country, platform = "Web/mountains", "Norge", "web"
        else:
            curve = PACK["geometry"](key, ROOT)
            geometry = dict(title=TITLES[key], distance_m=round(curve["km"] * 1000),
                            ascent_m=curve["ascent"], line=curve["line"])
            photo, country, platform = PHOTO, group, "windows"
        line = geometry.pop("line")
        if path not in network and len(line) != 180:
            raise ValueError(f"Ugyldig spor {key}")
        route = dict(id=key, country=country, region=region, platform=platform,
                     **geometry, description=desc["description"], folder=folder.relative_to(BASE).as_posix(),
                     course=source(desc["course"]), photos=[source(f"{photo}/{key}-{i}.jpg") for i in (1, 2)])
        routes.append(route)
        files[folder / "README.md"] = route_page(route, desc)
        files[folder / "profil.svg"] = render(route["title"], line, route["distance_m"], route["ascent_m"])
        track = dict(id=key, distance_m=route["distance_m"], ascent_m=route["ascent_m"], line=line)
        files[folder / "spor.json"] = json.dumps(track, separators=(",", ":"), allow_nan=False) + "\n"
    expected = set(TITLES) | set(mountains) | {card["id"] for card, _ in network.values()}
    if seen != expected:
        raise ValueError(f"Rutene avviker fra spillet: {seen ^ expected}")
    routes.sort(key=lambda r: (r["platform"] == "web", r["country"], not r["region"].startswith("Oslo"),
                               r["region"], r["distance_m"]))
    files[BASE / "katalog.json"] = json.dumps(dict(schema=1, routes=routes), indent=2, ensure_ascii=False) + "\n"
    files[BASE / "README.md"] = overview(routes)
    return files, routes


def compare(routes, feed):
    catalog = json.loads((feed / "catalog.json").read_bytes())
    active = {r["id"]: r for r in routes if r["platform"] == "windows"}
    # The original channel has exactly TITLES. Reject arbitrary partial catalogs.
    ids = {r["id"] for r in catalog["routes"]}
    if ids not in (set(TITLES), set(active)) or len(ids) != len(catalog["routes"]):
        raise ValueError("Ulike ruter i pakkene og oversikten")
    for game in catalog["routes"]:
        r = active[game["id"]]
        track = json.loads((BASE / r["folder"] / "spor.json").read_bytes())
        if (any(game[k] != r[k] for k in ("country", "region", "title"))
                or round(game["km"] * 1000) != r["distance_m"]
                or game["ascent"] != r["ascent_m"] or game["line"] != track["line"]
                or game.get("variants", []) != [v["id"] for v in r.get("variants", [])]):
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
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(content.encode("utf-8"))
    if args.feed:
        compare(routes, args.feed)
    count = sum(r["platform"] == "windows" for r in routes)
    variants = sum(len(r.get("variants", [])) for r in routes)
    print(f"OK: {count} Windows, {variants} varianter, {len(routes) - count} nett, {len(files)} filer")


if __name__ == "__main__":
    main()
