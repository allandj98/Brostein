[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
 [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder='Oppdatering1')
$ErrorActionPreference='Stop'
$qa=[IO.Directory]::CreateDirectory((Join-Path $Work ('Five-'+[guid]::NewGuid().ToString('N').Substring(0,9)))).FullName
$null=[IO.Directory]::CreateDirectory("$qa\User")
$null=[IO.Directory]::CreateDirectory("$qa\StandaloneQA")
$exe=(Resolve-Path "$Output\DRIV-Spill\$VersionFolder\Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe").Path
$flags='/Engine/Maps/Entry -DrivHub -SaveToUserDir -preferNvidia -windowed -ResX=1440 -ResY=810 -NoScreenMessages -NoSplash -NoAnalytics -NoP4 -NoAssetRegistryCacheRead -nosound -unattended -NoCrashDialog -RenderOffscreen -DrivHubTest="'+$qa+'" -UserDir="'+$qa+'\User"'
$utf=[Text.UTF8Encoding]::new($false)
[IO.File]::WriteAllText("$qa\qa.local",'1',$utf)
$testSecret=[guid]::NewGuid().ToString('N').Substring(0,16)
& "$PSScriptRoot\Service\New-LocalProfile.ps1" -Username RideTests -Kg 90 -Path "$qa\StandaloneQA\local-user.dat" -Password (ConvertTo-SecureString -AsPlainText -Force -String $testSecret)
Write-Host "Five efforts: $qa"
function Invoke-OffscreenPlan([string[]]$Plan,[switch]$Interrupt){
    foreach($file in 'last.txt','done.txt','state.json','timeout.txt','missing.txt','command.json','parent.pid'){
        if(Test-Path -LiteralPath "$qa\$file"){
            Move-Item -LiteralPath "$qa\$file" -Destination "$qa\$file.$([guid]::NewGuid().ToString('N').Substring(0,5)).previous"
        }
    }
    [IO.File]::WriteAllLines("$qa\plan.txt",$Plan,$utf)
    $process=Start-Process -FilePath $exe -ArgumentList $flags -WorkingDirectory (Split-Path $exe) -WindowStyle Hidden -PassThru
    $time=[Diagnostics.Stopwatch]::StartNew()
    $last=''
    try{
        while(!$process.WaitForExit(180)){
            if($time.Elapsed.TotalSeconds -gt 355){throw "Timeout $qa $last"}
            if(!(Test-Path "$qa\last.txt")){continue}
            try{$step=[IO.File]::ReadAllText("$qa\last.txt")}catch{continue}
            if($step -ne $last){Write-Host $step;$last=$step}
            if($Interrupt -and $last -match 'shot BeforeCrash'){
                $key=[IO.File]::ReadAllText("$qa\last-session.txt").Trim()
                if(!$key.StartsWith("$qa\StandaloneQA\") -or !(Test-Path "$key.resume")){throw 'No private resume file'}
                if($process.Id -ne [int][IO.File]::ReadAllText("$qa\parent.pid")){throw 'QA parent mismatch'}
                Start-Sleep -Milliseconds 650
                $process.Kill()
                $process.WaitForExit()
                Start-Sleep -Seconds 3
                if(!(Test-Path "$key.resume") -or (Test-Path "$key.ride")){throw 'No recovery state after simulated crash'}
                return
            }
        }
        if($Interrupt -or $process.ExitCode -ne 0 -or !(Test-Path "$qa\done.txt") -or (Test-Path "$qa\missing.txt")){throw "Failed plan $qa $last"}
        Start-Sleep -Milliseconds 900
    }finally{
        if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
        $process.Dispose()
    }
}
$first=@('ready','click password',("input "+$testSecret),'click keep','click localLogin','in','click watts','input 350','click manual',
    'click route:hamar-gasbu','click favorite','click rival','click rivalmode:4','click rivaldone','click start','act skip','road','ride-plan','pedal 10500','station 10499 10600',
    'shot Effort1','pedal 14820','station 14819 14950','tick','shot Result1','key E','pedal 22490','station 8955 9600',
    'key Up','pedal 9950','station 9949 10100','tick','shot BeforeCrash','hold')
Invoke-OffscreenPlan $first -Interrupt
$again=@('ready','in','shot Recovery','click resume','paused','shot Paused','key SpaceBar','road','pedal 12000','station 11999 12100','shot Effort2','key Escape','paused','shot Confirm','key Escape','key SpaceBar','road')
for($i=2;$i -le 5;$i++){
    $again+=@('pedal 14825','station 14824 14950','tick',"shot Result$i")
    if($i -lt 5){
        $again+=@('key E','pedal 22490','station 8955 9600','key Up','pedal 11500','station 11499 11650',"shot Effort$($i+1)")
        if($i -eq 2){
            $again+=@('key F7','tick','shot PacerOnClimb','key F7','key F7','key F7','key F7','tick','shot PreviousEffort','key F7','tick')
        }
    }
}
$again+=@('finish','wait','shot Diary','click metric:6','shot Curve','click metric:7','shot Zones','click statpage:1','shot Compare')
Invoke-OffscreenPlan $again
$state=Get-Content "$qa\state.json" -Raw -Encoding UTF8 | ConvertFrom-Json
if($state.error -or $state.diaryManual.Count -ne 1 -or $state.diaryTrainer.Count -ne 0 -or $state.laps.Count -ne 5 -or !$state.timedSplits){throw "Incorrect stats in $qa"}
foreach($effort in $state.laps){
    Write-Host "$($effort.name) $($effort.detail) $($effort.delta)"
    if(!$effort.finished){throw 'Partial effort'}
    if($effort.detail -notmatch '^5[,.]85 km'){throw 'Unexpected lane distance'}
}
foreach($n in 2..5){
    $t=([IO.File]::ReadAllText("$qa\ghost-$n.txt")).Split('|')
    if($t[0] -ne '4' -or $t[1] -ne "$n" -or $t[2] -ne '1' -or [int]$t[3] -ne $n-1 -or
       [Math]::Abs([double]$t[8]-[double]$state.laps[0].seconds) -gt .005){throw "Invalid ghost $n $t"}
}
if((Get-ChildItem "$qa\StandaloneQA" -File -Recurse -Filter '*.resume').Count){throw "Stale checkpoint after save"}
if(!(Get-ChildItem "$qa\StandaloneQA" -File -Recurse -Filter '*.pb')){throw "Missing best effort"}
if(!(Get-ChildItem "$qa\StandaloneQA" -File -Recurse -Filter '*.last')){throw "Missing previous effort"}
$third=@('ready','in','click watts','input 350','click manual','click route:hamar-gasbu','click rival','click rivalmode:1','click rivaldone',
    'click start','act skip','road','pedal 10500','station 10499 10600','shot PB','key F7','tick','shot Previous','finish','wait')
Invoke-OffscreenPlan $third
if(!([IO.File]::ReadAllText("$qa\ghost-1.txt")).StartsWith('2|1|')){throw 'Previous ride not available'}
Write-Host "PASS 5 efforts, repeat navigation, recovery, first effort, pause, PB, previous and diary in $qa"
$qa