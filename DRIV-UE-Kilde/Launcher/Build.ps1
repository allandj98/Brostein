[CmdletBinding()]
param([Parameter(Mandatory)][string]$Slot,[string]$Media="$PSScriptRoot\Media")
$ErrorActionPreference='Stop'
$compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path (Split-Path (Split-Path $PSScriptRoot)) 'DRIV-Start\Modell\DRIV.ico'
$files=@(Get-ChildItem "$PSScriptRoot\*.cs" -File | ForEach-Object FullName)
& $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /r:System.Security.dll /r:System.Net.Http.dll /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$Slot\Launcher.exe" "/win32icon:$icon" "$PSScriptRoot\..\Update\Trust.cs" "$PSScriptRoot\..\Cloud\DrivCloud.cs" $files
if($LASTEXITCODE){throw 'Launcher build failed'}
if(Test-Path -LiteralPath $Media){
    foreach($asset in 'Garage.drv','Garage.jpg'){
        $source=(Resolve-Path -LiteralPath (Join-Path $Media $asset)).ProviderPath
        if($source -ne [IO.Path]::GetFullPath((Join-Path $Slot $asset))){
            Copy-Item -LiteralPath $source -Destination $Slot -Force
        }
    }
}
