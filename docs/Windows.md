# Bygg Brostein for Windows

For 0.4.9.3 følger du [rutepakkingen med `--network49`](../Ruter/BIDRA.md#bygg-rutepakker-uten-unreal) for å kontrollere alle 50 hovedrutene og 17 varianter. Rutedataene har minste spillversjon 0.4.9.0. Versjonen på det kjørbare spillet følger Windows-bygget. Behold `DRIV-Unreal.exe`, `Start-DRIV.cmd` og de eksisterende profilnavnene.

For å prøve Tryvann bruker du en separat spillinstallasjon og en tom testmappe. Kjør `DRIV-UE-Kilde/Test-TryvannLand.ps1 -Place <spillmappe> -Work <testmappe>` for 52 kontrollpunkter eller `Test-TryvannTarn.ps1` for 12 kontrollpunkter rundt toppen. Begge bruker en gjest med 350 W. Bruk `-CheckExisting -Work <testmappe> -Take <opptak>` for å kontrollere et lagret opptak uten å starte spillet.

## Eldre bygg

For versjon 0.4.0 følger du [Oppdatering 4](Oppdatering4.md) og bruker `U4` som versjonsmappe. Kjør `Expand-HamarSpania.ps1` før Unreal-byggingen. Den setter også sammen kartdelene fra en ren Git-kopi. Eldre eksempler med `OsloPluss` gjelder den komplette mellomversjonen før pakkingen av launcheren.

## Appikon

[Brostein-ikonet](../Branding/README.md) følger med i installasjonsprogrammet,
startprogrammet og Unreal-spilleren ved neste bygg. Kjør
`DRIV-UE-Kilde/Test-SourceChecks.ps1` for å kontrollere at Unreal får samme
ikon som startprogrammet. Kontroller også skrivebordssnarveien og oppgavelinjen
i et nytt Windows-bygg.

## Lokal innlogging og treningsdagbok

På den aktuelle Windows-brukeren kan du opprette én lokal rytter med `New-LocalProfile.ps1`. Angi passordet i det skjulte feltet. Kommandoen avviser overskriving av en eksisterende profil.

~~~powershell
.\DRIV-UE-Kilde\Service\New-LocalProfile.ps1 -Username MinRytter -Kg 75 -Cm 175
~~~

Start spillet, logg inn og sjekk navnet øverst til høyre før du kobler til rulla. «Husk meg» gjelder denne Windows-brukeren. Velg **Avslutt og lagre tur** fra pausemenyen, deretter **Dagbok** for å se økta eller eksportere FIT. Treningsdata ligger lokalt under `%LOCALAPPDATA%\DRIV-Unreal\Profiles`. Nettkonto, lokal bruker og gjest har hver sin historikk. Gjesteturer slettes når gjesteøkta avsluttes. Passordet sendes aldri til nettsiden.

Vanlige uteturer starter i tørt vær med fast kveldssol. Dawn Patrol beholder morgensola og velodromen beholder banelyset. Du kan fortsatt velge regn, tåke eller skiftende vær i **Oslo Live**.

Kjør kommandoene fra prosjektroten i Windows PowerShell på Windows x64. Bruk en kort, skrivbar mappe utenfor kildekoden. Testene bruker egne mapper.

For målinger i pakket spill, følg [ytelsesplanen for Windows](Ytelse.md).

## Kontroller kildegenerering uten Unreal

Kjør `.\DRIV-UE-Kilde\Test-SourceChecks.ps1` i Windows PowerShell. Testen bruker midlertidige kopier, genererer begge de norske spillmodulene og den frittstående tjenesten med `-GenerateOnly`, og prøver deretter ett treff for lite og ett for mye. GitHub Actions kjører testen før tjenesten kompileres. Testen starter verken Unreal eller spillet.

Ved feil viser meldingen kildefil, søketekst, forventet og faktisk antall. Undersøk diffen før du endrer forventningen. De fleste markører skal finnes én gang. Tabellen viser forventede treff for de to modulene i OsloPluss.

| Regel | DRIV-Beta | DRIV-Kongsveien |
|---|---:|---:|
| DrivRide.cpp, RequestExit(false) | 9 | 10 |
| DrivRide.cpp, FCommandLine::Get | 21 | 12 |
| DrivGameMode.cpp, FCommandLine::Get | 17 | 11 |
| DrivGameMode.cpp, LoadFileToArray | 2 | 2 |
| DrivSession.h, sperre for assistert tur ved !bReady | 2 | 2 |

I Karriere.cs starter utsnittet ved den første av to Record-overlaster. Begge skal finnes før utsnittet fjernes. Kontrollene dekker bestemte tekstregler. Full kompilering og test av pakket spill er fortsatt nødvendig.

### Gjenbruk av byggemappe

Build-Hub.ps1 sammenligner filene i `Project\Source` med utdata fra gjeldende kjøring før kompilering. Med `-GenerateOnly` kontrolleres bare `Project\Source\DrivOslo`. Ved uventede filer stopper skriptet og viser stiene. Det kan være gamle kopier etter omdøping eller egne filer. Undersøk listen og bruk en ny, tom `-Work`-mappe. Ingen ekstra filer slettes. Config og Unreal-mellomfiler inngår ikke i kontrollen.

Windows-testen ovenfor sammenligner filnavn og SHA-256 for ren og gjenbrukt generering etter omdøping og sletting i midlertidige kopier.

## Bygg og test bare tjenesten

Jobben `service` i GitHub Actions kjører kommandoen nedenfor på `windows-2025` med Windows PowerShell og en egen mappe under `RUNNER_TEMP`.

Du trenger .NET Framework 4.8 og Windows SDK med Windows.winmd. Denne delen kan testes uten Unreal. Den kontrollerer blant annet gjestemodus, simulert kontokobling, adskilte profiler, FIT-eksport og lagring.

~~~powershell
$ErrorActionPreference = 'Stop'
$work = Join-Path $env:TEMP ('DRIV-' + [guid]::NewGuid().ToString('N').Substring(0,8))
.\DRIV-UE-Kilde\Service\Build.ps1 -Standalone -RunStandaloneTests -BuildRoot "$work\Build" -Destination "$work\Service"
~~~

## Bygg hele spillet

Fortsett i samme vindu etter tjenestetesten. Installer Unreal Engine 5.9 og C++-verktøyene i [DRIV.vsconfig](../DRIV-Beta/DRIV.vsconfig). Tilpass `$ue` til installasjonen din. Bruk et nytt arbeidsområde for hver ren bygging. Unreal trenger mye ledig diskplass.

~~~powershell
$ue = "$env:ProgramFiles\Epic Games\UE_5.9"
.\DRIV-UE-Kilde\Expand-Kopparen.ps1
.\DRIV-UE-Kilde\Expand-HamarSpania.ps1
$project = (Resolve-Path '.\DRIV-Beta\DrivOslo.uproject').Path
& "$ue\Engine\Build\BatchFiles\Build.bat" DrivOsloEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE) { throw 'Editor build failed' }

