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
