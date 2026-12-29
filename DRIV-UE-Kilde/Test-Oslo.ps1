[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$Work,
    [ValidateSet('oslo-3-kings','oslo-spesial')][string[]]$Route=@('oslo-3-kings','oslo-spesial'),
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder,
    [switch]$SkipGallery
)
$ErrorActionPreference='Stop'

# Each plan starts with an isolated guest. Test-Single renders at 1440 x 810.
# Use -SkipGallery only for the first capture pass before the JPEGs exist.
foreach($id in $Route){
    if(!$SkipGallery){
        $folder=Join-Path $Output 'DRIV-Spill'
        if($VersionFolder){$folder=Join-Path $folder $VersionFolder}
        $photos=Join-Path $folder 'Worlds\DRIV-Beta\DrivOslo\Content\Rides\RoutePhotos'
        foreach($index in 1,2){
            if(!(Test-Path -LiteralPath "$photos\$id-$index.jpg" -PathType Leaf)){throw "Missing screenshot $id-$index"}
        }
    }
    if($id -eq 'oslo-3-kings'){
        $title='Oslo 3 kings'
        $length=36074
        $ascent=940
        $stop=14868
        $target=57300
        $outbound=@(175,1240,2580,4932,7350,10865,10956,11220,17118,17245,
                    22300,23772,26985,28010,28204,29304,31542,33200,34850,35750)
        $return=@(36900,40480,44315,48350,54880,57185)
    }else{
        $title='Oslo spesial'
        $length=56096
        $ascent=1407
        $stop=54792
        $target=57400
        $outbound=@(80,1895,2660,3455,3590,5535,6260,7186,7555,7882,10600,
                    15095,16665,16742,21250,21342,25795,29240,33646,40165,
                    40300,42752,46160,46260,52410,54780,55700)
        $return=@(56680,57302)
    }
    $plan=@('ready','click guest','in','click watts','input 251','click manual',
            "click route:$id",'shot Meny')
    if(!$SkipGallery){
        $plan+=@('click photo:1','shot Photo1','click photo:2','shot Photo2','click photo:0')
    }
    $plan+=@('click start','act skip','road','shot Start')
    foreach($s in $outbound){
        $plan+=@("pedal $s","station $s $($s+45)","shot M$s")
    }

    # DrivLobby counts both legs, while RideFrame reports the current station.
    # Crossing the line immediately reverses the station counter. Give the
    # unpaused rider a little room for normal frames between QA actions.
    $plan+=@("pedal $($length-62)","station $($length-62) $($length-18)",'shot Approach',
             "pedal $length","station $($length-24) $length",'shot Finish',
             "pedal $($length+65)","station $($length-110) $($length-65)",'shot Return')
    foreach($s in $return){
        $station=2*$length-$s
        $plan+=@("pedal $s","station $($station-45) $station","shot M$s")
    }
    # On reaching Ankerveien, the game pauses. A station check would wait
    # for an unpaused ride, so use the explicit stop assertion instead.
    $plan+=@("pedal $target",'oslo-stop','shot Stop','finish','wait','shot Stats')

    $options=@{Output=$Output;Work=$Work;Standalone=$true;TimeoutSeconds=410;Plan=$plan}
    if($VersionFolder){$options.VersionFolder=$VersionFolder}
    $qa=& "$PSScriptRoot\Test-Single.ps1" @options
    if($qa -isnot [string]){$qa=$qa[-1]}
    $position=[IO.File]::ReadAllText("$qa\oslo-stop.txt").Trim()
    if($position -ne "$stop.0"){throw "Wrong stop for $id in $qa. Expected $stop m, got $position m."}
    $state=[IO.File]::ReadAllText("$qa\state.json") | ConvertFrom-Json
    $course=@($state.routes | Where-Object id -eq $id)
    if($course.Count -ne 1 -or !$course[0].installed -or $course[0].title -ne $title -or
       $course[0].length -ne $length -or $course[0].ascent -ne $ascent){
        throw "Unexpected course details for $id in $qa."
    }
    if($state.error -or !$state.guest -or $state.riding -or $state.mode -ne 'manual' -or
       $state.watts -ne 251 -or $state.statsTitle -ne $title -or
       $state.statsSummary -notmatch '(Fullf.rt|Completed)$' -or !$state.statsId -or
       $state.statsId -notin $state.diary.id -or '251 W' -notin $state.stats.value){
        throw "Unexpected guest summary for $id in $qa."
    }
    Write-Host "PASS $title at 251 W, finish at $length m, return to station $stop m and guest summary."
    $qa
}