$engineBuild = $ue
# Hvis installasjonen er skrivebeskyttet, bruk disse to linjene før bygging
# .\DRIV-UE-Kilde\Worlds\Prepare-Engine.ps1 -BuildRoot "$work\Worlds" -Unreal $ue
# $engineBuild = "$work\Worlds\UE"

.\DRIV-UE-Kilde\Worlds\Build-World.ps1 -World DRIV-Beta -BuildRoot "$work\Worlds" -Unreal $ue -BuildEngine $engineBuild
.\DRIV-UE-Kilde\Build-Hub.ps1 -Work "$work\Hub" -Engine "$engineBuild\Engine"
$hub = "$work\Hub\Project\Binaries\Win64\DrivOslo-Win64-Shipping.exe"
.\DRIV-UE-Kilde\Package.ps1 -Output "$work\Portable" -Worlds "$work\Worlds\Ready" -Hub $hub -Service "$work\Service" -VersionFolder OsloPluss
Copy-Item .\DRIV-UE-Kilde\Installer\DRIV.txt "$work\Portable\DRIV.txt"
~~~

Editor-steget lager `Binaries/Win64` som pakkeverktøyet trenger. Bare DRIV-Beta trenger å pakkes som grunnverden. Menybygget legger inn kildekoden til Kongsveien. Bruk en ny byggemappe ved overgang fra en versjon med øyene. Pakkesteget kopierer norske rutedata og bilder og bruker den eksplisitte banen til den frittstående tjenesten. Byggeskriptene endrer blant annet TEMP i gjeldende prosess. Lukk PowerShell-vinduet etter bygging.

### Hamar og Spania

Fra prosjektroten kan du kjøre `python DRIV-Beta/Route/HamarSpania/check.py -v` uten Unreal. Testen kontrollerer de tre spanske rutefilene mot kjente kartpunkter, rundelengder og høydeprofiler. Se [kartgrunnlag og regenerering](../DRIV-Beta/Route/HamarSpania/README.md).

