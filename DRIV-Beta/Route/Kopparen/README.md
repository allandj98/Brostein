# Fosenhallen – Botngård – Kopparen

Velg **Manuell watt → Norge → Kopparen → Start tur** i DRIV. Turen starter ved siden av et skøyteløp inne i Fosenhallen. Etter svingen ved enden av langsiden krysser du ei gangbru på vei ut til Langliveien og passerer Simons pølsebod ved ca. 214 m. Prologen på 200 m, løpet, brua og boden er laget for spillet. Utendørs følger veien kartdata fram til veienden under toppen.

## Slik prøver du veien

- **J** flytter deg 20 meter før grusen. **T** flytter deg til de siste 300 meterne.
- Ved manuell watt kan du klikke på 1×, 2×, 4×, 8×, 16×, 32× eller 64× under Pause. **X** dobler hastigheten og **Z** går til 1×. Bekreft første spoling med **X** eller musa. Hele turen blir en testtur uten lagring, XP eller rekorder. Pause og hopp nullstiller hastigheten. Start en ny tur for å få vanlig lagring.
- **1–6** går til henholdsvis 98, 193, 4 652, 6 650, 8 300 og 9 520 meter. Hopp er tilgjengelige med manuell watt. Trykk mellomrom etter et hopp.
- Start ved 0 m og sykle sammenhengende for å registrere en fullført rute. Du snur automatisk ved veienden. Hopp teller ikke som fullføring. Gjesteturer er midlertidige.

## Geodata

| Passering | Meter i DRIV | Breddegrad | Lengdegrad | Høyde |
| --- | ---: | ---: | ---: | ---: |
| Langliveien ved Fosenhallen | 200 | 63,762838 | 9,813528 | 7,9 m |
| Rundkjøringen i Botngård | 494 | 63,763250 | 9,807877 | 4,4 m |
| Fv. 721 til Kottengsveien | 4 408 | 63,774731 | 9,742545 | 15,5 m |
| Inn på Kopparveien | 4 672 | 63,776901 | 9,744664 | 21,0 m |
| Ved parkeringen | 4 888 | 63,778808 | 9,745168 | 28,8 m |
| Bratteste målevindu | 9 548 | 63,805689 | 9,736190 | 463,7 m |
| Enden av PV97456 | 9 728 | 63,806888 | 9,737493 | 480,7 m |

Mål følger veiens ende på toppområdet. Ørland oppgir 483 moh. for fjellet. Sporet er beregnet fra kartdata. Det er ingen GPS-logg fra en syklist eller oppmåling av hver kneik. De mange desimalene gjør det mulig å bygge samme modell på nytt.

