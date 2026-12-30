# Rundene fra Camping El Pino

Alle tre starter og slutter ved samme punkt i Torrox (36,739388° N, 3,949834° V). Gran Vuelta følger først Nerja-runden. Fra Cómpeta sykler du ned gjennom Sayalonga og Algarrobo, motsatt vei av den vestlige runden.

| Rute | Lengde i spillet | Stigning | Høyeste punkt | Avstand til toppen |
| --- | ---: | ---: | ---: | ---: |
| Nerja og Frigiliana | 30 706 m | 700 m | 478,1 moh. | 18 620 m |
| Algarrobo og Cómpeta | 45 952 m | 834 m | 639,4 moh. | 29 462 m |
| Gran Vuelta | 68 170 m | 1 332 m | 639,4 moh. | 39 230 m |

Kjør `python DRIV-Beta/Route/HamarSpania/check.py -v` fra prosjektroten. Testen trenger bare Python. Den leser `torrox-*.csv` fra `DRIV-Beta/Content/DrivData` og kontrollerer blant annet passeringer mot kartpunkter med fem meters toleranse, stigning og overgangen til neste runde. Hver rad angir nord, øst og høyde i meter. Spillet regner to meter mellom radene. Stigningen er summen av positive høydeforskjeller, avrundet til hele meter.

## Kartgrunnlag

Ved Torrox Park mangler det omriss for mange av boligene i kartuttrekket. `torrox_park.py` legger inn 73 anslåtte boligbygg innenfor boligfeltene, med avstand til eksisterende hus, parker og gater. Innkjørselen og utkjørselen ved El Pino følger to separate kartlagte veier. Resepsjonen, skiltet og porten er modellerte. Gatebildet er en tolkning av området.

Veinettet, kystlinjen og bygningsomrissene kommer fra [Geofabriks uttrekk for Andalucía](https://download.geofabrik.de/europe/spain/andalucia/index.html). Kartdata © [OpenStreetMap-bidragsyterne](https://www.openstreetmap.org/copyright), ODbL. Rutene følger sammenhengende veier mellom punktene i `courses.py`. Svingene er avrundet for sykling. Fasader og vegetasjon er modellert. Rutene er laget for simulatoren og tar blant annet ikke hensyn til alle svingforbud.

Høydene bygger på [Copernicus DEM GLO-30](https://copernicus-dem-30m.s3.amazonaws.com/readme.html), en overflatemodell med omtrent 30 meters oppløsning. Vi glatter profilen og interpolerer over bruer og tunneler. Toppen ved Portichuelo er justert til 639,4 moh. etter [rittboka for Ruta del Sol 2025](https://www.vueltaandaluciawomen.es/wp-content/uploads/2025/10/Ruta-del-Sol-ciclismo-2025_FEM_04_web.pdf#page=31). Enkelte bakker kan avvike fra målinger på veien.

Terrenget er produsert med Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved. Organisasjonene som har lovfestet eller delegert ansvar for Copernicus-programmet, påtar seg ikke ansvar for bruk av Copernicus WorldDEM-30. Se [lisensens artikkel 6](https://documentation.dataspace.copernicus.eu/APIs/SentinelHub/Data/DEM/resources/license/License-COPDEM-30.pdf#page=2).

## Bygg de spanske rutene på nytt

Vanlig bygging bruker de ferdige arkivene. Ved endringer i kartet trenger du Python med NumPy og Pillow. Legg de tre kildefilene i en separat arbeidsmappe. Geofabrik oppdaterer `latest` fortløpende. Andre versjoner kan endre veier og punktnumre. SHA-256 for filene som ble brukt her er oppgitt nedenfor.

| Fil | SHA-256 |
| --- | --- |
| `andalucia-latest.osm.pbf` | `A694B7F24343C5A595E841E8FADEC455F0A0D0BF205166CC5F0CF218D86774E6` |
| [Copernicus_DSM_COG_10_N36_00_W004_00_DEM.tif](https://copernicus-dem-30m.s3.amazonaws.com/Copernicus_DSM_COG_10_N36_00_W004_00_DEM/Copernicus_DSM_COG_10_N36_00_W004_00_DEM.tif) | `103250E83CBB1B26EFA7D37BCA07BB41509AEEFF159FECF53238BFAAB570ECC6` |
| [Copernicus_DSM_COG_10_N36_00_W005_00_DEM.tif](https://copernicus-dem-30m.s3.amazonaws.com/Copernicus_DSM_COG_10_N36_00_W005_00_DEM/Copernicus_DSM_COG_10_N36_00_W005_00_DEM.tif) | `D00950D98F4E27F592EAEFF20DC6C311426E78CF985E79F4200B0E4DDA57C693` |

Kjør fra prosjektroten i PowerShell. Tilpass `$src`. Kommandoene skriver over de tre rutefilene og `DRIV-Beta/Source/DrivOslo/SpainSigns.inl`. Stopp ved feil og undersøk eventuelle avvik i kartet før du oppdaterer testverdiene.

~~~powershell
$src = (Resolve-Path 'C:\Kart\Torrox').Path
$env:DRIV_MAP_DATA = $src
$r = 'DRIV-Beta/Route/HamarSpania'
$d = 'DRIV-Beta/Content/DrivData'
python "$r/osm_extract.py" "$src/andalucia-latest.osm.pbf" --jobs 4 -o "$src/osm.jsonl"
python "$r/courses.py" $d
python "$r/check.py" -v
python "$r/terrain.py" $src --output "$src/torrox-relief.bin"
python "$r/validate_terrain.py" $src $d
python "$r/places.py" $src
python "$r/vegetation.py" $src
python "$r/carriageway.py"
python "$r/signs.py"
~~~

Sjekk at terrengtesten viser null skjæringer med veibanen for hver rute. Pakk de ti `torrox-*.bin` fra `$src` og oppdater kontrollsummene som beskrevet i [Windows-veiledningen](../../../docs/Windows.md#hamar-og-spania). Hold rådata og mellomfiler utenfor prosjektet.
