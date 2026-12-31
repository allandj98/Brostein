<#
.SYNOPSIS
Tester landemerkene i Tryvann fra den aktive startfilen, eller kontrollerer en tidligere kjøring uten å starte spillet.
.DESCRIPTION
Nye opptak bruker Invoke-TryvannCapture.ps1 med 52 låste posisjoner, 350 W, 90 kg, 1920 x 1080 og egen gjesteprofil.
Gressbanen er stasjon 0,000 km og toppen 6,012 km. På returen er stasjonen 12,024 km minus testverdien.
S6130 er dermed ved stasjon 5,894 km nedover. Testverdiene er interne spillmeter. Faktisk hjulavstand kan avvike.
S6390 og S9230 er ved henholdsvis 5,634 og 2,794 km nedover. Etter vendingen bruker spillet egen trasé
tilbake gjennom parkeringen. WGS84-posisjon og kurs er beregnet fra den planlagte rutelinjen i spillet
ved interpolasjon. Målingen i km-*.txt er spillets stasjon i meter, uten bekreftet GPS-posisjon.
En godkjent test krever måling innen én meter fra målet, rett rute, gyldige bilder og ryddig avslutning.
.PARAMETER Place
Mappe med DRIV-Unreal.exe. For en egen testinstallasjon kan mappen med Launcher.exe angis i stedet.
.PARAMETER Work
Eksisterende opptaksmappe. Standard er systemets midlertidige mappe. Testen skriver en ny kjøreplan og opptaksmappe her.
.PARAMETER Take
Navn på opptaksmappen. Ny test får unikt navn hvis det utelates. Gamle opptak overskrives aldri.
.PARAMETER CheckExisting
Leser bare den angitte opptaksmappen. Standard er Matched49. Check2 er en egen deltest med 22 bilder,
inkludert fem forskjøvne punkter. Den teller ikke som en full 52-bilders test av landemerkene.
.EXAMPLE
.\Test-TryvannLand.ps1 -Work .\QA -CheckExisting -Take Matched49
.EXAMPLE
.\Test-TryvannLand.ps1 -Work .\QA -CheckExisting -Take Check2
.EXAMPLE
.\Test-TryvannLand.ps1 -Place .\Brostein -Work .\QA -Take NyLandtest
#>
[CmdletBinding()]
param(
    [string]$Place,
    [string]$Work=[IO.Path]::GetTempPath(),
    [ValidatePattern('^[a-zA-Z0-9_-]{1,80}\z')][string]$Take,
    [switch]$CheckExisting,
    [ValidateSet('pairs','top')][string]$Kind='pairs'
)
$ErrorActionPreference='Stop'
$Work=(Resolve-Path -LiteralPath $Work).ProviderPath
$top=@(5500,5590,5730,5800,5865,5910,5960,6005,6020,6130,6250,6390)
$pairs=@(2100,2180,2310,2415,2480,2510,2575,2600,2620,2640,2660,2690,2730,2770,2795,2835,2860,2950,3015,3190,3340,3500,3620,3720,3980,4120,4230,4380,4460,4570,4715,4830,4920,5010,5022,5110,5360)+$top+@(6800,8000,9230)
$partial=@(2180,2575,2630,2765,2858,2950,3170,3340,3500,3700,3980,4120,4230,4380,4460,4715,4830,4920,5022,5110,5360,5590)
if(!$Take){
    if($CheckExisting){$Take=if($Kind -eq 'top'){'Summit3'}else{'Matched49'}}
    else{$Take="Tryvann-$Kind-"+[Guid]::NewGuid().ToString('N').Substring(0,10)}
}
$dir=Join-Path $Work $Take
if(!$CheckExisting){
    if((Test-Path -LiteralPath $dir) -or (Test-Path -LiteralPath "$dir.txt")){throw "Velg nytt opptaksnavn. $Take finnes fra før."}
    if(!$Place){throw 'Oppgi -Place for nytt opptak eller -CheckExisting for et lagret opptak.'}
    $captureMarks=if($Kind -eq 'top'){$top}else{$pairs}
    & "$PSScriptRoot\Invoke-TryvannCapture.ps1" -Work $Work -Place $Place -Take $Take -Marks $captureMarks -MatchCamera:($Kind -eq 'pairs')
}