Kjør begge testene etter pakking med samme versjonsmappe som i pakkekommandoen. De bruker en isolert gjest og 251 W, åpner rutebildene, sykler gjennom mål og kontrollerer dagboka. Hamar-testen tar også en ekstra tur opp Gåsbubakken. Spania-testen sjekker at rytteren kan fortsette på en ny runde.

~~~powershell
.\DRIV-UE-Kilde\Test-Scenic.ps1 -Output "$work\Portable" -Work "$work\QA" -Region Hamar -VersionFolder OsloPluss
.\DRIV-UE-Kilde\Test-Scenic.ps1 -Output "$work\Portable" -Work "$work\QA" -Region Spania -VersionFolder OsloPluss
~~~

I `DRIV-Beta/Route/HamarSpania` ligger tre arkiver for Hamar og ti for Spania. De spanske rundene deler terrenget i `torrox-relief.bin.gz` og har hver sin fil for veien, omgivelsene og vegetasjonen. Kjør `Expand-HamarSpania.ps1` som vist over før du åpner rutene i editoren. Skriptet sjekker SHA-256 og stopper hvis en lokal fil avviker. Ta vare på filen og flytt den ut av rutemappen før du prøver igjen. `Package.ps1` pakker ut de samme filene direkte i spillets rutemappe, også ved en ren utsjekk. Arkivene ligger utenfor `Content` slik at Unreal ikke pakker med seg de komprimerte kopiene.

Når terrenget er endret, lag et nytt arkiv fra den tilhørende binærfilen med Python `gzip.GzipFile(filename='', mode='wb', fileobj=dest, compresslevel=6, mtime=0)`. Oppdater SHA-256 for den utpakkede filen i `Expand-HamarSpania.ps1`. Test utpakking med `-Destination` til en tom mappe.

## Kontroller pakken og lag installasjonsfil

~~~powershell
.\DRIV-UE-Kilde\Test-Single.ps1 -Output "$work\Portable" -Work "$work\QA" -Standalone -NoShots -VersionFolder OsloPluss
.\DRIV-UE-Kilde\Test-RouteSort.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder OsloPluss
.\DRIV-UE-Kilde\Test-Bikes.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder OsloPluss
.\DRIV-UE-Kilde\Test-Sorkedalen.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder OsloPluss
.\DRIV-UE-Kilde\Test-TryvannTarn.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder OsloPluss
.\DRIV-UE-Kilde\Installer\Build.ps1 -Source "$work\Portable" -Output "$work\Setup" -WorkRoot "$work\Installer"
~~~

Kjør `python DRIV-Beta/Route/Oslo/check.py --rebake` med NumPy for å sjekke profilene og returene. Filene i `DRIV-UE-Kilde/RoutePhotos` er to skjermbilder fra spillet per rute, i JPEG på 640 × 320 piksler. Kjør `node Web/build-routes.mjs` etter endringer i bilder eller profiler. Kjør begge langturene med 251 W, målgang, retur og visning av bildene i Windows med følgende kommando.

~~~powershell
.\DRIV-UE-Kilde\Test-Oslo.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder OsloPluss
~~~

Etter pakking kan du kjøre `Test-Maridalen.ps1` med `-Route maridalen` og `-Route ring3`, samme `-Output` som ved pakking, en egen `-Work` for QA og tilsvarende `-VersionFolder`. Begge testene bruker en isolert gjest på 251 W og lagrer bilder, kontrollerer turstatistikk og verifiserer passering eller stopp ved Teknisk museum. Kartfilene testes uten Unreal med `python DRIV-Beta/Route/Maridalen/check.py`.

`Start-Maridalen.cmd` og `Start-Ring3.cmd` forhåndsvelger henholdsvis Maridalen og Gressbanen. I den portable utgaven åpner `Start-Sorkedalen.cmd` spillet med `-DrivSorkedalen`. Dette velger langturen etter innlogging uten å starte syklingen. Standardikonet åpner den vanlige menyen. På eldre utviklingsmaskiner som har en snarvei til `DRIV-Start\DRIV.exe`, kan `LegacyEntry.cs` kompileres som Windows-program med .NET Framework og System.Windows.Forms. Behold det gamle programmet som `DRIV-Classic.exe` ved siden av dette startprogrammet. Nyinstallasjoner trenger bare `DRIV-Unreal.exe`.

