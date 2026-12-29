[CmdletBinding()]
param(
    [string]$Output='C:\workspace\DrivUEHub\Portable',
    [string]$Work='C:\workspace\DrivUEHub',
    [string[]]$Plan=@(),
    [hashtable]$ExpectedBikes=@{},
    [ValidateRange(1,3600)][int]$TimeoutSeconds=230,
    [switch]$NoShots,
    [switch]$WithAudio,
    [switch]$Standalone,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder
)
$ErrorActionPreference='Stop'
$base=Join-Path $Output 'DRIV-Spill'
if($VersionFolder){$base=Join-Path $base $VersionFolder}
$exe=Join-Path $base 'Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe'
$exe=(Get-Item -LiteralPath $exe).FullName
$defaultPlan=!$Plan.Count
if($defaultPlan){
    $Plan=@(
        'ready',$(if($Standalone){'click guest'}else{'click login'}),'in','click watts','input 251','click manual',
        'click route:tryvann','click start','road','shot Ride','finish','wait','shot Stats',
        'act routes','click route:kongsveien','click start','act skip','road','shot Kongsveien','finish','wait',
        'act routes','click route:oslo-3-kings','click start','act skip',
        'road','shot Oslo3Kings','finish','wait','shot Oslo3KingsStats'
    )
}
$Plan=@($Plan -split '\r?\n' | Where-Object {$_ -and !($NoShots -and $_.StartsWith('shot '))})
if(!$Plan.Count){throw 'The QA plan contains no steps.'}
$qa=Join-Path $Work ('Single-'+[guid]::NewGuid().ToString('N').Substring(0,10))
$qa=[IO.Directory]::CreateDirectory($qa).FullName
$user=[IO.Directory]::CreateDirectory((Join-Path $qa 'User')).FullName
$utf=[Text.UTF8Encoding]::new($false)
[IO.File]::WriteAllText("$qa\qa.local",'1',$utf)
[IO.File]::WriteAllLines("$qa\plan.txt",$Plan,$utf)
$flags='/Engine/Maps/Entry -DrivHub -SaveToUserDir -preferNvidia -windowed -ResX=1440 -ResY=810 -NoScreenMessages -NoSplash -NoAnalytics -NoP4 -NoAssetRegistryCacheRead'
$flags+=' -nosound -unattended -NoCrashDialog -RenderOffscreen -DrivHubTest="'+$qa+'" -UserDir="'+$user+'"'

if($WithAudio){$flags=$flags.Replace(' -nosound ',' -AudioMixer ')}

