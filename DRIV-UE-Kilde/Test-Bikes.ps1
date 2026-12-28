[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$Work,
    [string]$VersionFolder='Direkte',
    [switch]$NoShots
)
$ErrorActionPreference='Stop'
# Use real Slate hit tests and the shipping viewport with a temporary guest.
# No live Bluetooth, account, or profile data is needed.
$plan=@(
    'ready','click guest','in','click watts','input 251','click manual',
    'click route:tryvann','click bikes','shot Road',
    'click equip:0:1','shot Gravel','click routes','click surface:gravel','shot Surface',
    'click start','act skip','road','shot GravelRide','finish','wait','shot GravelStats',
    'click routes','click route:kongsveien','click surface:paved','click bikes',
    'click equip:0:2','shot TT','click routes','click start','act skip','road','shot TTRide','finish','wait',
    'click garage','click category:1','click equip:0:0','click routes',
    'act region:Solerna Island','click route:solerna-13','click start','act skip',
    'road','shot IslandRide','finish','wait'
)
$expected=@{
    'tryvann'=@{id=1; kg='8.7'; drag=0; gravel=$true}
    'kongsveien'=@{id=2; kg='8'; drag=20; gravel=$false}
    'solerna-13'=@{id=0; kg='8'; drag=0; gravel=$false}
}
$qa=& "$PSScriptRoot\Test-Single.ps1" -ExpectedBikes $expected -Standalone -Output $Output -Work $Work -VersionFolder $VersionFolder -Plan $plan -NoShots:$NoShots
$state=[IO.File]::ReadAllText("$qa\state.json") | ConvertFrom-Json
if($state.error -or $state.riding -or !$state.guest -or $state.diary.Count -ne 3){
    throw "Missing guest rides. See $qa."
}
if($state.appearance -notmatch ' -KitBike=0\b' -or @($state.equipment | Where-Object id -like '0:*').Count -ne 3){
    throw "Unexpected equipment. See $qa."
}
foreach($f in Get-ChildItem -LiteralPath $qa -Filter 'ride-*.txt'){
    if([IO.File]::ReadAllText($f.FullName) -notmatch '251[,\.]0 W'){throw "Unexpected ride power: $f"}
}
Write-Host 'PASS three bikes, manual 251 W, both surfaces, three worlds and guest ride log.'
$qa
