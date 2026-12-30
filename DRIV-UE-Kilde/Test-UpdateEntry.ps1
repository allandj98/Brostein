param([Parameter(Mandatory)][string]$Root,[string]$Slot="Oppdatering2",[string]$QAParent="C:\workspace\U2\Boot")
$ErrorActionPreference='Stop'
$qa=[IO.Directory]::CreateDirectory((Join-Path $QAParent ('Boot-'+[guid]::NewGuid().ToString('N').Substring(0,9)))).FullName
$null=[IO.Directory]::CreateDirectory("$qa\User")
$utf=[Text.UTF8Encoding]::new($false)
[IO.File]::WriteAllText("$qa\qa.local",'1',$utf)
$plan=@('ready','click guest','in','click watts','input 350','click manual','click route:hamar-gasbu','route-plan','shot Route','click start','act skip','road','ride-plan','pedal 9060','station 9059 9250','shot GasbuHUD','key Tab','tick','shot Atlas','key V','key V','tick','shot Minimal','key SpaceBar','paused','shot Pause','finish','wait','shot Summary')
[IO.File]::WriteAllLines("$qa\plan.txt",$plan,$utf)
$entry=Join-Path $Root 'DRIV-Unreal.exe'
$rel="DRIV-Spill\$Slot\Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe"
$path=(Resolve-Path (Join-Path $Root $rel)).Path
if(![Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($entry)).Contains($rel)){throw 'Launcher moved'}
$h=(Get-FileHash $path).Hash
$extra='-nosound -unattended -NoCrashDialog -RenderOffscreen -DrivHubTest="'+$qa+'" -UserDir="'+$qa+'\User"'
Write-Host "Launcher verification $qa"
$proc=Start-Process -FilePath $entry -WorkingDirectory $Root -ArgumentList $extra -WindowStyle Hidden -PassThru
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
foreach($name in 'Route','GasbuHUD','Atlas','Minimal','Pause','Summary'){
    if(!(Test-Path "$qa\$name.png")){throw "Missing $name"}
}
if([IO.File]::ReadAllText("$qa\plan-12.txt").Trim() -ne 'hamar-gasbu|350|0|350|0'){throw "Unexpected default setup"}
if((Get-FileHash $path).Hash -ne $h -or ![Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($entry)).Contains($rel) -or
    !(Get-Content "$Root\Start-DRIV.cmd" -Raw).Contains("DRIV-Spill\$Slot")){throw "Launcher changed during test"}
Write-Host "PASS $h Gåsbu 350W · first interval · launcher verified"
$qa