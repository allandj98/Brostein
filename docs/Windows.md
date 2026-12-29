# Bygg DRIV for Windows

Kjør kommandoene fra prosjektroten i Windows PowerShell på Windows x64. Bruk en kort, skrivbar mappe utenfor kildekoden. Testene bruker egne mapper.

For målinger i pakket spill, følg [ytelsesplanen for Windows](Ytelse.md).

## Kontroller kildegenerering uten Unreal

Kjør `.\DRIV-UE-Kilde\Test-SourceChecks.ps1` i Windows PowerShell. Testen bruker midlertidige kopier, genererer alle tre verdener og den frittstående tjenesten med `-GenerateOnly`, og prøver deretter ett treff for lite og ett for mye. GitHub Actions kjører testen før tjenesten kompileres. Testen starter verken Unreal eller spillet.

Ved feil viser meldingen kildefil, søketekst, forventet og faktisk antall. Undersøk diffen før du endrer forventningen. De fleste markører skal finnes én gang. Viktige unntak i 0.2.3 er følgende.

| Regel | DRIV-Beta | DRIV-Kongsveien | Solara |
|---|---:|---:|---:|
| DrivRide.cpp, RequestExit(false) | 9 | 10 | 3 |
| DrivRide.cpp, FCommandLine::Get | 16 | 12 | 9 |
| DrivGameMode.cpp, FCommandLine::Get | 15 | 11 | 10 |
| DrivGameMode.cpp, LoadFileToArray | 2 | 2 | 1 |
| DrivSession.h, sperre for assistert tur ved !bReady | 2 | 2 | 2 |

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
.\DRIV-UE-Kilde\Package.ps1 -Output "$work\Portable" -Worlds "$work\Worlds\Ready" -Hub $hub -Service "$work\Service" -VersionFolder Direkte
Copy-Item .\DRIV-UE-Kilde\Installer\DRIV.txt "$work\Portable\DRIV.txt"
~~~

Editor-steget lager `Binaries/Win64` som pakkeverktøyet trenger. Bare DRIV-Beta trenger å pakkes som grunnverden. Menybygget legger inn kildekoden til Kongsveien og Solara. Pakkesteget kopierer rutedataene deres og bruker den eksplisitte banen til den frittstående tjenesten. Byggeskriptene endrer blant annet TEMP i gjeldende prosess. Lukk PowerShell-vinduet etter bygging.

## Kontroller pakken og lag installasjonsfil

~~~powershell
.\DRIV-UE-Kilde\Test-Single.ps1 -Output "$work\Portable" -Work "$work\QA" -Standalone -NoShots -VersionFolder Direkte
.\DRIV-UE-Kilde\Test-Bikes.ps1 -Output "$work\Portable" -Work "$work\QA"
.\DRIV-UE-Kilde\Test-Sorkedalen.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder Direkte
.\DRIV-UE-Kilde\Test-TryvannTarn.ps1 -Output "$work\Portable" -Work "$work\QA" -VersionFolder Direkte
.\DRIV-UE-Kilde\Installer\Build.ps1 -Source "$work\Portable" -Output "$work\Setup" -WorkRoot "$work\Installer"
~~~

I den portable utgaven åpner `Start-Sorkedalen.cmd` spillet med `-DrivSorkedalen`. Dette velger langturen etter innlogging uten å starte syklingen. Standardikonet åpner den vanlige menyen. På eldre utviklingsmaskiner som har en snarvei til `DRIV-Start\DRIV.exe`, kan `LegacyEntry.cs` kompileres som Windows-program med .NET Framework og System.Windows.Forms. Behold det gamle programmet som `DRIV-Classic.exe` ved siden av dette startprogrammet. Nyinstallasjoner trenger bare `DRIV-Unreal.exe`.

Start `DRIV-Unreal.exe` i Portable og test gjest, manuell watt, tur, pause og lagring. Installasjonsprogrammet ligger i `Setup\DRIV-Setup.exe`. Det er usignert. Kontroller utgaven på en ren test-PC før du gjør den tilgjengelig for spillere.

## Test spillerreisen i Windows

**Automatisk med ferdig pakke.** Kjør fra prosjektroten etter pakkesteget ovenfor. Bruk den samme midlertidige arbeidsmappen. Utelat `-NoShots` for å beholde skjermbilder.

~~~powershell
.\DRIV-UE-Kilde\Test-Single.ps1 -Output "$work\Portable" -Work "$work\QA" -Standalone -VersionFolder Direkte
~~~

Standardplanen kjører den pakkede Unreal-klienten i et usynlig vindu på 1440 × 810 med gjest og 251 W manuelt. Den prøver Tryvann, Kongsveien og Monte Solerna (`solerna-13`). Den kontrollerer riktig verden og prosess, retur til menyen, tre dagbokoppføringer og statistikk fra siste tur. Se etter `PASS` og mappen med testresultater. GitHub-jobben `service` bruker simulerte turfiler og dekker bare C#-tjenesten.

**Manuelt i den pakkede klienten.** Bruk en ren Windows-testbruker og gjestemodus. Gjenta for hver av de tre rutene med 251 W manuelt.

1. Start `DRIV-Unreal.exe` i Portable. Noter byggversjon, rutenavn og faktisk vindusstørrelse, helst 1440 × 810.
2. Start turen og kontroller at tid og distanse øker. Trykk mellomrom for pause. Vent noen sekunder og kontroller at telleren står stille.
3. Fortsett med mellomrom. Kontroller at tid og distanse fortsetter fra forrige verdi. Avslutt og lagre uten hurtigspoling.
4. Gå til menyen og åpne dagboken igjen. Kontroller at det finnes én ny oppføring med riktig rute og effekt. Åpne statistikken og sammenlign tid og distanse med turen.
5. Registrer resultat og eventuelle avvik per rute. Etter alle tre turene skal en ny gjesteøkt starte uten den forrige gjestens turer.

Disse kontrollene tester manuell effekt. Fysisk Bluetooth-utstyr og varig lagring for en innlogget Windows-profil krever egne tester.
