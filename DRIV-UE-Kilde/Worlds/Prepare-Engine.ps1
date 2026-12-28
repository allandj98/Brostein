[CmdletBinding()]
param(
    [string]$BuildRoot='C:\workspace\DrivUEworlds',
    [string]$Unreal="$env:USERPROFILE\Epic Games\UE_5.9"
)
# Use only when UnrealBuildTool cannot write its Shipping intermediates in the
# installed engine. This is a local compiler workspace, never part of DRIV.
$ErrorActionPreference='Stop'
$source=Join-Path $Unreal 'Engine'
$dest=Join-Path $BuildRoot 'UE'
if(!(Test-Path -LiteralPath "$source\Build\BatchFiles\Build.bat")){throw 'Missing Unreal 5.9 build tools.'}
if(Test-Path -LiteralPath $dest){throw "Choose an empty build workspace. $dest already exists."}
$null=New-Item -ItemType Directory -Path $dest
$skip=@('DerivedDataCache','Extras','Saved','Intermediate\Build\Win64\x64\UnrealEditor')
foreach($config in 'Development','DebugGame'){
    $skip+="Intermediate\Build\Win64\x64\UnrealGame\$config"
    $skip+="Intermediate\Build\Win64\UnrealGame\$config"
}
$exclude=$skip | ForEach-Object { Join-Path $source $_ }
& robocopy.exe $source "$dest\Engine" /E /MT:12 /R:1 /W:1 /XJ /NFL /NDL /NJH /NP /XD @exclude /XF *.pdb "/LOG:$BuildRoot\copy.log"
if($LASTEXITCODE -ge 8){throw "Engine copy failed. See $BuildRoot\copy.log"}
Get-ChildItem -LiteralPath $Unreal -File | Copy-Item -Destination $dest
Write-Output "Build-World.ps1 -BuildEngine $dest"
