[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [string]$VersionFolder='TryvannTarn')
$ErrorActionPreference='Stop'
# Ride from the menu as an isolated guest. Cruise controls, live devices
# and user data stay untouched. Check both the summit and the auto-stop.
$plan=@('ready','click guest','in','click watts','input 251','click manual',
        # Reopen with the eighth Norwegian course selected. All eight must still be clickable.
        'click route:kopparen','act home','act routes','click route:tryvann',
        'click route:kopparen','click route:sorkedalen','shot Meny','click start','act skip','road','shot Start')
foreach($s in @(236,744,818,1556,6655,8826,17884,18364,
                 19195,20510,22010,22852,25450,28408,28520,28750,28828,28872,29010,29100,29220,29380,37136)){
    $p=if($s -gt 28848){57696-$s-30}else{$s}
    $plan+=@("pedal $s","station $p $($p+50)","shot Dal-$s")
}
$plan+=@('pedal 37200','valley-stop','shot Retur','finish','wait','shot Stats')
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -Standalone -VersionFolder $VersionFolder -TimeoutSeconds 300 -Plan $plan
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$route=$state.routes|Where-Object id -eq 'sorkedalen'
$stop=[IO.File]::ReadAllText("$qa\valley-stop.txt").Trim()
if($state.error -or !$state.guest -or !$route.installed -or $route.length -ne 28848 -or $route.ascent -ne 721 -or
   $state.mode -ne 'manual' -or $state.watts -ne 251 -or $state.statsTitle -ne $route.title -or
   $state.statsSummary -notmatch '(Fullf.rt|Completed)$' -or $state.statsId -notin $state.diary.id -or
   '251 W' -notin $state.stats.value -or $stop -ne '20506.0'){
    throw "Unexpected result in $qa (return station $stop)"
}
Write-Host 'PASS 251 W from Bogstad to Tryvann, return to Olaf Bulls vei and guest summary.'
$qa
