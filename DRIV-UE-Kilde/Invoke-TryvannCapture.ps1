# Launch only when explicitly requested. All captures and guest data live under a fresh directory.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Place,
    [Parameter(Mandatory)][string]$Work,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]{1,80}\z')][string]$Take,
    [Parameter(Mandatory)][int[]]$Marks,
    [switch]$MatchCamera
)
$ErrorActionPreference='Stop'
if($Take -match '^(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])$'){throw 'Invalid capture name'}
$Place=(Get-Item -LiteralPath $Place -ErrorAction Stop).FullName
$Work=(Get-Item -LiteralPath $Work -ErrorAction Stop).FullName
if(![IO.Directory]::Exists($Place) -or ![IO.Directory]::Exists($Work)){throw 'Use existing filesystem directories'}
if(Get-Process -Name DrivOslo-Win64-Shipping,DRIV-Unreal -ErrorAction SilentlyContinue){throw 'Game already running'}
$slot=$Place
$exe=Join-Path $Place 'Launcher.exe'
if(Test-Path -LiteralPath "$Place\DRIV-Unreal.exe" -PathType Leaf){
    $exe=Join-Path $Place 'DRIV-Unreal.exe'
    $active=Get-Content -LiteralPath "$Place\DRIV-Spill\active-u4.json" -Raw | ConvertFrom-Json
    if($active.pending -or $active.slot -notmatch '^U4-[0-9a-f]{32}\z'){throw 'Invalid or pending active slot'}
    $slot="$Place\DRIV-Spill\$($active.slot)"
}
$game=Join-Path $slot 'Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe'
if(![IO.File]::Exists($game) -or ![IO.File]::Exists($exe)){throw 'Missing launcher or game'}
$hash=(Get-FileHash -LiteralPath $game -Algorithm SHA256).Hash
if([IO.File]::Exists("$slot\.release")){
    $release=Get-Content -LiteralPath "$slot\.release" -Raw | ConvertFrom-Json
    $entry=@($release.files | Where-Object path -eq 'Worlds/DRIV-Beta/DrivOslo/Binaries/Win64/DrivOslo-Win64-Shipping.exe')
    if($entry.Count -ne 1 -or $entry[0].sha256 -ne $hash){throw 'Executable differs from release manifest'}
}
$qa=(New-Item -Path $Work -Name $Take -ItemType Directory -ErrorAction Stop).FullName
$null=[IO.Directory]::CreateDirectory("$qa\User\Saved")
$null=[IO.Directory]::CreateDirectory("$qa\Temp")
$plan=@('ready','click guest','in','click watts','input 350','click manual','tick','tick','act edit:kg','tick','input 90','tick','click accept','tick','click region:Norge','click route:tryvann','route-plan','shot Meny','click start','act skip','road','ride-plan','shot Start','key H','tick','lock50')
foreach($m in $Marks){
    $j=if($m -gt 6012){12024-$m-88}else{$m-1}
    $plan+=@("pedal $m","station $j $($j+96)",'tick','tick','tick',"shot S$m")
}
$plan+=@('free50','key H','tick','key SpaceBar','paused','shot Pause','key SpaceBar','road','finish','wait','act routes','route-plan','click quit','shot Quit','click exit','hold')
[IO.File]::WriteAllLines("$qa\plan.txt",[string[]]$plan,[Text.UTF8Encoding]::new($false))
$view=@(3,0,-1,0,0,100,0,0,1,0,3,0,0,0,3,100,3,0,3,3,3,3,3,3,3,0,0,85,84,60,75,62,70,72,80,0)
[IO.File]::WriteAllLines("$qa\User\Saved\DRIV-Visning-v3.ini",[string[]]$view,[Text.UTF8Encoding]::new($false))
if($MatchCamera){[IO.File]::WriteAllText("$qa\match-camera.txt",'0490')}
$flags="--route=tryvann --select=1 -RenderOffscreen -DrivHubTest=""$qa"" -UserDir=""$qa\User"" -nosound -unattended -NoCrashDialog -ResX=1920 -ResY=1080"
$vars=@{
    DRIV_QA_HOME="$qa\StandaloneQA";TEMP="$qa\Temp";TMP="$qa\Temp"
    DRIV_UPDATE_CHANNEL='beta';DRIV_UPDATE_FEED='http://127.0.0.1:1'
    DRIV_QA_LIVE='0';DRIV_FEED=$null;DRIV_5A_ROUTE=$null
    BROSTEIN_QA_MATCH49=([int]$MatchCamera.IsPresent).ToString()
    DRIV_READY_FILE=$null;DRIV_BAD_GAME_FILE=$null
    DRIV_RELEASE_VERSION=([Diagnostics.FileVersionInfo]::GetVersionInfo("$slot\Launcher.exe")).FileVersion
}
if($vars.DRIV_RELEASE_VERSION -notmatch '^\d+\.\d+\.\d+\.\d+$'){throw 'Missing launcher version'}
function Set-CaptureVariable($Name,$Value){
    # Passing PowerShell $null to a string parameter can leave an empty variable.
    if($null -eq $Value){[Environment]::SetEnvironmentVariable($Name,[NullString]::Value,'Process')}
    else{[Environment]::SetEnvironmentVariable($Name,$Value,'Process')}
}
$save=@{}
try{
    foreach($key in $vars.Keys){
        $save[$key]=[Environment]::GetEnvironmentVariable($key,'Process')
        Set-CaptureVariable $key $vars[$key]
    }
    $p=Start-Process -FilePath $exe -WorkingDirectory $Place -ArgumentList $flags -PassThru -WindowStyle Hidden
}finally{
    foreach($key in $save.Keys){Set-CaptureVariable $key $save[$key]}
}
$clock=[Diagnostics.Stopwatch]::StartNew()
$last='';$ue=$null;$sp=0
function Add-TestLog($message){
 $msg=('{0:N1} {1}' -f $clock.Elapsed.TotalSeconds,$message)
 Add-Content -LiteralPath "$qa\control.log" -Value $msg
}
while(!$p.WaitForExit(400)){
 if($clock.Elapsed.TotalSeconds -gt 2450){throw "Timeout $qa"}
 if(!$ue -and [IO.File]::Exists("$qa\parent.pid")){
   $num=[IO.File]::ReadAllText("$qa\parent.pid").Trim()
   if($num -match '^\d+$'){
    $child=Get-Process -Id ([int]$num) -ErrorAction SilentlyContinue
    if($child -and $child.Path -eq $game -and $child.StartTime -ge $p.StartTime){$ue=$child;$null=$ue.Handle; Add-TestLog "game $($ue.Id) $($ue.Path)"}
   }
 }
 if([IO.File]::Exists("$qa\last.txt")){
   try{$step=[IO.File]::ReadAllText("$qa\last.txt")}catch{continue}
   if($step -ne $last){$last=$step;Add-TestLog $last}
 }
 if($clock.Elapsed.TotalSeconds -gt $sp){
    $sp=$clock.Elapsed.TotalSeconds+8
    if($ue -and !$ue.HasExited){
       $ue.Refresh();Add-TestLog ("CPU={0:n1} WS={1:n0}M Threads={2}" -f $ue.CPU,($ue.WorkingSet64/1MB),$ue.Threads.Count)
    }else{Add-TestLog "waiting on launcher"}
 }
}
if(!$ue){throw "No matching game process. Launcher exit $($p.ExitCode). Check $qa\StandaloneQA\Launcher."}
if(!$ue.WaitForExit(3000)){throw 'Game still open'}
if((Get-FileHash -LiteralPath $game -Algorithm SHA256).Hash -ne $hash){throw "Executable changed during capture"}
$trace="$qa\StandaloneQA\Launcher\transfer.tsv"
$tail=Get-Content -LiteralPath $trace -Tail 1
Add-TestLog "Launcher $($p.ExitCode), game $($ue.ExitCode), $tail"
