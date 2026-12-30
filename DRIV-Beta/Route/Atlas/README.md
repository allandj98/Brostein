# Minikart i DRIV for Windows

Minikartet følger sykkelen. Blått viser veien videre, gråblått viser strekningen bak deg. Tab veksler mellom 600 m, 5 km og skjult kart. Inne på velodromen er breddene 150 og 600 m. Den røde streken i kompasset peker nordover på geografiske kart. Kartet skal brukes i spillet.

## Kartgrunnlag

- Oslo, Kongsveien, Enebakk og de geografiske rutene i Axarquía og på Hamar bruker [© OpenStreetMap-bidragsytere, ODbL](https://www.openstreetmap.org/copyright). Utsnittene kommer fra BBBike Oslo, OpenStreetMap France og Geofabrik. `osm.py` konverterer OSM-data til hver rutes egne koordinater. Oslo bruker også egne opp- og nedkjøringer ved Tryvannstårnet.
- Kopparen bruker [Kartverkets DTM1 og DOM1 samt Statens vegvesen NVDB](../Kopparen/README.md). Tak, vegetasjon og høydekurver er avledet fra modellen.
- Lysebotn, velodromen, Tangenrunden og eldre Hamar- og Spania-utgaver følger den modellerte spillverdenen. De separate kartene for gamle Spania-ruter trengs fordi de har hvert sitt koordinatsystem. Kart for ny Gåsbu og nye Spania-ruter velges når løypa bruker den geografiske starten.
- Bygninger, småveier, vegetasjon, navn og kystlinjer er generalisert. Utsnitt utenfor løypene kan mangle detaljer. Spillveien kan avvike fra kartet, særlig ved tunneler, forbikjøringsfelt, rundkjøringer og adkomst gjennom en bygning.

## Bruk i Unreal

`DRIV-UE-Kilde/Package.ps1` kopierer de ferdige kartene fra `Maps` til `Content/Rides/Maps`. I frittstående utviklerprosjekter kan de også legges i `Content/DrivData/Maps`. Spillet foretar ingen kartforespørsler på nett.

En DMA1-fil starter med signatur, antall kartfliser og flisbredde for hvert nivå i meter. Neste blokk inneholder nivå, x, y, antall bildebyte og antall tekstbyte. Alle heltall er 32-bits little endian. Bildet er zlib-komprimert BGRA, 512 × 512. Stedsnavnene følger som UTF-8 med type, x, y og navn skilt med tabulator. Kartets vannrette akse følger spillets +Y, loddrett opp følger +X. HUD-en har ett aktivt 1024 × 1024-kart per ryttervisning og bytter utsnitt når sykkelen nærmer seg kanten. En manglende kartfil skal ikke stoppe turen.

## Kontroll og regenerering

Fra prosjektroten med Python 3.12, NumPy og Pillow kan alle lagrede kart kontrolleres uten å hente data.

~~~powershell
python DRIV-Beta/Route/Atlas/audit.py
~~~

For å lage nye kart velges én eller flere regioner med `atlas.py`. Bruk originale rutedata fra den aktuelle utgaven for modellerte kart. Legg lokale OSM-uttrekk i mappen som miljøvariabelen `DRIV_ATLAS_INPUT` peker til. Eksempel for Oslo med nedlastede kildedata i arbeidsmappen følger under.

~~~powershell
$env:DRIV_ATLAS_INPUT = (Get-Location).Path
$extract = "DRIV-Beta/Route/HamarSpania/osm_extract.py"
python $extract Oslo.osm.gz --bounds 10.49 59.71 10.94 60.065 --padding 3 -o oslo.jsonl
python $extract akershus-latest.osm.pbf --bounds 10.68 59.67 11.23 60.0 --padding 4 -o akershus.jsonl
python DRIV-Beta/Route/Atlas/osm_lakes.py ostlandet-261228.osm.pbf
python DRIV-Beta/Route/Atlas/atlas.py oslo kong
~~~

`gasbu` krever den geografiske Gåsbu-løypa, `gasbu.jsonl` og `osm_lakes.jsonl`. Den nye `torrox` bruker `torrox.jsonl`. De tre opprinnelige Spania-kartene genereres fra DAX2-arkivene når `torrox` kjøres i den eldre utgaven. `hamar` bruker de to opprinnelige HAM2-arkivene. `track`, `lyse` og `kopparen` bruker kun lokale spilldata.

Kjør `DRIV-UE-Kilde/Test-Atlas.ps1` mot en isolert spillpakke med `-Output`, `-Work`, `-VersionFolder` og `-Region Oslo`, `Hamar`, `South` eller `Scenery`. Testen tar bilder ved manuelle 251 W i et eget gjestemiljø på 1440 × 810. Kontroller plassering, lesbarhet og de tre Tab-valgene på bildene.
