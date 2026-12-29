[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [ValidateSet('maridalen','ring3')][string]$Route='maridalen',
      [string]$VersionFolder='OsloPluss')
$ErrorActionPreference='Stop'
# Run every physics tick at fixed power with an isolated guest profile.
$plan=@('ready','click guest','in','click watts','input 251','click manual',
        "click route:$Route",'shot Meny','click start','act skip','road','shot Start')
if($Route -eq 'ring3'){
    $marks=@(760,3150,4774,5310,6120,6210,6350,6400,6460,6488,6500,6512,6518,6526,6590,6680,6750,6914,6924,6932,6940,6954,6966,6980,7150,7340,8740,9790,9940,9980,10238,10276,10293,10330,10344,10354,10362,10374,10570,10900,11012,11584,11596,11606,11616,11628,11640,11654,12600,14192,14203)
    $end=@('pedal 14235','museum-stop','shot Stop')
    $length=14218
    $climb=213
}else{
    $marks=@(20,990,1650,2930,3230,4180,4660,5580,6710,8400,8750,11400,11920,11968,12475,12514,12538,12620,12852,13000,14500,17683,17688)
    $end=@('pedal 17740','station 0 120','shot Runde2')
    $length=17702
    $climb=261
}
foreach($s in $marks){$plan+=@("pedal $s","station $s $($s+45)","shot M$s")}
$plan+=$end+@('finish','wait','shot Stats')
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -Standalone -VersionFolder $VersionFolder -TimeoutSeconds 410 -Plan $plan
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$course=$state.routes|Where-Object id -eq $Route
if($Route -eq 'ring3' -and [IO.File]::ReadAllText("$qa\museum-stop.txt").Trim() -ne '14218.0'){
    throw "Missing stop at Teknisk museum in $qa"
}
if($Route -eq 'ring3'){
    # Detect terrain caps cutting across an otherwise drivable tunnel. A
    # completed ride alone cannot catch a completely obscured chase camera.
    Add-Type -AssemblyName System.Drawing
    foreach($s in $marks){
        if(!(($s -ge 6460 -and $s -le 6980) -or ($s -ge 10293 -and $s -le 11654))){continue}
        $shot=[Drawing.Bitmap]::new("$qa\M$s.png")
        try{
            $green=0
            for($i=0;$i -lt 16;++$i){
                for($j=0;$j -lt 12;++$j){
                    $pixel=$shot.GetPixel([int]($shot.Width*(.31+.025*$i)),[int]($shot.Height*(.36+.03*$j)))
                    if($pixel.G -gt 1.18*$pixel.B -and $pixel.G -gt 1.16*$pixel.R){$green++}
                }
            }
            if($green -gt 130){throw "Tunnel obscured at $s m. See $qa"}
        }finally{$shot.Dispose()}
    }
}
if($state.error -or !$state.guest -or !$course.installed -or $course.length -ne $length -or $course.ascent -ne $climb -or
   $state.mode -ne 'manual' -or $state.watts -ne 251 -or $state.statsTitle -ne $course.title -or
   $state.statsSummary -notmatch '(Fullf.rt|Completed)$' -or $state.statsId -notin $state.diary.id -or '251 W' -notin $state.stats.value){
    throw "Unexpected ride result in $qa"
}
Write-Host "PASS $Route at 251 W, including completion and guest summary."
$qa
