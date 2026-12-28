[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [string]$VersionFolder='Spoling')
$ErrorActionPreference='Stop'
# Use the playable clock only. No "pedal" jumps or station injections.
# -1 is the X key. Slots 1..7 pass through the HUD hit test.
$plan=@(
    'ready','click guest','in','click watts','input 251','click manual',
    'click route:kopparen','click bikes','click equip:0:1','click routes',
    'click route:kopparen','shot Route','click start','act skip','road',
    'rate 1 0 0','shot Normal','play -1','rate 1 2 0','shot Confirm',
    'play 6','rate 1 0 0','play -1','rate 1 2 0','play -1','rate 2 0 1',
    'play -1','rate 4 0 1','play -1','rate 8 0 1','play -1','rate 16 0 1',
    'play -1','rate 32 0 1','play -1','rate 64 0 1',
    'play -1','rate 1 0 1','play 7','rate 64 0 1',
    'station 4710 5420','shot Gravel','rate 64 0 1',
    'station 9270 9710','shot Summit','rate 64 0 1',
    'station 5800 8400','play 1','rate 1 0 1','shot Return',
    'finish','wait','shot After',
    'click route:kongsveien','click start','act skip','road','rate 1 0 0',
    'play 5','rate 1 16 0','play -1','rate 16 0 1','finish','wait',
    'act region:Solerna Island','click route:solerna-13','click start','act skip','road',
    'rate 1 0 0','play 3','rate 1 4 0','play -1','rate 4 0 1','finish','wait'
)
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -Standalone -VersionFolder $VersionFolder -Plan $plan -TimeoutSeconds 450
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
if($state.error -or !$state.guest -or $state.riding -or $state.diary.Count -or $state.finished -or
    $state.statsId -or $state.records.Count -or $state.xp -notmatch '^0(?:\s*/|$)' -or
    $state.mode -ne 'manual' -or $state.watts -ne 251){
    throw "Unexpected progress or session state after playback. See $qa"
}
$rates=@(Get-ChildItem -LiteralPath $qa -Filter 'rate-*.txt')
if($rates.Count -ne @($plan | Where-Object { $_ -like 'rate *' }).Count){throw "Missing speed observations in $qa"}
foreach($sample in $rates){
    if([IO.File]::ReadAllText($sample.FullName) -notmatch '251[,.]0 W$'){throw "Power changed at $sample"}
}
Write-Host 'PASS Kopparen 1/2/4/8/16/32/64x at 251 W, confirmation and cancel, reset between worlds, no assisted diary or XP.'
$qa