if(!(Test-Path -LiteralPath $dir -PathType Container)){throw "Finner ikke opptaksmappen $dir"}
$marks=$pairs
$scope='Landemerker'
if($Kind -eq 'top'){$marks=$top;$scope='Topp og retur'}
elseif($CheckExisting -and $Take -eq 'Check2'){$marks=$partial;$scope='Deltest Check2'}

# Referansepunktene er ordnet etter spillets testverdi, med egne koordinater på returen.
$positions=@{}
$coordinates=@"
Meter,Lat,Lon,Kurs
2100,59.959885,10.665883,302.2
2180,59.960203,10.664599,288.3
2310,59.960539,10.665916,63.6
2415,59.961243,10.667088,67.8
2480,59.961276,10.668239,77.4
2510,59.961404,10.668719,50.9
2575,59.961867,10.669433,31.3
2600,59.962060,10.669661,30.4
2620,59.962215,10.669842,30.4
2630,59.962293,10.669932,30.3
2640,59.962371,10.670022,29.5
2660,59.962528,10.670197,28.5
2690,59.962773,10.670427,22.0
2730,59.963108,10.670686,21.1
2765,59.963399,10.670920,24.1
2770,59.963440,10.670957,24.2
2795,59.963644,10.671143,26.1
2835,59.963959,10.671483,29.3
2858,59.964136,10.671693,32.7
2860,59.964151,10.671713,32.8
2950,59.964822,10.672612,34.9
3015,59.965299,10.673284,34.3
3170,59.966631,10.673230,338.0
3190,59.966797,10.673093,335.8
3340,59.968036,10.672155,3.1
3500,59.969386,10.673082,20.8
3620,59.970431,10.673599,3.5
3700,59.971150,10.673584,0.5
3720,59.971329,10.673604,5.2
3980,59.973619,10.674393,358.7
4120,59.974858,10.673987,354.4
4230,59.975701,10.674791,46.8
4380,59.977029,10.674744,4.4
4460,59.977723,10.675097,11.1
4570,59.978544,10.674182,294.4
4715,59.979172,10.672084,346.2
4830,59.980170,10.672271,28.7
4920,59.980873,10.673001,351.0
5010,59.981288,10.671711,276.3
5022,59.981299,10.671496,274.6
5110,59.981366,10.669927,278.5
5360,59.983080,10.668524,4.2
5500,59.984335,10.668702,3.8
5590,59.985143,10.668788,357.6
5730,59.986341,10.668191,359.3
5800,59.986970,10.668187,0.1
5865,59.987555,10.668193,0.8
5910,59.987957,10.668263,11.2
5960,59.988400,10.668411,3.2
6005,59.988772,10.668254,295.1
6020,59.988748,10.667939,227.4
6130,59.987418,10.667696,264.2
6250,59.986748,10.666243,181.9
6390,59.985677,10.668320,128.6
6800,59.981863,10.668254,172.7
8000,59.974011,10.674279,171.6
9230,59.963648,10.671087,206.0
"@
foreach($row in ($coordinates | ConvertFrom-Csv)){$positions[[int]$row.Meter]=$row}

