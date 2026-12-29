# Oslo Dawn Patrol

DRIV-runden går fra Dildonissen ved foten av Kongsveien til Svartskog og tilbake. Den er 35,558 km lang og har 561 høydemeter. Etter 35,468 km er du tilbake ved start. De siste 90 meterne fører deg rundt statuen og inn på neste runde.

| Km | Sted |
| ---: | --- |
| 0,00 | Dildonissen, opp Kongsveien |
| 1,94 | Sportsplassen |
| 3,30 | Holtet |
| 5,65 | Sæter |
| 7,51 | Hauketo og Nedre Prinsdals vei |
| 12,26 | Kolbotn stasjon |
| 14,40 | Gjersjøen og Gamle Mossevei |
| 15,76 | Roald Amundsens vei og Sandvadsvingene |
| 18,21 | Svartskog, inn på Bekkenstenveien |
| 20,00 | Bekkensten og Ingierstrandveien |
| 23,11 | Ingierstrand bad |
| 24,30 | Bestemorstranda |
| 26,39 | Hvervenbukta |
| 27,00 | Herregårdsveien |
| 28,88 | Solveien |
| 32,80 | Ned Kongsveien |
| 35,47 | Dildonissen |
| 35,56 | Ny runde |

## Trasé og datagrunnlag

[Oslo Dawn Patrol](https://www.oslodawnpatrol.cc/) viser til [landeveisruta på Strava](https://www.strava.com/routes/2822757832501313982). Vi har brukt delstrekningene og [runden mellom de to passeringene av Dildonissen](https://www.strava.com/segments/20212303) som referanse. [Klubbens Komoot-samling](https://www.komoot.com/collection/1108949/-oslo-dawn-patrol) beskriver kafébesøket etter runden. DRIV slutter ved startstedet.

Spillets senterlinje er rekonstruert fra kartlagte veier. Kurver, kryss, bruer og en myk vending ved Dildonissen er tilpasset virtuell sykling. Dette er en spillrute og kan avvike fra klubbens GPS-spor. Bruk klubbens gjeldende veibeskrivelse på uteturer.

- Veier, hus, vann og arealbruk bygger på © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright) via [BBBike Oslo](https://download.bbbike.org/osm/bbbike/Oslo/Oslo.osm.gz). Avledede kartdata er tilgjengelige under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
- Terrenget bygger på © Kartverket, [nasjonal terrengmodell i 10 meters oppløsning](https://wcs.geonorge.no/skwms1/wcs.hoyde-dtm-nhm-25833?service=WCS&version=1.0.0&request=GetCoverage&coverage=nhm_dtm_topo_25833&crs=EPSG:25833&bbox=259000,6630000,269000,6652000&width=1000&height=2200&format=GeoTIFF), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Høydene er interpolert og glattet langs veien. Lokale veivisere er modellert for spillet.
- De første 1 936 meterne bruker nøyaktig samme trasé som Oslo spesial mellom meter 1 540 og 3 476. Opp- og nedturen på Kongsveien bruker én felles veibane over 2 670 m.
- Skiltet ved Sandvad er en referanse til [«Bevar Svartskog» på betongrekkverket](https://www.oavis.no/akershus-fylkeskommune-svartskog-tagging/fjernet-for-paske-na-er-den-tilbake/1063529).

## Kontroll og regenerering

Kjør `python check.py` i denne mappen med standard Python 3 for å kontrollere rutelengde, stigning, skjøter, veibaner, skilt og terreng i spillfilene.

Generatoren trenger Python 3, NumPy, Pillow og OpenCV. Last ned `Oslo.osm.gz` og `dtm.tiff` fra lenkene over i en tom arbeidsmappe utenfor prosjektet. Bruk stien til mappen i stedet for `MAPPE`. Bygg Ekeberg først dersom `../../Content/DrivData/ekeberg.csv` mangler. Kjør kommandoene i denne rekkefølgen.

```sh
python landscape.py MAPPE --osm-only
python course.py MAPPE
python landscape.py MAPPE
python check.py MAPPE
```

Kopier `dawn-patrol.csv` og `dawn-patrol-scene.csv` til `../../Content/DrivData/` og `dawn-patrol.json` hit. Kjør `python check.py` på nytt. Endringer i kartgrunnlaget kan flytte veipunkter. Kontroller veikryss, skilt og rundeskjøt før en ny versjon tas i bruk.

SHA-256 for kartuttrekkene som ble brukt i denne versjonen

- `Oslo.osm.gz` — `5c7192a15cab854108fe150e7e9f34047403b31421b37ff2f62d45b22d60ba9a`
- `dtm.tiff` — `b03e3c637e5280c47bb8c4276b370128e4dbf7dcd2bb681a7a6c8a7c34bd79cb`
