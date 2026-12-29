# Utsikt over Oslo

Byen har ett felles koordinatsystem med Gressbanen som utgangspunkt. X peker nordover og Y østover. Filen bruker høyder i meter over havet. På den korte Tryvann-ruten flyttes landskapet 139,5 m ned i spillets lokale høydesystem. Utsiktskameraet er hevet over skogen og bruker smalere synsfelt for Bjørvika og nabotoppen.

Kartet viser fjord, øyer og åser i et rutenett med 60 m mellom punktene. Bygningene er forenklet til én representativ bygning per rute på 48 m i sentrum og 92 m ellers. Der byggehøyde mangler, bruker vi antall etasjer eller et anslag etter bygningstype. Operaen og kaiene hentes fra Kongsveien. Dette gir omtrentlige siktlinjer.

## Kilder og bygging

Last ned begge filene til samme arbeidsmappe utenfor prosjektet.

- [oslo.tiff](https://wcs.geonorge.no/skwms1/wcs.hoyde-dtm-nhm-25833?service=WCS&version=1.0.0&request=GetCoverage&coverage=nhm_dtm_topo_25833&crs=EPSG:25833&bbox=240000,6620000,280000,6670000&width=1600&height=2000&format=GeoTIFF) fra © Kartverket, nasjonal terrengmodell i 25 m oppløsning. Høydene er tilpasset scene og veier. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- [Oslo.osm.gz](https://download.bbbike.org/osm/bbbike/Oslo/Oslo.osm.gz) via BBBike, © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright). Avledede kartdata er tilgjengelige under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).

Kjør `python panorama.py MAPPE` med NumPy, Pillow og OpenCV. Bytt MAPPE med stien til arbeidsmappen. Ved endring av kartuttrekket må mellomfilen urban.json bygges på nytt. Kjør deretter `python check.py`. Spillet leser den ferdige binærfilen uten nett.

## Filformat

oslo-horizon.bin starter med ASCII-merket OSL1 etterfulgt av tre 32-bits heltall i little-endian for antall punkter mot nord og øst og antall bygninger. Første punkt ligger ved (−29 400, −14 400) m. X varierer raskest. Hvert terrengpunkt har 13 biter høyde i desimeter og 3 biter arealtype. Hver bygning har tre signerte 16-bits verdier for X og Y i meter og bakkehøyde i desimeter fulgt av fire byte for vinkel (0–180 grader skalert til 0–255), lengde, bredde og høyde i meter.