$plan=[IO.File]::ReadAllLines("$dir\plan.txt")
$exitIndex=$plan.Count-2
$last=[IO.File]::ReadAllText("$dir\last.txt").Trim()
$transfer=Get-Content -LiteralPath "$dir\StandaloneQA\Launcher\transfer.tsv" -Tail 1
$log=[IO.File]::ReadAllLines("$dir\control.log")
if($exitIndex -lt 1 -or $plan[$exitIndex] -ne 'click exit' -or $plan[-1] -ne 'hold' -or
   $last -notmatch "^$exitIndex click exit(\s|$)" -or $transfer -notmatch '\texit\t0\t' -or
   $log[-1] -notmatch 'Launcher 0, game 0, ' -or !$log[-1].EndsWith($transfer) -or
   !($log -match ' game \d+ .+\\DrivOslo-Win64-Shipping\.exe$')){
    throw "Mangler bekreftet start og normal avslutning av både startfil og spill i $dir"
}
if((Test-Path -LiteralPath "$dir\missing.txt") -or (Test-Path -LiteralPath "$dir\timeout.txt") -or
   (Get-ChildItem -LiteralPath "$dir\User" -File -Recurse | Where-Object {$_.Name -like 'CrashContext*' -or $_.Extension -eq '.dmp'})){
    throw "Manglende steg, tidsavbrudd eller krasj i $dir"
}
$ride=[array]::IndexOf($plan,'ride-plan')
if($ride -lt 1 -or (($plan -ne 'tick') -join '|') -notlike '*click guest|in|click watts|input 350|click manual|act edit:kg|input 90|click accept|click region:Norge|click route:tryvann|*' -or
   [IO.File]::ReadAllText("$dir\plan-$ride.txt").Trim() -ne 'tryvann|350|0|350|0'){
    throw "Feil rute eller oppsett. Venter Tryvann med 350 W og 90 kg i $dir"
}

Add-Type -AssemblyName System.Drawing
function Test-TryvannFrame([string]$Name){
    $file=Join-Path $dir "$Name.png"
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw "Mangler $file"}
    $frame=[Drawing.Image]::FromFile($file)
    try{
        if($frame.Width -ne 1920 -or $frame.Height -ne 1080 -or $frame.RawFormat.Guid -ne [Drawing.Imaging.ImageFormat]::Png.Guid){throw "Venter PNG i 1920 x 1080 i $file"}
        $colors=@{}
        for($y=60;$y -lt 1080;$y+=120){
            for($x=80;$x -lt 1920;$x+=160){$colors[$frame.GetPixel($x,$y).ToArgb()]=1}
        }
        if($colors.Count -lt 4){throw "Tomt eller ensfarget bilde i $file"}
    }finally{$frame.Dispose()}
}
foreach($name in 'Meny','Start','Pause','Quit'){Test-TryvannFrame $name}

$checks=@(foreach($m in $marks){
    $ix=[array]::IndexOf($plan,"pedal $m")
    $shot=[array]::IndexOf($plan,"shot S$m")
    $km=$ix+1
    $direction='opp'
    $target=$m
    if($m -gt 6012){$target=12024-$m;$direction='ned'}
    if($ix -le $ride -or $shot -le $km -or $plan[$km] -notmatch '^station (\d+) (\d+)$' -or
       $target -lt [int]$Matches[1] -or $target -gt [int]$Matches[2] -or
       [array]::LastIndexOf($plan,'lock50',$ix) -le [array]::LastIndexOf($plan,'free50',$ix) -or
       ($shot -gt $km+1 -and ($plan[($km+1)..($shot-1)] -ne 'tick'))){
        throw "Planen mangler låst stasjonskontroll for S$m i $dir"
    }
    $reading=[IO.File]::ReadAllText("$dir\km-$km.txt").Trim()
    if($reading -notmatch '^tryvann\|(\d+(?:\.\d+)?)\|350$'){throw "Feil rute eller effekt ved S$m i $dir"}
    $measured=[double]::Parse($Matches[1],[Globalization.CultureInfo]::InvariantCulture)
    $errorM=[Math]::Round([Math]::Abs($measured-$target),2)
    if($errorM -gt 1.0){throw "S$m er $errorM meter fra målet i $dir"}
    Test-TryvannFrame "S$m"
    $point=$positions[$m]
    if(!$point){throw "Mangler koordinater for S$m"}
    [pscustomobject]@{Bilde="S$m";Retning=$direction;Stasjon_m=$target;Målt_m=$measured;Avvik_m=$errorM;Lat=$point.Lat;Lon=$point.Lon;Kurs=$point.Kurs}
})
$max=($checks | Measure-Object -Property Avvik_m -Maximum).Maximum
Write-Host "PASS $scope · $($checks.Count) kontrollpunkter · største avvik $max m · 350 W · normal avslutning · $dir"
$checks
