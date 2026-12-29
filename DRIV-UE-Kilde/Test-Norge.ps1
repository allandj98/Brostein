[CmdletBinding()]
param(
    [string]$Output=(Split-Path $PSScriptRoot),
    [string]$Work='C:\workspace\DrivNorge\QA',
    [string]$VersionFolder='OsloPluss',
    [switch]$TrackOnly,
    [switch]$Guest
)
# Isolated in-process test. The regular player profile, BLE hardware and diary
# are never used. Station windows also exercise both sides of a lap boundary.
$ErrorActionPreference='Stop'
$login=if($Guest){'click guest'}else{'click login'}
$plan=@(
    'ready',$login,'in','click watts','input 700','click manual',
    'click route:ghettodromen','shot ValleMenu','click start','act skip','road',
    'station 42 69','shot ValleBend','station 210 241','station 4 28',
    'station 85 107','shot ValleLap','station 201 237','station 4 35',
    'shot ValleTime','finish','wait','shot ValleStats'
)
$ids=@('ghettodromen')
if(!$TrackOnly){
    $ids+=@('lysebotn-sirdal','sirdal-lysebotn','lysebotn-opp')
    foreach($id in $ids[1..3]){
        $plan+=@('act routes',"click route:$id","shot Menu-$id",'click start','act skip','road',
                 'station 12 49',"shot Ride-$id",'finish','wait')
    }
}
$result=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -VersionFolder $VersionFolder -Plan $plan
$qa=$result[-1]
if($result -is [string]){$qa=$result}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
if($state.error){throw $state.error}
foreach($id in $ids){
    $route=$state.routes|Where-Object id -eq $id
    if(!$route.installed -or $route.region -ne 'Norge' -or $route.title -notin $state.diary.name){
        throw "Missing route or diary record: $id"
    }
}
if(!$Guest){
    $tour=Get-ChildItem -LiteralPath $qa -Recurse -File -Filter 'ghettodromen_*.tour'|Select-Object -First 1
    if(!$tour){throw 'Missing track diary entry'}
    $columns=[IO.File]::ReadAllText($tour.FullName).Split('|')
    if($columns[1] -ne '2' -or [double]$columns[2] -lt 500 -or [double]$columns[3] -ne 0 -or
        [double]$columns[5] -le 0){throw 'Unexpected track totals'}
    $rows=[IO.File]::ReadAllLines([IO.Path]::ChangeExtension($tour.FullName,'.stream'))
    $points=$rows|ForEach-Object { $f=$_.Split('|');[pscustomobject]@{Time=[double]$f[0];S=[double]$f[1];Speed=[double]$f[7];Grade=[double]$f[9];Lap=[int]$f[10]} }
    if($points.Where({$_.Grade -ne 0}).Count){throw 'Banking leaked into the grade'}
    foreach($lap in 0,1){
        $last=$points.Where({$_.Lap -eq $lap})[-1]
        $next=$points.Where({$_.Lap -eq $lap+1})[0]
        if(!$last -or !$next -or [Math]::Abs($last.S-250*($lap+1)) -gt 0.001 -or
            $next.S -le $last.S -or $next.Speed -lt $last.Speed*.97){throw "Lap $lap was interrupted"}
    }
    Write-Host "PASS 2 x 250 m, zero gradient, continuous speed, fastest lap $($columns[5]) s"
}
Write-Host "PASS $($ids.Count) rides under Norge"
$qa
