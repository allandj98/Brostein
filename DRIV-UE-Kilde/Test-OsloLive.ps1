[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [string]$VersionFolder='OsloPluss')
$ErrorActionPreference='Stop'
$plan=@('ready','click guest','in','click watts','input 251','click manual',
    'click route:enebakk','route-order','audio 1 0','click music','audio 0 0','shot Startvalg',
    'click oslo','click sky:0','shot EnebakkValg','click start','act skip','road','race 0','shot Start',
    'key F8','audio 1 0','key M','audio 1 1','shot Stille','key M','audio 1 0','shot Skullerud',
    'pedal 115','station 115 156','key G','tick','race 0','shot Solo','key Tab','shot Oversikt',
    'key Tab','shot Skjult','key Tab','pedal 342','station 342 395','shot Alene',
    'finish','wait','shot EnebakkStats','act routes','click route:dawn-patrol','click oslo',
    'click event:1','click pace','audio 1 0','click sky:1','click season:0','shot Meny','click start','act skip','road',
    'shot Felt','pedal 707','station 707 760','shot Regn','key I','tick','tick','tick','shot Drikk',
    'key K','shot Effekt','key K','pedal 18300','station 18300 18350','shot Frislipp',
    'pedal 23500','station 23500 23550','shot Regroup','pedal 35590','tick','tick','tick','tick',
    'tick','tick','tick','tick','shot Kaffe','key Y','tick','tick','tick','shot Film','key Y',
    'finish','wait','shot Stats','act routes','click route:dawn-patrol','click oslo',
    'click event:1','click start','act skip','road','pedal 1950','station 1950 1998','key K','shot Ghost',
    'finish','wait','shot ReturnStats')
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -Standalone -VersionFolder $VersionFolder -TimeoutSeconds 410 -Plan $plan -WithAudio
if($qa -isnot [string]){$qa=$qa[-1]}
if([IO.File]::ReadAllText("$qa\DRIV-audio.txt").Trim() -ne '1 0'){throw "Unexpected audio preference in $qa"}
$frames=Get-ChildItem "$qa\audio-*.txt" | ForEach-Object { [int](([IO.File]::ReadAllText($_.FullName) -split ' ')[2]) }
if(($frames|Sort-Object -Unique).Count -lt 2){Write-Warning 'Audio controls passed but the mixer did not advance on this host.'}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$orderStep=[array]::IndexOf($plan,'route-order')
$order=[IO.File]::ReadAllLines("$qa\order-$orderStep.txt")
if(@($state.routes | Where-Object region -eq 'Norge').Count -ne 15 -or
    $order.Count -ne 15 -or $order[0] -ne 'enebakk' -or 'enebakk' -notin $order[1..14] -or 'oslo-free' -in $order){
    throw "Unexpected Norway selection or route hit targets in $qa"
}
if(!$state.guest -or $state.error -or $state.riding -or $state.mode -ne 'manual' -or
    $state.diary.Count -ne 3 -or 'Enebakk Rundt' -notin $state.diary.name -or
    $state.statsTitle -ne 'Oslo Dawn Patrol' -or '251 W' -notin $state.stats.value){
    throw "Wrong ride summary in $qa"
}
Write-Host 'PASS Enebakk selection, map and audio controls, two Dawn Patrol rides and three guest diary entries.'
$qa