- Statens vegvesen, [NVDB Eksport](https://www.nvdb.no/en/hente-ut-og-se-pa-data/last-ned-data/export-data/nvdb-eksport/user-guide/), [NLOD 2.0](https://data.norge.no/nlod/no/2.0). [Veinett](https://nvdb-eksport.atlas.vegvesen.no/vegnett/veglenkesekvenser/segmentert.csv?kommune=5057&kartutsnitt=240000,7080300,245000,7086500) og [vegdekke](https://nvdb-eksport.atlas.vegvesen.no/vegobjekter/241.csv?kommune=5057&kartutsnitt=240000,7080300,245000,7086500&inkluder=alle). I nvdb.csv ligger 1 343 punkter i kjørerekkefølge med lenke-ID, veireferanse og dato for datainnsamling. Fv. 710 går vestover til første avkjøring i rundkjøringen, så fv. 721 via Strandveien og Ryskogveien til KV1204, PV1203 og PV97456. Felles endepunkt står én gang.
- © Kartverket, [DTM1](https://hoydedata.no/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). [Utsnitt for stigningen](https://wcs.geonorge.no/skwms1/wcs.hoyde-dtm-nhm-25833?service=WCS&version=1.0.0&request=GetCoverage&coverage=nhm_dtm_topo_25833&crs=EPSG:25833&bbox=240700,7082400,241600,7086250&width=900&height=3850&format=GeoTIFF). Filen dtm1.csv inneholder kun høyder interpolert langs veien, bilineært fra pikselmidtpunktene i énmetersrutenettet. Bruk av høyder fra NVDB nede på fylkesveien beholder veibanehøyden også der terrengmodellen ligger flere meter lavere. Øverst har lenke 1744031 praktisk talt konstant 13,495 % stigning over 2,9 km. Fra 6 400 til 6 440 m blandes profilen over i Kartverkets høyder for å gjengi variasjonen i bakken.
- [Ørlands turbeskrivelse](https://www.orland.no/turtips/kopparen) og [UT](https://ut.no/turforslag/1112165/til-topps-pa-kopparen-i-bjugn) beskriver grus fra bommen på sørsiden. NVDB bekrefter asfalt på fv. 721. Skiftet ved avkjøringen fra Kottengsveien til Kopparveien er et anslag. Underlaget på de 264 meterne fra fylkesveien og de neste 216 meterne frem til parkeringen må bekreftes lokalt.

## Landskap og start

Kartverkets DTM1 og DOM1 er bearbeidet til et terreng med 340 555 punkter. Fra høydeforskjellene mellom modellene anslår vi trekroner og tak, filtrerer bort uregelmessige flater og plasserer hus og trær på den triangulerte bakken. Materialer, husdetaljer, småvegetasjon og plasseringen av dyr og folk er kunstneriske valg. Sideveiene er fra NVDB. Utforming av hallen bygger på [Byggenytt 6/2007](https://byggenytt.s3.eu-north-1.amazonaws.com/pdf/2007_6.pdf#page=26). Modellen har forenklede tribuner, svingradier og innredning.

Terrenget følger med som `kopparen-land.bin.gz`. Pakkeskriptet pakker det automatisk ut til `kopparen-land.bin`. Før du åpner en ny arbeidskopi i Unreal Editor, kjør `.\DRIV-UE-Kilde\Expand-Kopparen.ps1` fra prosjektroten.

For å regenerere begge filene, kjør landscape.py med NumPy og OpenCV og følgende seks GeoTIFF-filer fra © Kartverket, [Høydedata](https://hoydedata.no/), CC BY 4.0, i angitt rekkefølge. Alle utsnitt er i EPSG 25833.

| Filer | Vest | Sør | Øst | Nord | Oppløsning |
| --- | ---: | ---: | ---: | ---: | ---: |
| DTM1, DOM1 Botngård | 240400 | 7080550 | 244900 | 7082750 | 1 m |
| DTM1, DOM1 Kopparen | 240700 | 7082400 | 241600 | 7086250 | 1 m |
| DTM region | 235000 | 7075000 | 249000 | 7089000 | 8 m |
| DTM kyst og fjell | 205000 | 7050000 | 277000 | 7122000 | 24 m |

Det sjette utsnittet kommer fra [Kartverkets DTM-tjeneste](https://hoydedata.no/arcgis/rest/services/DTM/ImageServer/exportImage), format TIFF, 3000 × 3000 piksler, F32 uten kompresjon, bilineær interpolasjon. Modellen tar vare på strandlinjer, skjær og topper med flere målepunkter enn i åpent hav. Sjøfargen varierer etter avstand til land og er et visuelt virkemiddel. Den representerer ingen målte havdybder. På de siste to kilometerne er stein, lav, lyng og gras plassert prosedyremessig på den målte overflaten.

## Fra koordinater til motstand

Kildene bruker ETRS89 / UTM sone 33 (EPSG 25833). Veilinjen er ca. 9 540 m i horisontalplanet før utjevning. Generatoren korrigerer for kartmålestokk, interpolerer linjen og runder av knekkpunktene. Den lager 4 765 tverrsnitt med to meters avstand langs den horisontale aksen. Høydeprofilen glattes separat med et gaussfilter med standardavvik 7 m. Med prologen har spillet 4 865 tverrsnitt, 517,7 m opp og 45,6 m ned på utreisen. 3D-lengden er ca. 9 759 m. Hjulenes bane har litt annen lengde i svingene.

CSV-filen med GPS-koordinater og GPX-eksporten utelater prologen. Legg til 200 m på stasjonene for å finne riktig distanse i spillet. Kopparen-GPS.csv har stasjon, geografiske grader, høyde i meter, stigning i prosent og veidekke. I Content/DrivData/kopparen.csv er kolonnene lokal øst, sør og høyde i meter. Kartaksene følger UTM-rutenettet. DrivGameMode.cpp gjør om til centimeter. KopparenRoad.inl bygger to sammenhengende flater med egne teksturkoordinater, kornstørrelse, hjulspor og steinfragmenter. Bredde og tverrfall er modellert. Hjulenes kontaktpunkter bruker samme tverrsnitt.

DrivRide.cpp beregner stigning som 100 ganger høydeforskjellen delt på horisontal avstand i et vindu på opptil 9 m på hver side. På returen skifter stigningen fortegn. Største beregnede stigning er ca. 18,85 %. Kopparen.h styrer underlagsskiftet. DrivBikePhysics.h angir modellverdier for rullemotstanden til hver sykkel i Windows-versjonen.

| Sykkel | Asfalt | Grus |
| --- | ---: | ---: |
| Landevei | 0,0040 | 0,0130 |
| Grus | 0,0055 | 0,0075 |
| Tempo | 0,0045 | 0,0180 |

FTMS-broen sender rullemotstand og stigning som separate verdier. Eksisterende stigningsgrenser på rullestyringen på −2 % og +16 %, valgt vanskelighetsgrad og virtuelle gir gjelder fortsatt. Rullas faktiske respons avhenger også av maskinvaren. Fartsberegningen i spillet bruker hele veiprofilen.

## Bygg og kontroller

Kjør fra roten av DRIV med Node 26. Første kommando verifiserer filene uten å endre dem. Andre kommando lager CSV-filene og eksporterer GPX.

~~~powershell
node DRIV-Beta/Route/Kopparen/generate.mjs --check
node DRIV-Beta/Route/Kopparen/generate.mjs --gpx Fosenhallen-Kopparen.gpx
~~~

Følg [Windows-byggingen](../../../docs/Windows.md). Kjør deretter testen med den ferdige pakken. Testen kjører på en isolert gjest i 1440 × 810 med 251 W. Den simulerer alle fysikksteg og gjengir utvalgte partier på vei opp og ned.

~~~powershell
.\DRIV-UE-Kilde\Test-Kopparen.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder Direkte
~~~
