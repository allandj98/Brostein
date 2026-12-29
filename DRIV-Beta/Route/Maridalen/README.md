# Maridalen og Ring 3

Begge rutene ligger under **Ruter → Norge**, rett under Sørkedalen – Tryvann. I den portable utgaven kan du åpne `Start-Maridalen.cmd` eller `Start-Ring3.cmd` for å forhåndsvelge rute.

| Rute | Lengde | Stigning | Forløp |
| --- | ---: | ---: | --- |
| Maridalen – lang runde | 17,702 km | 261 m | Fra Teknisk museum via Hammeren, Gamle Maridalsvei og Maridalen skole til Skar. Tilbake via Kirkeby og Hammeren. Ny runde starter ved museet. |
| Gressbanen – Maridalen | 14,218 km | 213 m | Fra foten av Tryvann via Smestad, Ullevaal og Nydalen. Turen stopper ved Teknisk museum. |

Ring 3 er en virtuell sykkeltrasé laget for DRIV. I spillet følger syklisten høyre felt gjennom Smestadtunnelen og Tåsentunnelen. Biler og trailere passerer i venstre felt. Motgående trafikk har egen kjørebane og eget tunnelløp. På de to lange [Oslo-rutene](../Oslo/) fungerer det på samme måte vestover. Enkelte sportsbilførere gestikulerer, og en sjelden gang treffer spylervæske kameraet når en bil kjører forbi. Bruk ikke løypa til ruteplanlegging ute.

## Kartgrunnlag

- Veier, bygninger, vann og arealbruk bygger på © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright) via [BBBike Oslo](https://download.bbbike.org/osm/bbbike/Oslo/Oslo.osm.gz). De avledede kartdataene distribueres under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
- Høydene bygger på © Kartverket, [WCS-uttrekk av terrengmodellen](https://wcs.geonorge.no/skwms1/wcs.hoyde-dtm-nhm-25833?service=WCS&version=1.0.0&request=GetCoverage&coverage=nhm_dtm_topo_25833&crs=EPSG:25833&bbox=257000,6650000,270000,6671000&width=1300&height=2100&format=GeoTIFF), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). DTM med 10 m rutenett i EPSG:25833, utsnitt `257000,6650000,270000,6671000`, 1 300 × 2 100 piksler.
- Senterlinjene er glattet og fordelt på stasjoner med to meters mellomrom. Bru- og tunnelhøyder er interpolert og tilpasset kryssende veier. Tunnelprofiler, trafikk, feltbredder, veioppmerking og skiltplassering er modellert for spillet. Fartsgrensene er hentet fra kartdata der de finnes.

## Kontroll og regenerering

Kjør `python check.py` fra denne katalogen for å kontrollere spillfilene uten nett eller eksterne Python-pakker. Kontrollen dekker blant annet tilkoblingen ved Gressbanen, felles innkjøring ved museet, rundeskjøten, høydemeter og tunnelmarkeringer.

For å lage filene på nytt trenger du Python 3 med NumPy, Pillow og OpenCV. Lagre kartuttrekkene fra lenkene over som `Oslo.osm.gz` og `dtm.tiff` i en tom arbeidsmappe utenfor prosjektet. Erstatt `MAPPE` med stien til denne mappen.

```sh
python scene.py MAPPE --osm-only
python roads.py MAPPE MAPPE
python scene.py MAPPE MAPPE
python check.py MAPPE
```

Ved endret kartgrunnlag må du kontrollere veipunkter og avstander før du oppdaterer spillfilene. `scene.py` gjenbruker `osm.json` når filen finnes. Bruk en ny arbeidsmappe for hvert kartuttrekk. Kopier de to ruteprofilene og de to `-scene.csv`-filene til `../../Content/DrivData/` og `maridalen.json` og `ring3.json` hit. Kjør deretter `python check.py` igjen.