Start `DRIV-Unreal.exe` i Portable og test gjest, manuell watt, tur, pause og lagring. Installasjonsprogrammet ligger i `Setup\DRIV-Setup.exe`. Det er usignert. Kontroller utgaven på en ren test-PC før du gjør den tilgjengelig for spillere.

## Test spillerreisen i Windows

**Automatisk med ferdig pakke.** Kjør fra prosjektroten etter pakkesteget ovenfor. Bruk den samme midlertidige arbeidsmappen. Utelat `-NoShots` for å beholde skjermbilder.

~~~powershell
.\DRIV-UE-Kilde\Test-Single.ps1 -Output "$work\Portable" -Work "$work\QA" -Standalone -VersionFolder OsloPluss
~~~

Standardplanen kjører den pakkede Unreal-klienten i et usynlig vindu på 1440 × 810 med gjest og 251 W manuelt. Den prøver Tryvann, Kongsveien og Oslo 3 kings (`oslo-3-kings`). Den kontrollerer riktig verden og prosess, retur til menyen, tre dagbokoppføringer og statistikk fra siste tur. Se etter `PASS` og mappen med testresultater. GitHub-jobben `service` bruker simulerte turfiler og dekker bare C#-tjenesten.

**Manuelt i den pakkede klienten.** Bruk en ren Windows-testbruker og gjestemodus. Gjenta for hver av de tre rutene med 251 W manuelt.

1. Start `DRIV-Unreal.exe` i Portable. Noter byggversjon, rutenavn og faktisk vindusstørrelse, helst 1440 × 810.
2. Start turen og kontroller at tid og distanse øker. Trykk mellomrom for pause. Vent noen sekunder og kontroller at telleren står stille.
3. Fortsett med mellomrom. Kontroller at tid og distanse fortsetter fra forrige verdi. Avslutt og lagre uten hurtigspoling.
4. Gå til menyen og åpne dagboken igjen. Kontroller at det finnes én ny oppføring med riktig rute og effekt. Åpne statistikken og sammenlign tid og distanse med turen.
5. Registrer resultat og eventuelle avvik per rute. Etter alle tre turene skal en ny gjesteøkt starte uten den forrige gjestens turer.

Disse kontrollene tester manuell effekt. Fysisk Bluetooth-utstyr og varig lagring for en innlogget Windows-profil krever egne tester.

## Oslo Dawn Patrol og utsikten over byen

Kjør følgende etter pakking. Bruk samme versjonsmappe som ved pakking.

~~~powershell
python DRIV-Beta/Route/DawnPatrol/check.py
python DRIV-Beta/Route/OsloPanorama/check.py
.\DRIV-UE-Kilde\Test-DawnPatrol.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder OsloPluss
~~~

Testen bruker en gjest med 251 W, åpner begge rutebildene, passerer mål, fortsetter på neste runde og kontrollerer dagboka. Start-Dawn-Patrol.cmd forhåndsvelger runden. Ved toppene på Oslo 3 kings og Oslo spesial skal fire trykk på U vise Oslofjorden, Bjørvika, den andre toppen og til slutt vanlig kamera. Test også Tryvann alene, der løypa har en egen nullhøyde.

## Kontroller Oslo Live i OsloPluss

Den portable utgaven bruker `DRIV-Spill\OsloPluss`. Oppgi samme versjonsmappe til alle testene. Under **Ruter → Norge** skal det være 17 rader og 16 valgbare ruter. Under **Spania** er alle tre rutene valgbare. **Oslo Free Ride** skal vise **Kommer snart**, mangle klikkfelt og være uten egen startsnarvei. `Test-RouteSort.ps1` kontrollerer alle tre sorteringsknappene mot de valgbare radene.

