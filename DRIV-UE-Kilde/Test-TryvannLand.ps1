param([Parameter(Mandatory)][string]$Root,[string]$Slot="TryvannLand",[string]$QAParent="C:\workspace\LandTry\Boot")
$ErrorActionPreference='Stop'
$qa=[IO.Directory]::CreateDirectory((Join-Path $QAParent ('Boot-'+[guid]::NewGuid().ToString('N').Substring(0,9)))).FullName
$null=[IO.Directory]::CreateDirectory("$qa\User")
$utf=[Text.UTF8Encoding]::new($false)
[IO.File]::WriteAllText("$qa\qa.local",'1',$utf)
$plan=@('ready','click guest','in','click watts','input 350','click manual','click route:tryvann','route-plan','shot Route','click start','act skip','road','ride-plan','pedal 2180','station 2179 2285','tick','tick','tick','shot Stasjon','pedal 2310','station 2309 2415','tick','tick','tick','shot Restaurant','pedal 2575','station 2574 2680','tick','tick','tick','shot Kollen','pedal 2835','station 2834 2940','tick','tick','tick','shot Kapell','pedal 3015','station 3014 3120','tick','tick','tick','shot Midtstu','pedal 4380','station 4379 4485','tick','tick','tick','shot Frognerseteren','pedal 4715','station 4714 4820','tick','tick','tick','shot Bane','pedal 5110','station 5109 5215','tick','tick','tick','shot Vann','pedal 5730','station 5729 5835','tick','tick','tick','shot Heis','pedal 5865','station 5864 5970','tick','tick','tick','shot Taarn','pedal 6130','station 5789 5896','tick','tick','tick','shot Retur','pedal 6390','station 5529 5636','tick','tick','tick','shot Parkering','pedal 9230','station 2689 2796','tick','tick','tick','shot KollenNed','key SpaceBar','paused','shot Pause','finish','wait','shot Summary')
[IO.File]::WriteAllLines("$qa\plan.txt",$plan,$utf)
$entry=Join-Path $Root 'DRIV-Unreal.exe'
$rel="DRIV-Spill\$Slot\Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe"
$path=(Resolve-Path (Join-Path $Root $rel)).Path
$launcher4=Test-Path "$Root\DRIV-Spill\$Slot\Launcher.exe"
$entryHash=(Get-FileHash -LiteralPath $entry).Hash
if(!$launcher4 -and ![Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($entry)).Contains($rel)){throw 'Launcher moved'}
$h=(Get-FileHash $path).Hash
$extra='-nosound -unattended -NoCrashDialog -RenderOffscreen -DrivHubTest="'+$qa+'" -UserDir="'+$qa+'\User"'
Write-Host "Launcher verification $qa"
$previousHome=$env:DRIV_QA_HOME
if($launcher4){
    $env:DRIV_QA_HOME="$qa\StandaloneQA"
    $extra='--route=tryvann --select=1 '+$extra
}
try{
$proc=Start-Process -FilePath $entry -WorkingDirectory $Root -ArgumentList $extra -WindowStyle Hidden -PassThru
}finally{$env:DRIV_QA_HOME=$previousHome}
$clock=[Diagnostics.Stopwatch]::StartNew()
$matched=$false
while(!$proc.WaitForExit(250) -and $clock.Elapsed.TotalSeconds -lt 350){
    if(!$matched -and (Test-Path "$qa\parent.pid")){
        $child=[IO.File]::ReadAllText("$qa\parent.pid").Trim()
        if($child -match '^\d+$'){
            $p=Get-Process -Id ([int]$child) -ErrorAction SilentlyContinue
            if($p -and $p.Path -eq $path){$matched=$true;Write-Host "PID $child $path"}
        }
    }
}
if(!$proc.HasExited -or $proc.ExitCode -ne 0 -or !$matched -or !(Test-Path "$qa\done.txt")){throw "Incomplete launch in $qa"}
foreach($name in 'Route','Stasjon','Restaurant','Kollen','Kapell','Midtstu','Frognerseteren','Bane','Vann','Heis','Taarn','Retur','Parkering','KollenNed','Pause','Summary'){
    if(!(Test-Path "$qa\$name.png")){throw "Missing $name"}
}
if([IO.File]::ReadAllText("$qa\plan-12.txt").Trim() -ne 'tryvann|350|0|350|0'){throw "Unexpected default setup"}
$expectedCmd=if($launcher4){'DRIV-Unreal.exe'}else{"DRIV-Spill\$Slot"}
if((Get-FileHash $path).Hash -ne $h -or (Get-FileHash -LiteralPath $entry).Hash -ne $entryHash -or
    !(Get-Content "$Root\Start-DRIV.cmd" -Raw).Contains($expectedCmd)){throw "Launcher changed during test"}
Write-Host "PASS $h Tryvann 350 W / ascent, descent, landmarks and entrypoint"
$qa