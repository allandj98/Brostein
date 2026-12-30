# Rutedata for DRIV 4 på Windows

Kjør kommandoene i PowerShell fra prosjektroten. Bruk [kontrollskriptet](../DRIV-UE-Kilde/Test-RouteData.py) med Python 3.11 eller nyere før du bygger. Det leser kildefilene uten å endre dem.

~~~powershell
python DRIV-UE-Kilde/Test-RouteData.py
python DRIV-UE-Kilde/Test-RouteData.py --list
~~~

## Første bygg fra Git

Oslo-kartet (`oslo.dmap`) ligger i tre deler og Gåsbu-terrenget (`hamar-gasbu.bin.gz`) i to. Alle delene ligger i samme mappe som filen de utgjør. Kontrollskriptet over leser dem direkte. Windows-byggingen setter dem sammen automatisk i `Expand-HamarSpania.ps1` og sjekker SHA-256 før bruk. Du kan også kjøre dette trinnet separat i PowerShell før en kart- eller geometritest.

~~~powershell
./DRIV-UE-Kilde/Join-RouteData.ps1
python DRIV-UE-Kilde/Test-RouteData.py
~~~

Skriptet lar eksisterende filer ligge. Hvis en lokal kopi avviker etter et grenbytte, ta vare på den utenfor prosjektet før du kjører kommandoen på nytt. Ved oppdatering av kartene deler du den nye filen i blokker på 10 MiB i rekkefølge fra `.part01`. Oppdater delene, filens kontrollsum og eventuelt antallet deler i byggeskriptet i samme commit.

## Det som må følge kildekoden

Tabellen viser tilleggene til de eksisterende Oslo-, Kongsveien-, Kopparen- og Lysebotn-filene. Alle filnavn og SHA-256-verdier ligger i kontrollskriptet. De 47 filene utgjør omtrent 103,3 MB. For CSV sammenlignes linjeskift som LF.

| Mappe | Filer |
| --- | --- |
| `DRIV-Beta/Content/DrivData` | 5 profiler for Gåsbu, Tangen og de tre Torrox-rundene i CSV, samt `hamar-arena.bin`, `hamar-flora.bin` og `hamar-extra0.bin` til `hamar-extra5.bin` |
| `DRIV-Beta/Route/HamarSpania` | 13 arkiver i formatet `.bin.gz`. Hamar har tre, medregnet `gasbu-arena.bin.gz`. Torrox har ett felles terreng og tre filer per runde. |
| `DRIV-Beta/Route/Atlas/Maps` | 11 minikart i formatet DMA1. Pakkingen bruker både `torrox.dmap` og det separate kartet for hver spanske runde. |
| `DRIV-UE-Kilde/RoutePhotos` | To spillbilder i JPEG per ny rute, 640 × 320 piksler, totalt ti. |

Hvis dataene ligger utenfor Git, be prosjektets utgivelsesansvarlige om kildefilene for samme revisjon, med mappene fra tabellen bevart. Sett `$data` til mappen som inneholder `DRIV-Beta` og `DRIV-UE-Kilde` fra denne leveransen. Kontroller først hele leveransen, og kopier bare manglende filer til en ren utsjekk.

~~~powershell
$check = 'DRIV-UE-Kilde/Test-RouteData.py'
python $check --data-only $data
if ($LASTEXITCODE) { throw 'Kontroller kildepakken før kopiering.' }
foreach ($name in (python $check --list)) {
    if (Test-Path -LiteralPath $name) { continue }
    New-Item -ItemType Directory -Force -Path (Split-Path $name) | Out-Null
    Copy-Item -LiteralPath (Join-Path $data $name) -Destination $name
}
python $check
if ($LASTEXITCODE) { throw 'Stopp byggingen og rett avvikene.' }
~~~

## Bygg og kontroll

Følg [Windows-byggingen](Windows.md) med versjonsmappe `U4`. [Expand-HamarSpania.ps1](../DRIV-UE-Kilde/Expand-HamarSpania.ps1) kontrollerer SHA-256 for utpakkede filer. [Package.ps1](../DRIV-UE-Kilde/Package.ps1) pakker ut dataene i den komplette spillmappen. Bruk deretter [veiledningen for oppdateringer](../DRIV-UE-Kilde/Update/README.md) for å lage rutelager, signert katalog og installasjonsfil med `Launcher/pack.py` og byggeskriptene. Oppbevar utpakkede kopier, genererte strømmedeler, nedlastingslager, signeringsnøkler og Windows-bygg utenfor Git.

Ved endringer i veier eller kart brukes Python 3.12, NumPy og Pillow. Kjør kontrollene under og oppdater bare kontrollsummene for gjennomgåtte endringer.

~~~powershell
python DRIV-Beta/Route/Gasbu/validate.py
python DRIV-Beta/Route/HamarSpania/check.py -v
python DRIV-Beta/Route/Atlas/audit.py
~~~

## Kilder og gjenbygging

- [Gåsbu](../DRIV-Beta/Route/Gasbu/README.md) beskriver kartuttrekket fra Geofabrik, terreng fra Kartverket under CC BY 4.0 og rekkefølgen for `course.py`, `scene.py` og `pack.py`. Behold `Gasbu/marks.json` med tidtakingspunktene.
- [Torrox](../DRIV-Beta/Route/HamarSpania/README.md) viser kontrollsummene for Andalucía-uttrekket og begge Copernicus GLO-30-flisene samt hvordan ruter, terreng og bygninger lages. Nye uttrekk kan gi andre resultater.
- [Atlas](../DRIV-Beta/Route/Atlas/README.md) beskriver kartbyggingen, inkludert eldre lokale koordinatsystemer. Behold originalene for Tangen, Hamar-modellene og de eldre kartene. Dagens kartuttrekk alene gjenskaper ikke disse.
- Behold krediteringen i [Kartkilder.txt](../DRIV-Beta/Route/Atlas/Kartkilder.txt) og [DRIV.txt](../DRIV-UE-Kilde/Installer/DRIV.txt), inkludert © OpenStreetMap-bidragsytere, ODbL 1.0 og Copernicus-vilkårene. Kontroller delingsrettigheter for modeller og bilder før publisering.
