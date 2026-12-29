[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [string]$VersionFolder='OsloPluss')
$ErrorActionPreference='Stop'
# Isolated guest. Cross the island once and verify that the next lap carries
# the original energy, bike and ride through to one completed diary entry.
$plan=@('ready','click guest','in','click watts','input 251','click manual',
        'click route:dawn-patrol','shot Meny','click photo:1','shot Gallery1',
        'click photo:2','shot Gallery2','click photo:0','click start','act skip','road','shot Start')
foreach($s in @(150,701,1170,2650,3296,5648,7506,10194,11862,14380,15780,15850,18184,19960,
                20135,20810,21700,22520,23085,24282,26379,28310,28884,32780,33512,34700,35446,35515)){
    $plan+=@("pedal $s","station $s $($s+48)","shot M$s")
}
$plan+=@('pedal 35590','station 0 110','shot Runde2','finish','wait','shot Stats')
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -Standalone -VersionFolder $VersionFolder -TimeoutSeconds 410 -Plan $plan
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$course=@($state.routes|Where-Object id -eq 'dawn-patrol')
if($course.Count -ne 1 -or !$course[0].installed -or $course[0].length -ne 35558 -or $course[0].ascent -ne 561 -or
   !$state.guest -or $state.error -or $state.riding -or $state.mode -ne 'manual' -or $state.watts -ne 251 -or
   $state.statsTitle -ne 'Oslo Dawn Patrol' -or $state.statsSummary -notmatch '(Fullf.rt|Completed)$' -or
   $state.statsId -notin $state.diary.id -or $state.diary.Count -ne 1 -or '251 W' -notin $state.stats.value){
   throw "Wrong Dawn Patrol completion or guest record in $qa"
}
Write-Host 'PASS Oslo Dawn Patrol, 251 W, complete loop, second lap, diary and photos.'
$qa