function Read-DrivSnapshot {
    # Keep the service free to replace the current snapshot while we read it.
    $stream=[IO.File]::Open("$qa\state.json",'Open','Read',([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
    try{
        $reader=[IO.StreamReader]::new($stream,$utf)
        try{return ($reader.ReadToEnd() | ConvertFrom-Json)}finally{$reader.Dispose()}
    }finally{$stream.Dispose()}
}
function Write-DrivDiagnostics {
    Write-Host "QA files: $qa"
    Get-ChildItem -LiteralPath $qa -File | Where-Object {
        $_.Extension -in '.txt','.log' -and $_.Name -ne 'plan.txt'
    } | ForEach-Object {
        Write-Host "--- $($_.Name)"
        Get-Content -LiteralPath $_.FullName -Encoding UTF8 -Tail 25 | Write-Host
    }
    if(Test-Path -LiteralPath "$qa\state.json"){
        try{
            Read-DrivSnapshot | Select-Object ready,login,mode,watts,route,world,riding,playing,gamePid,finished,statsId,message,error |
                ConvertTo-Json -Compress | Write-Host
        }catch{Write-Host "Could not read service state: $_"}
    }
    Get-ChildItem -LiteralPath $user -File -Recurse -Filter '*.log' | Select-Object -Last 2 | ForEach-Object {
        Write-Host "--- $($_.FullName)"
        Get-Content -LiteralPath $_.FullName -Tail 25 | Write-Host
    }
}

$proc=$null
$seen=@{}
$lastStamp=0
Write-Host "Isolated offscreen test: $qa"
try{
    $proc=Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -ArgumentList $flags -WindowStyle Hidden -PassThru
    $clock=[Diagnostics.Stopwatch]::StartNew()
    while(!$proc.WaitForExit(120)){
        if($clock.Elapsed.TotalSeconds -gt $TimeoutSeconds){throw "Timeout after $TimeoutSeconds seconds."}
        if(Test-Path -LiteralPath "$qa\service-error.txt"){throw 'The QA service failed to start.'}
        if(!$defaultPlan -and !$ExpectedBikes.Count){continue}
        # On Windows the file can briefly be delete-pending during replacement.
        # Only skip the transient read. The final assertions still require a valid state.
        try{
            if(![IO.File]::Exists("$qa\state.json")){continue}
            $stamp=[IO.File]::GetLastWriteTimeUtc("$qa\state.json").Ticks
            if($stamp -eq $lastStamp){continue}
            $state=Read-DrivSnapshot
        }catch [IO.IOException]{continue}
        catch [UnauthorizedAccessException]{continue}
        $lastStamp=$stamp
        if($state.error){throw $state.error}
        if($state.riding){
            if($state.gamePid -ne $proc.Id){throw "Route $($state.route) started in a different process ($($state.gamePid))."}
            if($state.mode -ne 'manual' -or $state.watts -ne 251){throw 'Expected 251 W manual mode.'}
            if($ExpectedBikes.Count){
                $bike=$ExpectedBikes[$state.route]
                if(!$bike){throw "Unexpected route $($state.route)"}
                $parts=$state.rideArgs -split ' '
                if($parts -notcontains "-KitBike=$($bike.id)" -or $parts -notcontains "-DrivBikeKg=$($bike.kg)" -or
                   $parts -notcontains "-DrivAero=$($bike.drag)" -or ($parts -contains '-DrivGravel') -ne $bike.gravel){
                    throw "Unexpected equipment for $($state.route)"
                }
            }
            if(!$seen.ContainsKey($state.route)){
                $seen[$state.route]=$state.world
                Write-Host "Started $($state.route) in $($state.world), PID $($proc.Id)"
            }
        }
    }
    if($proc.ExitCode -ne 0){throw "Unreal exited with code $($proc.ExitCode)."}
    foreach($file in 'timeout.txt','missing.txt','service-error.txt','actions.log'){
        if(Test-Path -LiteralPath "$qa\$file"){throw "QA reported $file"}
    }
    if(!(Test-Path -LiteralPath "$qa\done.txt") -or [IO.File]::ReadAllText("$qa\done.txt").Trim() -ne [string]$Plan.Count){
        throw 'Unreal exited without completing every step.'
    }
    if([IO.File]::ReadAllText("$qa\parent.pid").Trim() -ne [string]$proc.Id){throw 'Unexpected parent PID.'}
    foreach($step in $Plan){
        if($step.StartsWith('shot ')){
            $image=Join-Path $qa ([IO.Path]::GetFileName($step.Substring(5))+'.png')
            if(!(Test-Path -LiteralPath $image) -or (Get-Item -LiteralPath $image).Length -lt 100){throw "Missing image $image"}
        }
    }
    foreach($key in $ExpectedBikes.Keys){
        if(!$seen.ContainsKey($key)){throw "Ride not observed for $key"}
    }
    if($defaultPlan){
        $state=Read-DrivSnapshot
        if($state.error -or $state.riding -or !$state.login){throw 'Did not return to the signed-in hub.'}
        $expected=@{'tryvann'='DRIV-Beta';'kongsveien'='DRIV-Kongsveien';'oslo-3-kings'='DRIV-Beta'}
        foreach($route in $expected.Keys){
            if($seen[$route] -ne $expected[$route]){throw "Did not observe $route in $($expected[$route])."}
            $title=($state.routes | Where-Object id -eq $route).title
            if(!$title -or $title -notin $state.diary.name){throw "No saved ride for $route."}
        }
        if(!$state.statsId -or !$state.stats.Count -or $state.diary.Count -ne 3){throw 'Expected three saved rides and the final ride statistics.'}
    }
    Write-Host "PASS $($Plan.Count) steps in PID $($proc.Id), $([int]$clock.Elapsed.TotalSeconds) s"
    $qa
}catch{
    Write-DrivDiagnostics
    throw
}finally{
    if($proc){
        if(!$proc.HasExited){$proc.Kill();$null=$proc.WaitForExit(5000)}
        $proc.Dispose()
    }
}
