# Bygg DRIV for Windows

Kjør kommandoene fra prosjektroten i Windows PowerShell på Windows x64. Bruk en kort, skrivbar mappe utenfor kildekoden. Testene bruker egne mapper.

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
