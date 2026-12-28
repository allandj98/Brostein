[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [string]$VersionFolder='TryvannTarn')
$ErrorActionPreference='Stop'
$plan=@('ready','click guest','in','click watts','input 251','click manual',
        'click route:tryvann','shot Meny','click start','act skip','road')
foreach($s in @(5500,5552,5574,5605,5650,5725,5800,5860,5900,5930,5955,5975,5995,6005,6016,6031,6050,6098,6126,6150,6180,6215,6250,6290,6318,6355,6390,6420,6460,6590)){
    $p=if($s -gt 6012){12024-$s-34}else{$s}
    $plan+=@("pedal $s","station $p $($p+54)","shot Top-$s")
}
$plan+=@('finish','wait','shot Stats')
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -Standalone -VersionFolder $VersionFolder -TimeoutSeconds 300 -Plan $plan
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$route=$state.routes|Where-Object id -eq 'tryvann'
if($state.error -or !$state.guest -or !$route.installed -or $route.length -ne 6012 -or $route.ascent -ne 392 -or
   $state.mode -ne 'manual' -or $state.watts -ne 251 -or $state.statsTitle -ne $route.title -or
   $state.statsSummary -notmatch '(Fullf.rt|Completed)$' -or $state.statsId -notin $state.diary.id -or
   '251 W' -notin $state.stats.value){throw "Unexpected tower ride in $qa"}
Write-Host 'PASS Gressbanen to Tryvann tower, guided parking circuit and downhill road'
$qa
