# Sørkedalen – Tryvann

Velg **Ruter → Norge → Sørkedalen – Tryvann**. Start ved Bogstad camping. Følgekameraet vender seg litt mot golfbanen og Bogstadvannet. Ved vannet svømmer fire langhalser. De finnes bare i DRIV.

## Løype

| Kilometer langs senterlinjen | Sted |
| ---: | --- |
| 0,000 | Bogstad camping |
| 8,848 | Vending ved Skansebakken |
| 17,694 | Tilbake ved campingplassen |
| 17,898 | Inn i Olaf Bulls vei |
| 19,202 | Vending ved Arnulf Øverlands vei |
| 20,506 | Tilbake på Ankerveien |
| 22,836 | Gressbanen, start på den opprinnelige Tryvann-løypa |
| 28,426 | Inn på adkomstveien til tårnet |
| 28,848 | Mål ved Tryvannstårnet, 721 høydemeter |

Ved tårnet fortsetter turen i en sammenhengende bue til vestsiden. Pilene følger en egen trasé via parkeringsplassen tilbake til Tryvannsveien. Langturen stopper ved foten av Olaf Bulls vei etter omtrent 37,4 km inkludert returen. Den korte Tryvann-løypa er 6,012 km til tårnet og fortsetter ned til Gressbanen. Begge bruker samme mål og retur.

Tidtakingsportene for [segment 2264963](https://veloviewer.com/segments/2264963) står 18 og 5 558 m inne på den opprinnelige Tryvann-løypa. Total rutetid måles fra Bogstad. Hele aktiviteten kan inkludere returen. Avstanden i dagboka følger rytterens linje gjennom svingene og kan avvike noe fra senterlinjen.

## Data og avgrensning

- Veigeometri, høyder i veien, utvalgte skilt og oppmerking er bearbeidet fra Statens vegvesen, NVDB, [NLOD 2.0](https://data.norge.no/nlod/no/2.0). Veiforløpet er glattet og samplet hver andre meter. Vendebuer er tilpasset syklisten. Ved Gressbanen kobles dataene til DRIVs eksisterende Tryvann-geometri.
- Terreng og vegetasjon er basert på © Kartverket, DTM og DOM, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Terrenget er interpolert, tilpasset veien og forenklet med større ruter langt fra kameraet. Høydeforskjellen mellom overflate og terreng bidrar til treplassering rundt Bogstad.
- Bygningsomriss, skog, vann, gårdstun, jorder og golfarealer bygger på © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright), via BBBike. Den avledede kartdatabasen i `sorkedalen-scene.csv` er tilgjengelig under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
- Bygninger er modellert over orienterte rektangler. Fasader, gjerder, grøfter, lysmaster, vegetasjon, enkelte veivisere, dyr og publikum er kunstneriske tolkninger. Skiltingen er ufullstendig. Dette er spilldata.

## Regenerering

Filene som følger med, fungerer uten nett. Underlaget ble hentet 28. desember 2026. Lagre følgende filer i en egen katalog utenfor Git for å regenerere. Navnene følger skjemaversjonen som ble brukt ved eksport. Nyere eksport kan kreve oppdatering av kolonner og kontroll av stasjoner.

- [Oslo.osm.gz](https://download.bbbike.org/osm/bbbike/Oslo/Oslo.osm.gz) fra BBBike.
- [veglenkesekvenser-eksport.csv](https://nvdb-eksport.atlas.vegvesen.no/vegnett/veglenkesekvenser/segmentert.csv?kartutsnitt=252000,6653600,258800,6663000).
- [Skiltplate_96-eksport.csv](https://nvdb-eksport.atlas.vegvesen.no/vegobjekter/96.csv?kartutsnitt=252000,6653600,258800,6663000&inkluder=alle) og [Vegoppmerking, langsgående_99-eksport.csv](https://nvdb-eksport.atlas.vegvesen.no/vegobjekter/99.csv?kartutsnitt=252000,6653600,258800,6663000&inkluder=alle). [Fartsgrense 105](https://nvdb-eksport.atlas.vegvesen.no/vegobjekter/105.csv?kartutsnitt=252000,6653600,258800,6663000&inkluder=alle) ble brukt som referanse.
- [dtm.tiff](https://wcs.geonorge.no/skwms1/wcs.hoyde-dtm-nhm-25833?service=WCS&version=1.0.0&request=GetCoverage&coverage=nhm_dtm_topo_25833&crs=EPSG:25833&bbox=244000,6650000,260000,6668000&width=1600&height=1800&format=GeoTIFF) og [dom.tiff](https://wcs.geonorge.no/skwms1/wcs.hoyde-dom-nhm-25833?service=WCS&version=1.0.0&request=GetCoverage&coverage=nhm_dom_topo_25833&crs=EPSG:25833&bbox=254900,6654600,257400,6657100&width=1250&height=1250&format=GeoTIFF) fra Kartverket.

Bruk Python 3 med NumPy og OpenCV. Fra denne katalogen kan du kjøre `python osm.py MAPPE`, så `python generate.py MAPPE` og `python check.py`. Kjør også `python tower.py` når tårnsløyfa skal bygges på nytt. Koordinatene ved parkeringsplassen er tilpasset kartet og bredden på sykkelfeltet. De første 212 punktene i `tryvann-tarn.csv` beskriver veien opp, de neste 212 veien ned i motsatt rekkefølge. Begge følger samme stasjonstall, med lengdeskala for returen. Siste kontroll virker også på de ferdig genererte filene uten eksterne pakker. Windows-testen `DRIV-UE-Kilde/Test-Sorkedalen.ps1` kjører hele turen ved 251 W i en isolert gjesteøkt og verifiserer målgang og stopp.
