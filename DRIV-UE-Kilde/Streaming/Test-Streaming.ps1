[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$Work,
    [ValidateSet('Normal','Warm','Spain','Broken','Slow','Offline','Full','Tangen','Competa','GranVuelta')][string]$Scenario='Normal',
    [ValidateRange(1024,65535)][int]$Port=48704,
    [string]$HomePath='',
    [string]$Python='',
    [string]$FeedPath='',
    [string]$Control='',
    [string]$HttpLog='',
    [int]$TimeoutSeconds=390,
    [string]$Entry='DRIV-Unreal.exe'
)
# Use feed_server.py on loopback with --control WORK/feed-control.txt --log WORK/feed-log.jsonl.
# Never run against a player's active install. Warm and Offline use the last
# successful Gasbu cache from this Work directory, with a fresh guest each time.
$ErrorActionPreference='Stop'
$work=[IO.Directory]::CreateDirectory($Work).FullName
$root=(Resolve-Path -LiteralPath $Output).Path
$exe=(Get-Item -LiteralPath (Join-Path $root $Entry)).FullName
$qa=[IO.Directory]::CreateDirectory((Join-Path $work ("Stream-$Scenario-"+[guid]::NewGuid().ToString('N').Substring(0,9)))).FullName
$utf=[Text.UTF8Encoding]::new($false)
$null=[IO.Directory]::CreateDirectory("$qa\User")
[IO.File]::WriteAllText("$qa\qa.local",'1',$utf)
$lastHome="$work\stream-home.txt"
$again=$Scenario -in 'Warm','Offline'
if(!$HomePath -and $again){$HomePath=[IO.File]::ReadAllText($lastHome).Trim()}
if(!$HomePath){$HomePath="$qa\StandaloneQA"}
$HomePath=[IO.Directory]::CreateDirectory($HomePath).FullName
if(!$HomePath.StartsWith($work+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Use a disposable home under Work'}
if(!$FeedPath){$FeedPath="$work\Feed"}
if(!$Control){$Control="$work\feed-control.txt"}
if(!$HttpLog){$HttpLog="$work\feed-log.jsonl"}
function Set-FeedMode([string]$Value){[IO.File]::WriteAllText($Control,$Value,$utf)}
$routes=@{Spain='torrox-frigiliana';Competa='torrox-competa';GranVuelta='torrox-gran-vuelta';Tangen='hamar-tangen'}
$route=if($routes.ContainsKey($Scenario)){$routes[$Scenario]}else{'hamar-gasbu'}
$span=if($route.StartsWith('torrox-')){2560}else{2048}
$isStream=$Scenario -notin 'Full','Offline'
$plan=@('ready','click guest','in','click watts','input 251','click manual')
if($route.StartsWith('torrox-')){$plan+='act region:Spania'}
$plan+=@("act route:$route",'route-plan','shot Route','click start','act skip','road','ride-plan','tick','tick','shot Start')
function Add-Station([int]$Station,[string]$Image=''){
    "pedal $Station"
    "station $($Station-1) $($Station+145)"
    'tick'
    'tick'
    if($Image){"shot $Image"}
}
# The QA driver advances 3600 physics steps at 60 Hz per rendered frame.
# Stop every ~2 km so the asynchronous pipeline sees each part of the course.
if($Scenario -eq 'Normal'){
    foreach($d in 1620,3380,5300,7240,9130,11260,13300){$plan+=@(Add-Station $d "Streaming-$d")}
    $plan+=@('key SpaceBar','paused','shot Pause','key SpaceBar','road')
    $plan+=@(Add-Station 14600)
    $plan+=@('key E','tick','shot Repeat')
    foreach($d in 16100,18240,20200,21900){$plan+=@(Add-Station $d "Descent-$d")}
    $plan+=@('pedal 22492','station 8956 9600','tick','shot ClimbAgain')
    foreach($d in 10300,14500,18100,21500,23300,25700,27900,30000,32000){$plan+=@(Add-Station $d)}
    $plan+=@('shot Return','pedal 33000','paused','tick','shot Vikingskipet')
}elseif($Scenario -eq 'Spain'){
    foreach($d in 1830,3800,5900,8000,10200,12300,14400,16500,18620,21100,23500,25900,28100,30300){
        $plan+=@(Add-Station $d "Coast-$d")
    }
    $plan+=@('pedal 30718','station 0 300','shot NextLap')
}elseif($Scenario -eq 'Broken'){
    $plan+=@(Add-Station 3300 'NoNetwork')
    $plan+=@('key SpaceBar','paused','shot PausedOffline','key SpaceBar','road')
    $plan+=@('tick')*18
    $plan+=@(Add-Station 3870 'Reconnected')
}elseif($Scenario -eq 'Slow'){
    $plan+=@('tick')*14
    $plan+=@(Add-Station 1800 'Slow')
    $plan+=@('tick')*10
    $plan+=@(Add-Station 3400 'LowBandwidth')
}else{
    $plan+=@(Add-Station 1350)
    $plan+=@(Add-Station 3690 $Scenario)
    if($Scenario -eq 'Offline'){
        foreach($d in 7050,9700,14600,18900,22400,27600,31000){$plan+=@(Add-Station $d)}
        $plan+=@('pedal 33000','paused','tick','shot OfflineFinish')
    }
}
$plan+=@('finish','wait','shot Diary')
[IO.File]::WriteAllLines("$qa\plan.txt",[string[]]$plan,$utf)
$progress="$HomePath\Launcher\progress.tsv"
$reported="$progress.log"
$trace="$HomePath\Launcher\transfer.tsv"
foreach($f in $progress,$reported,$trace){
    if(Test-Path -LiteralPath $f){Move-Item -LiteralPath $f -Destination (Join-Path $qa ('previous-'+[IO.Path]::GetFileName($f)))}
}
$flags="--route=$route "
if($isStream){$flags+='--stream '}
if($Scenario -eq 'Full'){$flags+='--offline '}
$flags+='-RenderOffscreen -DrivHubTest="'+$qa+'" -UserDir="'+$qa+'\User" -nosound -unattended -NoCrashDialog -windowed -ResX=1440 -ResY=810'
$oldHome=$env:DRIV_QA_HOME
$oldFeed=$env:DRIV_FEED
$env:DRIV_QA_HOME=$HomePath
$env:DRIV_FEED="http://127.0.0.1:$Port/"
$started=[DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
$peak=0L
$first=0L
$moving=0L
$last=''
$proc=$null
$game=$null
$server=$null
$switched=$false
$clock=[Diagnostics.Stopwatch]::StartNew()
Write-Host "Testing $Scenario / $route / $qa"
try {
    Set-FeedMode $(if($Scenario -eq 'Offline'){'off'}else{'on'})
    if($Python -and $Scenario -ne 'Offline'){
        $serverArgs='"'+$PSScriptRoot+'\feed_server.py" "'+$FeedPath+'" --port '+$Port+' --control "'+$Control+'" --log "'+$HttpLog+'"'
        $server=Start-Process -FilePath $Python -ArgumentList $serverArgs -WindowStyle Hidden -PassThru -RedirectStandardError "$qa\server-error.txt"
        Start-Sleep -Milliseconds 600
        if($server.HasExited){throw "Feed failed to start in $qa"}
    }
    $proc=Start-Process -FilePath $exe -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -PassThru
    while(!$proc.WaitForExit(90)){
        if($clock.Elapsed.TotalSeconds -gt $TimeoutSeconds){throw "Timeout in $qa, last action $last"}
        if(!$game -and (Test-Path -LiteralPath "$qa\parent.pid")){
            $idText=[IO.File]::ReadAllText("$qa\parent.pid").Trim()
            if($idText -match '^\d+$'){
                $candidate=Get-Process -Id ([int]$idText) -ErrorAction SilentlyContinue
                if($candidate -and $candidate.Path -like '*\DrivOslo-Win64-Shipping.exe' -and
                    $candidate.Path.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){
                    $game=$candidate
                    $data=Join-Path (Split-Path (Split-Path (Split-Path $game.Path))) 'Content\Rides\Norge\DrivData'
                    $old=if($span -eq 2048){@("$route.bin")}else{@("$route-places.bin","$route-green.bin")}
                    foreach($name in $old){if(Test-Path -LiteralPath "$data\$name"){throw "Complete fallback file present: $name"}}
                    if(!(Test-Path -LiteralPath "$data\$route.000.dhd")){throw "Missing initial detail in $data"}
                    Write-Host "Verified shipping binary $($game.Path)"
                }
            }
        }
        if($game -and !$game.HasExited){
            $game.Refresh()
            $peak=[Math]::Max($peak,[long]$game.WorkingSet64)
        }
        if(!$first -and (Get-ChildItem -LiteralPath $qa -Filter 'ride-*.txt' -File)){
            $first=[DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
        }
        if(!$moving -and [IO.File]::Exists($progress)){
            try{
                $fields=[IO.File]::ReadAllText($progress).Trim() -split "`t"
                if($fields.Length -eq 5 -and $fields[4] -eq '1'){
                    $moving=([DateTimeOffset][IO.File]::GetLastWriteTimeUtc($progress)).ToUnixTimeMilliseconds()
                }
            }catch [IO.IOException]{}
        }
        if(![IO.File]::Exists("$qa\last.txt")){continue}
        try{$step=[IO.File]::ReadAllText("$qa\last.txt")}catch [IO.IOException]{continue}
        if($step -eq $last){continue}
        $last=$step
        if($last -match 'shot |click start| road| wait'){Write-Host ("{0,6:N1}s  {1}" -f $clock.Elapsed.TotalSeconds,$last)}
        if(!$switched -and $last -match 'click start' -and $Scenario -in 'Broken','Slow'){
            Set-FeedMode $(if($Scenario -eq 'Broken'){'off'}else{'524288'})
            $switched=$true
        }
        if($Scenario -eq 'Broken' -and $last -match 'shot PausedOffline'){Set-FeedMode 'on'}
    }
    if($proc.ExitCode -ne 0 -or !(Test-Path -LiteralPath "$qa\done.txt") -or (Test-Path -LiteralPath "$qa\missing.txt")){
        $extra=if(Test-Path "$qa\missing.txt"){[IO.File]::ReadAllText("$qa\missing.txt")}else{''}
        throw "Launcher exit $($proc.ExitCode), last action $last, missing $extra in $qa"
    }
} finally {
    if($game -and !$game.HasExited -and $clock.Elapsed.TotalSeconds -gt $TimeoutSeconds){$game.Kill();$game.WaitForExit()}
    if($proc -and !$proc.HasExited -and $clock.Elapsed.TotalSeconds -gt $TimeoutSeconds){$proc.Kill();$proc.WaitForExit()}
    if($server -and !$server.HasExited){$server.Kill();$server.WaitForExit()}
    Set-FeedMode 'on'
    $env:DRIV_QA_HOME=$oldHome
    $env:DRIV_FEED=$oldFeed
}
$ended=[DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
if(Test-Path -LiteralPath $trace){
    Copy-Item -LiteralPath $trace -Destination "$qa\transfer.tsv"
    $traceLines=Get-Content -LiteralPath $trace -Encoding UTF8
    $exitReport=@($traceLines | Where-Object {$_ -match '^\d+\s+exit\s+'})
    if($exitReport.Count){
        $fields=$exitReport[-1] -split "`t"
        $peak=[Math]::Max($peak,[long]$fields[3])
        if(!$moving -and [long]$fields[5] -gt 0){$moving=$started+[long]$fields[5]}
    }
}
if(!$game -or !$first -or !$peak){throw "Unable to verify shipping process or ride in $qa"}
$state=[IO.File]::ReadAllText("$qa\state.json") | ConvertFrom-Json
if(!$state.guest -or $state.riding -or $state.error -or $state.mode -ne 'manual' -or $state.watts -ne 251 -or !$state.diaryManual -or $state.diaryTrainer){throw "Unexpected diary or rider state in $qa"}
if(!(Test-Path -LiteralPath "$qa\Diary.png")){throw "Missing diary screenshot in $qa"}
if($Scenario -eq 'Normal' -and ($state.laps.Count -lt 2 -or !(Test-Path "$qa\ClimbAgain.png"))){throw "Repeat not completed in $qa"}
$events=@()
if(Test-Path $HttpLog){
    $events=@(Get-Content $HttpLog -Encoding UTF8 | ForEach-Object {$_ | ConvertFrom-Json} |
        Where-Object { $_.start -ge $started -and $_.start -le $ended -and $_.method -eq 'GET' })
    [IO.File]::WriteAllText("$qa\http.json",(ConvertTo-Json -InputObject $events -Compress),$utf)
}
$payloads=@($events|Where-Object {$_.name -match '^[0-9a-f]{64}$' -and $_.sent -gt 0})
$before=@($payloads|Where-Object {!$moving -or $_.start -lt $moving})
$after=@($payloads|Where-Object {$moving -and $_.start -ge $moving})
$results=[ordered]@{
    scenario=$Scenario;route=$route;home=$HomePath;secondsTo3m=[math]::Round(($first-$started)/1000.0,2)
    peakWorkingSetMB=[math]::Round($peak/1MB,1);requests=$payloads.Count
    beforeBytes=[long]($before | Measure-Object sent -Sum).Sum;afterBytes=[long]($after | Measure-Object sent -Sum).Sum
    afterRequests=$after.Count;diary=$state.diaryManual.Count;laps=$state.laps.Count
}
if($isStream){
    if(!$moving -or !(Test-Path -LiteralPath $reported)){throw "No Unreal stream reports in $qa"}
    Copy-Item -LiteralPath $reported -Destination "$qa\render.tsv"
    $records=Get-Content -LiteralPath $reported -Encoding UTF8
    $mesh=@($records|Where-Object {$_ -match "^mesh\s+$route\s+\d+\s+\d+\s+detail$"})
    $base=@($records|Where-Object {$_ -match "^mesh\s+$route\s+\d+\s+\d+\s+base$"})
    $late=@($mesh|Where-Object {[int]($_ -split "`t")[2] -ge 16})
    $results.detailMeshes=$mesh.Count
    $results.fallbackMeshes=$base.Count
    $results.loadedGroups=@($records|Where-Object {$_ -match '^loaded\s'}).Count
    $results.detailAfterStart=$late.Count
    $measure=@($records|Where-Object {$_ -match "^frames\s+$route\s+\d+\s+1\s+"} | ForEach-Object {
        $r=$_ -split "`t"
        [pscustomobject]@{frames=[int]$r[4];total=[double]$r[5];worst=[double]$r[6];slow=[int]$r[7]}
    })
    $results.frames=[int]($measure | Measure-Object frames -Sum).Sum
    $results.firstMotionSeconds=[math]::Round(($moving-$started)/1000.0,3)
    $results.totalFrameMs=[double]($measure | Measure-Object total -Sum).Sum
    $results.maxMs=[double]($measure | Measure-Object worst -Maximum).Maximum
    $results.over50ms=[int]($measure | Measure-Object slow -Sum).Sum
}
$summary=$results | ConvertTo-Json
[IO.File]::WriteAllText("$qa\result.json",$summary,$utf)
Write-Host $summary
if($Scenario -in 'Warm','Offline' -and $payloads){throw "Unexpected cache miss in $qa"}
if($isStream -and !$late.Count){throw "Unreal never rendered remote detail beyond the start group in $qa"}
if($isStream -and !$again -and !$after.Count){throw "No HTTP payload after first movement in $qa"}
if($Scenario -eq 'Broken' -and (!$base.Count -or !($events|Where-Object status -eq 503))){throw "Outage not reproduced in $qa"}
if($Scenario -eq 'Slow' -and !($events|Where-Object mode -eq '524288')){throw "No throttled transfer in $qa"}
if($Scenario -in 'Normal','Full'){[IO.File]::WriteAllText($lastHome,$HomePath,$utf)}
Write-Host "PASS $Scenario $qa"
$qa
