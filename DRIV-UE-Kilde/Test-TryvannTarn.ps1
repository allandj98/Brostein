<#
.SYNOPSIS
Tester Tryvannstårnet og returen med 12 låste kontrollpunkter, 350 W, 90 kg og 1920 x 1080.
.DESCRIPTION
Nye tester bruker Invoke-TryvannCapture.ps1 gjennom Test-TryvannLand.ps1. Kontrollpunktene følger Tryvannsveien
fra 5,500 km over parkeringen ved 5,590 km, til vendingen ved 6,012 km. På vei ned svarer S6020, S6130,
S6250 og S6390 til stasjon 6,004 km, 5,894 km, 5,774 km og 5,634 km. Punktene på denne returlinjen
har egne WGS84-koordinater beregnet fra spillruten. Kolonnen Målt_m er spillets stasjon i meter.
Med -CheckExisting kontrolleres bildene og utgangskodene i Summit3 eller valgt opptak uten å starte spillet.
Et komplett opptak av alle landemerkene kan også brukes.
.EXAMPLE
.\Test-TryvannTarn.ps1 -Work .\QA -CheckExisting
.EXAMPLE
.\Test-TryvannTarn.ps1 -Work .\QA -CheckExisting -Take Matched49
.EXAMPLE
.\Test-TryvannTarn.ps1 -Place .\Brostein -Work .\QA -Take NyTopptest
#>
[CmdletBinding()]
param(
    [string]$Place,
    [string]$Work=[IO.Path]::GetTempPath(),
    [ValidatePattern('^[a-zA-Z0-9_-]{1,80}\z')][string]$Take,
    [switch]$CheckExisting
)
& "$PSScriptRoot\Test-TryvannLand.ps1" -Kind top @PSBoundParameters
