# Arbeid med ruter i DRIV

[Alle ruter](README.md) · [Kildedata](../docs/Rutedata4.md) · [Windows-bygg](../docs/Oppdatering4.md)

## Endre en rute

1. Lag en egen gren fra siste felles versjon med Windows 4 og rutemappen.
2. Åpne ruten i [oversikten](README.md). Under «Rediger ruten» finner du kjørelinjen, modellene og verktøyene. Endre den lenkede originalen. Oppdater beskrivelse eller kildelenker i rutens `rute.json`.
3. Sjekk de andre rutene som bruker samme vei. For eksempel deler de tre Lysebotn-variantene én fil. Etter endringer på Tryvann kontrollerer du også Sørkedalen, Oslo 3 kings og Oslo spesial.
4. Bygg oversikten på nytt, og legg oppdaterte filer og tester i samme pull request. Oppgi rute, strekning og hva du har prøvd i spillet.

Bruk Python 3.11 eller nyere og Node 24 eller 26 fra prosjektroten. På Windows kan Python-kommandoen hete `python`.

~~~sh
python3 Ruter/bygg.py
python3 Ruter/bygg.py --check
python3 DRIV-UE-Kilde/Test-RouteData.py
~~~

Ved nye kilder, oppdater kontrollsummer og lister etter [veiledningen](../docs/Rutedata4.md). Ny rute-ID må også inn i spillet, tjenesten og pakkingen. Se [registreringen i pack.py](../DRIV-UE-Kilde/Launcher/pack.py). Lag så en egen mappe med samme ID under land og område, to bilder og en `rute.json` etter mønster fra [Tryvann](Norge/Oslo/tryvann/rute.json).

## Hvilke filer brukes hvor?

| Fil | Bruk |
| --- | --- |
| `rute.json` | Redigerbar beskrivelse og veiviser til kildefiler, med stier fra prosjektroten. |
| `spor.json` | 180 punkter for forhåndsvisning. Hvert punkt er lokal x, y og høyde i meter. Bruk kjørelinjen i full oppløsning til fysikk. |
| `profil.svg` og `README.md` | Generert rutekort med høyde relativt til start. |
| `katalog.json` | Generert oversikt for klienter. `folder` er relativ til Ruter. `photos` og `course` regnes fra prosjektroten. `platform` angir kilden til ruten. Sjekk lokalt hvilke ruter Mac-prosjektet støtter. |
| `catalog.json` i en bygget rutepakke | Nedlastingskatalog for Windows med versjonsnummer, avhengigheter og kontrollsummer. Launcheren krever også signatur. |

## Bygg rutepakker uten Unreal

Kjør fra en ren Git-kopi med Python 3.11 eller nyere. Velg en **ny mappe utenfor prosjektet**. Eksempelet bruker katalognummer 2. Bruk et høyere nummer enn sist utgitt ved en ny versjon.

~~~sh
python3 Ruter/pakk.py ../DRIV-test-2 --sequence 2
python3 Ruter/bygg.py --check --feed ../DRIV-test-2
~~~

Skriptet leser kildefilene, setter sammen delte arkiver i en midlertidig mappe og kontrollerer innholdet. Resultatet er en usignert Windows-katalog med ruteobjekter. Fjellrutene fra nettversjonen blir holdt utenfor. Den siste kommandoen sammenligner rutenavn, traséer, lengder og høydemeter mot oversikten.

## Fra GitHub til en ny tur

En push oppdaterer kildekoden. Før spillet kan hente en endring ved oppstart, må en godkjent katalog signeres og legges på den konfigurerte rutetjeneren sammen med nye objekter. Følg [utgivelsesveiledningen](../DRIV-UE-Kilde/Update/README.md). Behold forrige fungerende versjon. Endringer i kompilert spillkode eller innebygde data krever nytt spillbygg. Test med en separat installasjon. Hold nedlastingslager, nøkler, profiler og lisensierte ressurser utenfor Git.

## Kilder

- Kartdata © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright), ODbL 1.0. Se [kartgrunnlaget](../DRIV-Beta/Route/Atlas/README.md) og [krediteringen](../DRIV-UE-Kilde/Installer/DRIV.txt).
- [Gåsbu](../DRIV-Beta/Route/Gasbu/README.md) og [Kopparen](../DRIV-Beta/Route/Kopparen/README.md) beskriver grunnlaget fra blant andre Kartverket og Statens vegvesen.
- [Torrox](../DRIV-Beta/Route/HamarSpania/README.md) bruker bl.a. Copernicus DEM GLO-30. [Trollstigen og Dalsnibba](../Web/mountains/sources.txt) har egne kilder.