**Enebakk Rundt** har rute-ID `enebakk`. Spillet følger [GPX-sporet fra IK Hero](https://www.ikhero.no/informasjon-til-rytterneac65692e) og stopper ved målstreken på Skullerud etter 83 484 m med 833 høydemeter. Kontroller at ruteprofilen, landskapet, snarveien og begge rutebildene er med i pakken.

~~~powershell
$rides = "$work\Portable\DRIV-Spill\OsloPluss\Worlds\DRIV-Beta\DrivOslo\Content\Rides"
foreach ($name in 'enebakk','enebakk-scene') {
    $source = Get-FileHash -LiteralPath "DRIV-Beta\Content\DrivData\$name.csv"
    $copy = Get-FileHash -LiteralPath "$rides\Norge\DrivData\$name.csv"
    if ($source.Hash -ne $copy.Hash) { throw "Unexpected road data in $name.csv" }
}
Get-Item -ErrorAction Stop -LiteralPath "$work\Portable\Start-Enebakk-Rundt.cmd",
    "$rides\RoutePhotos\enebakk-1.jpg", "$rides\RoutePhotos\enebakk-2.jpg"
if (Test-Path -LiteralPath "$work\Portable\Start-Oslo-Free.cmd") {
    throw 'Unexpected shortcut for disabled Oslo Free Ride'
}
~~~

Kjør begge prøveturene med den frittstående Windows-utgaven. De bruker hver sin midlertidige gjest med 251 W.

- `Test-Enebakk.ps1` åpner rutebildene, sjekker at rytteren er alene uten Ghost ved start, etter G, F og L, ved omstart og ved mål. Den kontrollerer J og T, starter på nytt ved null og sykler hele rittet. Den sjekker stopp ved mål, fullført tur og dagbok.
- `Test-OsloLive.ps1` prøver værvalg, kart og lyd på Enebakk Rundt og sjekker at G ikke legger til ryttere. Den starter så Dawn Patrol to ganger, prøver regn og høydepunkter og sjekker at gjesten har tre turer i dagboka.

~~~powershell
.\DRIV-UE-Kilde\Test-Enebakk.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder OsloPluss
.\DRIV-UE-Kilde\Test-OsloLive.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder OsloPluss
~~~

### Prøvetur i den portable utgaven

Bruk gjest, manuell effekt på 251 W og et vindu på 1440 × 810. Hold vanlig hastighet for å kontrollere lagring og rekorder. [Tastelisten](../README.md#taster-under-turen) gjelder Windows.

1. Åpne `Start-Enebakk-Rundt.cmd` og sjekk at rutesiden og Oslo Live er uten valg for felt, gruppefart og Ghost. Start turen og trykk G, F og L. Sjekk at du fortsatt sykler alene, at kartet bare viser deg, og at løypa er fri for biler. Prøv 1–6, J ved 10 km igjen og T ved 300 m igjen. Fortsett med mellomrom etter et hopp. Prøv B to ganger i pause for å åpne og avslutte fototuren.
2. Velg **Oslo Dawn Patrol** for å starte ved Dildonissen. Sjekk Kongsveien opp mot Solveien. Test også den separate Kongsveien-runden. Tab skal veksle mellom to målestokker og skjult kart. På den separate runden viser kartet også de to tidtakingsportene. Den har egne innstillinger og ingen Oslo Live-meny.
3. Velg **Oslo Live → Dawn Patrol**. Sjekk morgenlyset, ta en føring med L og følg feltet. Det skal være fri fart fra 18,208 til 23,108 km og deretter samling. Etter første runde tar feltet kaffepause. På vanlig Oslo Dawn Patrol skal turen fortsette over målstreken uten pause.
4. Velg **Onsdagstempoen** i Maridalen. Sjekk enkeltstart og at le forblir 0 %. I **Tryvann Grand Prix** skal målplasseringen vises ved tårnet. På **Søndagsturen** skal feltet samle seg og bytte på å dra.
5. Prøv samme strekning i sommerregn og vinter med nedbør. Se etter våt asfalt, snø langs veien og snøfnugg om vinteren. Sjekk at nedbøren opphører inne i Ring 3-tunnelene. Velg skiftende vær for å se vind, skyer og nedbør endre seg underveis.
6. Trykk Y etter minst 15 sekunder. Sjekk tre klipp à fire sekunder uten at tid eller distanse øker. Prøv også å avbryte med Y. I begge tilfeller skal turen stå på pause. Fortsett med mellomrom.
7. Fullfør en vanlig tur på Tryvann med Ghost på og start samme rute på nytt i samme gjesteøkt. Kontroller tidsforskjell og K-panelet. Test også en tur med spoling. Den skal ikke gi nye rekorder. Rulle og manuell watt har egne rekorder.
8. Slå musikken av i rutemenyen og kontroller at valget overlever en omstart. Test F8 med spilllyden på, og sjekk at M også demper musikken. Lyden av trafikk, underlag og omgivelser er senket med omtrent 4 dB.

Arrangementene bruker lokale, simulerte ryttere. En frakoblet nettindikator er forventet med `-Standalone`. Prøveturen dekker verken flerspiller over nett eller en fysisk Bluetooth-rulle. Nettleserutgaven har egne kontroller og lagrer fremdrift separat.
