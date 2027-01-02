[CmdletBinding()]
param([Parameter(Mandatory)][string]$Slot,[string]$Media="$PSScriptRoot\Media")
$ErrorActionPreference='Stop'
$compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path $PSScriptRoot '..\Brand\Brostein.ico'
$logo=Join-Path $PSScriptRoot '..\Brand\tempo.png'
$files=@(Get-ChildItem "$PSScriptRoot\*.cs" -File | ForEach-Object FullName)
# MacRide/Standalone/library.py uses the same road-bike reference run as
# the Unreal planner. Embed only distance and time, never a developer path.
$plans=@{}
$road=Join-Path $PSScriptRoot '..\Hub\HubPlanData.inl'
$network=Join-Path $PSScriptRoot '..\..\DRIV-Beta\Route\Network49\network47.json'
if((Test-Path -LiteralPath $road) -and (Test-Path -LiteralPath $network)){
    $source=[IO.File]::ReadAllText($road)
    $mass=[array]::IndexOf(([regex]::Match($source,'RiderSamples\[\]=\{([^}]+)').Groups[1].Value.Split(',')),'90')
    $power=[array]::IndexOf(([regex]::Match($source,'PowerSamples\[\]=\{([^}]+)').Groups[1].Value.Split(',')),'220')
    if($mass -lt 0 -or $power -lt 0){throw 'Missing road-bike reference samples.'}
    foreach($row in [regex]::Matches($source,'(?m)^\{TEXT\("([^"]+)"\),(\d+),\d+,\d+,\d+,false,(\{.+\})\},')){
        $bikes=$row.Groups[3].Value.Replace('{','[').Replace('}',']') | ConvertFrom-Json
        $plans.Add($row.Groups[1].Value,@([int]$row.Groups[2].Value,[int]$bikes[0][$mass][$power]))
    }
    foreach($route in ([IO.File]::ReadAllText($network)|ConvertFrom-Json)){
        $plans.Add($route.id,@((2*($route.rows-1)),[int]$route.seconds220))
    }
    if($plans.Count -lt 67 -or ($plans.Values|Where-Object {$_[0] -lt 1 -or $_[1] -lt 1 -or $_[1] -gt 604800})){throw 'Invalid ride planner reference data.'}
}elseif(Test-Path -LiteralPath "$Slot\catalog.json"){throw 'Release builds require both route planning files.'}
$reference=Join-Path $Slot ('planner-'+[guid]::NewGuid().ToString('N')+'.json')
try{
    [IO.File]::WriteAllText($reference,($plans|ConvertTo-Json -Compress))
    & $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /r:System.Security.dll /r:System.Net.Http.dll /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$Slot\Launcher.exe" "/win32icon:$icon" "/resource:$logo,Brostein.tempo.png" "/resource:$reference,Brostein.plan.json" "$PSScriptRoot\..\Update\Trust.cs" "$PSScriptRoot\..\Cloud\DrivCloud.cs" $files
    if($LASTEXITCODE){throw 'Launcher build failed'}
}finally{[IO.File]::Delete($reference)}
if(Test-Path -LiteralPath $Media){
    foreach($asset in 'Garage.drv','Garage.jpg'){
        if($asset -eq 'Garage.drv' -and !(Test-Path -LiteralPath "$Media\Garage.drv") -and (Test-Path -LiteralPath "$Media\Garage.drv.part01")){
            $movie=[IO.MemoryStream]::new()
            try{
                foreach($i in 1..8){
                    $bytes=[IO.File]::ReadAllBytes(("{0}\Garage.drv.part{1:00}" -f $Media,$i))
                    $movie.Write($bytes,0,$bytes.Length)
                }
                $movie.Position=0
                if((Get-FileHash -InputStream $movie -Algorithm SHA256).Hash -ne 'EC9E52E47F9D5F10F4A3033F9DA1800E713CC1C2B64187F541314D58A1057841'){throw 'Check the eight garage movie files'}
                [IO.File]::WriteAllBytes("$Slot\Garage.drv",$movie.ToArray())
            }finally{$movie.Dispose()}
            continue
        }
        $source=(Resolve-Path -LiteralPath (Join-Path $Media $asset)).ProviderPath
        if($source -ne [IO.Path]::GetFullPath((Join-Path $Slot $asset))){
            Copy-Item -LiteralPath $source -Destination $Slot -Force
        }
    }
}
$rides=Join-Path $Slot 'Worlds\DRIV-Beta\DrivOslo\Content\Rides'
if(Test-Path -LiteralPath $rides){
    Copy-Item -LiteralPath "$PSScriptRoot\..\Brand\Tempo.bgra" -Destination $rides -Force
    $null=[IO.Directory]::CreateDirectory("$rides\RoutePhotos")
    Copy-Item -Path "$PSScriptRoot\..\RoutePhotos\*.jpg" -Destination "$rides\RoutePhotos" -Force
}
