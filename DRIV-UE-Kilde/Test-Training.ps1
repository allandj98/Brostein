[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
 [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder='Oppdatering2',[ValidateSet('Library','Session','Hills','Modes','Recovery','Full','Kong')][string]$Suite='Session',[int]$Width=1920,[int]$Height=1080)
$ErrorActionPreference='Stop'
$qa=[IO.Directory]::CreateDirectory((Join-Path $Work (($Suite+'-')+[guid]::NewGuid().ToString('N').Substring(0,9)))).FullName
$null=[IO.Directory]::CreateDirectory("$qa\User")
$null=[IO.Directory]::CreateDirectory("$qa\StandaloneQA")
$exe=(Resolve-Path "$Output\DRIV-Spill\$VersionFolder\Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe").Path
$flags='/Engine/Maps/Entry -DrivHub -SaveToUserDir -preferNvidia -windowed -ResX=1440 -ResY=810 -NoScreenMessages -NoSplash -NoAnalytics -NoP4 -NoAssetRegistryCacheRead -nosound -unattended -NoCrashDialog -RenderOffscreen -DrivHubTest="'+$qa+'" -UserDir="'+$qa+'\User"'
$utf=[Text.UTF8Encoding]::new($false)
[IO.File]::WriteAllText("$qa\qa.local",'1',$utf)
$testSecret=[guid]::NewGuid().ToString('N').Substring(0,16)
& "$PSScriptRoot\Service\New-LocalProfile.ps1" -Username RideTests -Kg 90 -Path "$qa\StandaloneQA\local-user.dat" -Password (ConvertTo-SecureString -AsPlainText -Force -String $testSecret)
Write-Host "Training tests: $qa"
$flags=$flags.Replace('1440',"$Width").Replace('810',"$Height")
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
            if($time.Elapsed.TotalSeconds -gt 200){throw "Timeout $qa $last"}
            if(!(Test-Path "$qa\last.txt")){continue}
            try{$step=[IO.File]::ReadAllText("$qa\last.txt")}catch{continue}
            if($step -ne $last){Write-Host $step;$last=$step;$lastChange=$time.Elapsed.TotalSeconds}
            if($time.Elapsed.TotalSeconds-$lastChange -gt $(if($Suite -eq 'Full'){85}else{50}) -and !$Interrupt){throw "No progress: $qa $last"}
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

$login=@('ready','click password',("input "+$testSecret),'click keep','click localLogin','in')
$begin=$login+@('click watts','input 270','click manual','wait','click training')
$ride=@('click wp:use','click route:tryvann','click start','act skip','road')
$finish=@('finish','wait','shot Dagbok')
switch($Suite){
  'Library' {
    Invoke-OffscreenPlan ($login+@('shot Home','click u2control','click ucmode:1','click uctarget','input 315','act ucapply','click ucstep:10','click uctest','click ucsim:12','shot Rulle','click ucdone','click u2profile','shot Rytter','click u2tab:1','shot Soner','click u2tab:2','shot Visning','click training','act wp:five','shot Bibliotek','click wp:edit','shot Bygger','click wp:name','input Min trening','click accept','click wp:save','shot Lagret','click wp:star','shot Favoritt'))
    $plans=Get-ChildItem "$qa\StandaloneQA" -Recurse -Filter workouts-v1.json
    if(!$plans -or ![IO.File]::ReadAllText($plans[0].FullName).Contains('Min trening')){throw 'Custom workout missing'}
    Invoke-OffscreenPlan @('ready','in','click training','act wp:group12','shot Mine','click wp:use','shot Rute')
  }
  'Session' {
    Invoke-OffscreenPlan ($begin+@('act wp:check')+$ride+@('coach 0','shot Drag','key SpaceBar','paused','coach 0','tick','shot Pause','coach 0','key SpaceBar','road','coach 1','shot Hvile','coach 2','key RidePlus','coach 2','key PageUp','coach 2','key RideMinus','coach 2','key F3','shot Intervall','coach 3','coach 4','shot Siste','coach 5','shot Klar','coach 5')+$finish)
    $state=Get-Content "$qa\state.json" -Raw -Encoding utf8 | ConvertFrom-Json
    if(!$state.structured -or $state.progress -notlike '100*' -or $state.diaryTrainer.Count -ne 0 -or $state.diaryManual.Count -ne 1){throw 'Missing structured summary'}
    $entries=@(Get-ChildItem "$qa\coach-*.txt"|Sort-Object LastWriteTime|ForEach-Object {,([IO.File]::ReadAllText($_.FullName).Split('|'))})
    if($entries[1][4] -ne $entries[2][4] -or $entries[1][9] -ne '1' -or $entries[5][6] -ne '215' -or $entries[6][10] -ne '101'){throw "Pause, shift or scaling failed"}
  }
  'Hills' {
    $plan=$begin+@('act wp:hill','shot Bakkeplan','click wp:use','click route:hamar-gasbu','click start','act skip','road','coach 0')
    foreach($i in 1..4){
      $plan+=@('pedal 9800','station 9799 10000',"coach $($i*2-1)","shot Bakke$i",'pedal 14835','station 14834 15100',"coach $($i*2)")
      if($i -lt 4){$plan+=@('pedal 22490','station 8955 9250')}
    }
    $plan+=@('pedal 42000','paused','coach 9','shot Vikingskipet')+$finish
    Invoke-OffscreenPlan $plan
    $state=Get-Content "$qa\state.json" -Raw -Encoding utf8 | ConvertFrom-Json
    if(!$state.structured -or $state.progress -notlike '100*' -or $state.laps.Count -ne 9){throw 'Missing hill laps'}
  }
  'Modes' {
    Invoke-OffscreenPlan ($login+@('click watts','input 280','click manual','click start','act skip','road','coach 0','key W','coach 0','key RidePlus','coach 0','key RideMinus','coach 0','shot Erg','key RideMode','coach 0','key Up','coach 0','shot Sim','key F9','shot Grafikk','key PageDown','shot Kamera','key PageDown','shot Kvalitet','key PageDown','shot Miljo','key PageDown','shot Lyd','key PageDown','key F9','key RidePause','paused','key RideA','road',
    'pedal 2189','station 2188 2250','shot Tryvann','key Tab','tick','shot Stor','key Tab','key H','tick','shot Skogen',
    'key C','key C','tick','tick','tick','shot Drone','key C','tick','tick','tick','shot Siden','key C','tick','tick','tick','shot Bakfra','key C','key C','tick','tick','tick','shot Forfra','key C','tick','tick','tick','shot Film',
    'key C','key C','key H','key F9','key Down','key Right','key Right','key Right','key Right','shot Vaer','key F9','tick','tick','tick','tick','tick','tick','tick','tick','tick','tick','tick','tick','tick','tick','shot Regn')+$finish)
    $values=@(Get-ChildItem "$qa\coach-*.txt"|Sort-Object LastWriteTime|ForEach-Object {,([IO.File]::ReadAllText($_.FullName).Split('|'))})
    if(($values|ForEach-Object {$_[5]}) -join '' -ne '011100' -or $values[2][6] -ne '255' -or $values[3][6] -ne '250'){throw 'Wrong ERG transitions'}
  }
  'Recovery' {
    Invoke-OffscreenPlan ($begin+@('act wp:five')+$ride+@('key End','key Home','key PageUp','key RidePlus','pedal 120','station 119 220','key SpaceBar','paused','coach 1','shot BeforeCrash','hold')) -Interrupt
    Invoke-OffscreenPlan @('ready','in','shot Recovery','click resume','paused','coach 1','shot Resume','key SpaceBar','road','coach 1','shot Videre','finish','wait','shot Dagbok')
    $values=@(Get-ChildItem "$qa\coach-*.txt"|Sort-Object LastWriteTime|ForEach-Object {,([IO.File]::ReadAllText($_.FullName).Split('|'))})
    foreach($v in $values){if($v[0] -ne 'five' -or $v[2] -ne '1' -or $v[6] -ne '429' -or $v[11] -ne '30'){throw ("Lost state "+$v)}}
  }
  'Full' {
    Invoke-OffscreenPlan ($begin+@('act wp:five','click wp:use','act route:enebakk','click start','act skip','road','pedal 13000','coach 1','shot Five','pedal 55000','coach 11','shot Full')+$finish)
    $state=Get-Content "$qa\state.json" -Raw -Encoding utf8 | ConvertFrom-Json
    if(!$state.structured -or $state.progress -notlike '100*' -or $state.laps.Count -ne 11){throw 'Missing 5 x 5 laps'}
  }
  'Kong' {
    Invoke-OffscreenPlan ($begin+@('act wp:check','click wp:use','click route:kongsveien','click start','act skip','road','shot Kongsveien','coach 5')+$finish)
  }
}
Write-Host "PASS $Suite in $qa"
$qa
