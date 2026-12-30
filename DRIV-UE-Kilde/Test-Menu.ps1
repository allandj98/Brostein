[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$Work,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder
)
$ErrorActionPreference='Stop'
# Exercise the actual hit areas with a disposable guest. No physical trainer,
# login credentials, global user settings or production directory are used.
$plan=@(
    'ready','click guest','in','shot Home','click watts','input 251','click manual',
    'click route:hamar-gasbu','click favorite','shot Gasbu','route-plan',
    'click filter:favorites','route-order','click map','shot Map','click back',
    'click planwatts','input 400','click accept','route-plan',
    'act profile:kg:140','route-plan',
    'click rival','shot Ghost','click rivalmode:3','click rivalwatts','input 350','click accept',
    'click rivaldone','route-plan','click start','act skip','road','ride-plan','shot Pacer','finish','wait',
    'act routes','click filter:recent','route-order','shot Recent',
    'click region:Spania','click route:torrox-competa','shot Spain',
    'click bikes','click equip:0:1','click home','click watts','input 402','click manual',
    'click home','shot Quick','click quickstart','road','ride-plan','finish','wait'
)
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -VersionFolder $VersionFolder -Standalone -Plan $plan -TimeoutSeconds 300
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
if(!$state.guest -or $state.error -or $state.riding -or $state.diaryManual.Count -ne 2 -or $state.diaryTrainer.Count){
    throw "Expected two manual rides in an isolated guest diary in $qa"
}
$courses=@($state.routes | Where-Object {-not $_.comingSoon})
foreach($course in $courses){
    if($course.routeMap.Count -lt 2 -or $course.profile.Count -lt 2){throw "Missing map or elevation data for $($course.id)"}
    if($course.id -ne 'ghettodromen' -and @($course.routeMap | ForEach-Object {$_ -join ','} | Sort-Object -Unique).Count -lt 2){
        throw "Empty route map for $($course.id)"
    }
}
$menus=@()
for($i=0;$i -lt $plan.Count;$i++){
    switch($plan[$i]){
        'route-order' {
            $rows=[IO.File]::ReadAllLines("$qa\order-$i.txt")
            if(($rows -join '|') -ne 'hamar-gasbu|hamar-gasbu'){throw "Filter step $i returned wrong order in $qa"}
        }
        'ride-plan' {
            $argsUsed=[IO.File]::ReadAllText("$qa\plan-$i.txt")
            if($argsUsed -ne 'hamar-gasbu|251|5|350|0'){throw "Wrong ride setup at step $i in $qa - $argsUsed"}
        }
        'route-plan' {
            $menus+=,[IO.File]::ReadAllText("$qa\menu-$i.txt").Split('|')
        }
    }
}
if($menus[0][1] -ne '251' -or $menus[0][3] -ne '0' -or $menus[1][1] -ne '400' -or
   $menus[0][2] -eq $menus[1][2] -or $menus[1][2] -eq $menus[2][2] -or $menus[3][3] -ne '5'){
    throw "Time estimates did not respond to watts/weight or Ghost selection failed in $qa"
}
Write-Host "PASS $($courses.Count) route maps and profiles, favorites, history, 251 W, 350 W ghost and quick start."
$qa
