[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder='OsloPluss',
      [switch]$SkipGallery,[switch]$NoShots)
$ErrorActionPreference='Stop'
$length=83484

# Exercise the same controls as the player. A jump resets the current leg
# and pauses the bike. Check each destination before restarting at zero.
$plan=@('ready','click guest','in','click watts','input 251','click manual',
        'click route:enebakk','shot Meny')
if(!$SkipGallery){
    $plan+=@('click photo:1','shot Gallery1','click photo:2','shot Gallery2','click photo:0')
}
$plan+=@('click start','act skip','road','race 0','shot Solo',
         'pedal 115','station 115 160','pedal 0','key G','tick','race 0','key F','tick','race 0','key L','tick','race 0','shot Alene',
         'key J','tick','shot TiKm','key SpaceBar',"station $($length-10035) $($length-10008)",
         'key T','tick','shot Finale','key SpaceBar',"station $($length-300) $($length-275)",
         'key SpaceBar','tick','key R','tick','key SpaceBar','road','station 3 45','race 0')

# Follow the full course in a single ride. QA advances the physics at
# fixed watts without using fast-forward, which would suppress saving.
# Village signs, a signed turn, sheep, feed tents, cattle, horses,
# Enebakk, the climb at Durud and the final approach to Skullerud.
$marks=@(2408,5865,22148,24391,28261,30723,35049,43283,46598,48392,62028,81818)
$marks+=@(70000,60000,50000,40000,30000,20000,10000,5000,3000,2000,1000,500,300,200,100,50,0) |
    ForEach-Object {$length-$_-29}
foreach($s in ($marks | Sort-Object -Unique)){
    $plan+=@("pedal $s","station $s $($s+25)","shot M$s")
}
$plan+=@("pedal $($length+20)",'enebakk-stop','race 0','shot Maal','finish','wait','shot Stats')
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -Standalone -VersionFolder $VersionFolder -TimeoutSeconds 410 -Plan $plan -NoShots:$NoShots
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$course=@($state.routes|Where-Object id -eq 'enebakk')
if([IO.File]::ReadAllText("$qa\enebakk-stop.txt").Trim() -ne "$length.0"){
    throw "Missing automatic stop at Skullerud ($length m) in $qa"
}
if($course.Count -ne 1 -or !$course[0].installed -or $course[0].length -ne $length -or $course[0].ascent -ne 833 -or
   !$state.guest -or $state.error -or $state.riding -or $state.mode -ne 'manual' -or $state.watts -ne 251 -or
   $state.statsTitle -ne 'Enebakk Rundt' -or $state.statsSummary -notmatch '(Fullf.rt|Completed)$' -or
   $state.statsId -notin $state.diary.id -or $state.diary.Count -ne 1 -or '251 W' -notin $state.stats.value){
    throw "Wrong Enebakk completion or guest record in $qa"
}
Write-Host "PASS Enebakk Rundt, solo after G/F/L, no ghost, 10 km and 300 m jumps, $length m, finish and diary."
$qa
