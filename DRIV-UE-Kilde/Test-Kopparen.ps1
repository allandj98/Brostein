[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [string]$VersionFolder='OsloPluss')
$ErrorActionPreference='Stop'
# A disposable guest cycles every physics step. "pedal" advances simulation
# time at 251 W until the requested cumulative station, not a teleport.
$plan=@(
    'ready','click guest','in','click watts','input 251','click manual',
    'click route:kopparen','shot Meny','click start','act skip','road',
    'station 0 55','shot Fosenhallen','shot Kvartett','shot Is','pedal 85','station 85 110','shot Lop',
    'pedal 112','station 112 137','shot Port','pedal 125','station 125 150','shot Bro',
    'pedal 190','station 190 215','shot Start','pedal 199','station 199 224','shot Simon','pedal 204','station 204 229','shot Skilt',
    'pedal 485','station 485 510','shot Botngard','pedal 718','station 718 743','shot Sentrum','pedal 1190','station 1190 1220','shot Sjoen',
    'pedal 1825','station 1825 1850','shot Fjord','pedal 2535','station 2535 2560','shot Eng','pedal 4226','station 4226 4251','shot Sauer',
    'pedal 4656','station 4656 4671','shot Skifte',
    'pedal 4953','station 4953 4984','shot Grus','pedal 5836','station 5836 5861','shot Skog',
    'pedal 8285','station 8285 8312','shot Sving',
    'pedal 8640','station 8640 8659','shot Hei','pedal 9120','station 9120 9145','shot Rygg',
    'pedal 9290','station 9290 9315','shot Kyst','pedal 9426','station 9426 9448','shot Berg',
    'pedal 9506','station 9506 9525','shot SisteSving',
    'pedal 9546','station 9546 9556','shot Kneik','pedal 9600','station 9600 9624','shot Radio','pedal 9660','station 9660 9680','shot Mast','pedal 9686','station 9686 9699','shot ToppVarde',
    'pedal 9712','station 9712 9727','shot Topp','pedal 9722','station 9722 9728','shot Oyene',
    'pedal 9750','station 9660 9706','shot Retur','pedal 9810','station 9600 9646','shot Utsikt','pedal 9940','station 9460 9516','shot Ned',
    'pedal 10120','station 9280 9336','shot Nedre',
    'pedal 15030','station 4350 4426','shot Asfalt',
    'pedal 19425','station 0 38','finish','wait','shot Turtall'
)
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -Standalone -VersionFolder $VersionFolder -Plan $plan -TimeoutSeconds 420
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$route=$state.routes|Where-Object id -eq 'kopparen'
if($state.error -or !$state.guest -or !$route.installed -or $route.length -ne 9728 -or $route.ascent -ne 518 -or
    $state.mode -ne 'manual' -or $state.watts -ne 251 -or $state.statsTitle -ne 'Kopparen' -or
    $state.statsSummary -notmatch '(Fullf.rt|Completed)$' -or $state.statsId -notin $state.diary.id -or
    '251 W' -notin $state.stats.value -or '481 m' -notin $state.stats.value){
    throw "Unexpected ride state in $qa"
}
Write-Host 'PASS Kopparen at 251 W, both surfaces in both directions, guest ride summary'
$qa
