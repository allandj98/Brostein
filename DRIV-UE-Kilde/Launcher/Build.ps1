[CmdletBinding()]
param([Parameter(Mandatory)][string]$Slot,[string]$Media="$PSScriptRoot\Media")
$ErrorActionPreference='Stop'
$compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path $PSScriptRoot '..\Brand\Brostein.ico'
$logo=Join-Path $PSScriptRoot '..\Brand\tempo.png'
$files=@(Get-ChildItem "$PSScriptRoot\*.cs" -File | ForEach-Object FullName)
& $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /r:System.Security.dll /r:System.Net.Http.dll /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$Slot\Launcher.exe" "/win32icon:$icon" "/resource:$logo,Brostein.tempo.png" "$PSScriptRoot\..\Update\Trust.cs" "$PSScriptRoot\..\Cloud\DrivCloud.cs" $files
if($LASTEXITCODE){throw 'Launcher build failed'}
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
