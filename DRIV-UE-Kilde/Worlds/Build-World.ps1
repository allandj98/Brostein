[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('DRIV-Beta','DRIV-Kongsveien','Solara')][string]$World,
    [string]$BuildRoot='C:\workspace\DrivUEworlds',
    [string]$Unreal="$env:USERPROFILE\Epic Games\UE_5.9",
    [string]$BuildEngine,
    [ValidateSet('All','Cook','Compile','Package')][string]$Phase='All',
    [int]$Jobs=4
)
# Use a new BuildRoot on each clean build. The cooker reads the installed engine,
# whereas Win64 Shipping needs an engine with writable Intermediate directories.
$ErrorActionPreference='Stop'
if(!$BuildEngine){$BuildEngine=$Unreal}
$srcRoot=Split-Path (Split-Path $PSScriptRoot)
$uat=Join-Path $srcRoot 'Online\Bygg-Verden.ps1'
$w=Join-Path $BuildRoot $World
$proj="$w\Project\DrivOslo.uproject"
if($Phase -in 'Cook','All'){
    & $uat -World $World -BuildRoot $BuildRoot -Unreal $Unreal -CookOnly
}
if($Phase -in 'Compile','All'){
    if(!(Test-Path -LiteralPath $proj)){throw 'Stage the world using -Phase Cook before compiling.'}
    # Cooperate with a parallel build agent on the same workspace, even if
    # Windows has isolated the named mutex of its UnrealBuildTool process.
    $log="$w\Logs\Shipping.txt"
    $deadline=(Get-Date).AddMinutes(15)
    while(Test-Path -LiteralPath $log){
        try{
            $stream=[IO.File]::Open($log,'Open','Read','None')
            $stream.Dispose()
            break
        }catch [IO.IOException]{
            if((Get-Date) -gt $deadline){throw "Build log still busy: $log"}
            Start-Sleep -Seconds 3
        }
    }
    $env:TEMP=$env:TMP="$w\Temp"
    $env:UBA_ROOT="$w\Temp\Uba"
    $env:DOTNET_CLI_HOME="$w\User"
    $env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
    & "$BuildEngine\Engine\Build\BatchFiles\Build.bat" DrivOslo Win64 Shipping "-Project=$proj" -NoUBA -NoUBALocal "-MaxParallelActions=$Jobs" -WaitMutex -NoXGE "-Log=$w\Logs\Shipping.txt"
    if($LASTEXITCODE){throw "Win64 Shipping failed $LASTEXITCODE"}
}
if($Phase -in 'Package','All'){
    if(!(Test-Path "$w\Project\Binaries\Win64\DrivOslo-Win64-Shipping.target")){throw "Missing Shipping target in $w"}
    if(!(Test-Path "$w\Project\Saved\Cooked\Windows\DrivOslo\Content\DrivMaterials\M_DrivAllan.uasset")){throw 'Missing cooked rider material.'}
    # The packaging helper recopies source. Reject concurrent edits since cooking.
    foreach($d in 'Source','Content\DrivData','Content\DrivMaterials'){
        $folder=Join-Path "$srcRoot\$World" $d
        foreach($file in Get-ChildItem -LiteralPath $folder -Recurse -File){
            $dest="$w\Project\$d"+$file.FullName.Substring($folder.Length)
            if((Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath $dest).Hash){
                throw "Source changed while building $($file.FullName). Recook and rebuild."
            }
        }
    }
    & $uat -World $World -BuildRoot $BuildRoot -Unreal $BuildEngine -SkipCook -SkipBuild
    $out="$w\Archive\Windows"
    & "$PSScriptRoot\Test-World.ps1" -BuildRoot $BuildRoot -World $World -Folder $out
    $dest=Join-Path $BuildRoot "Ready\$World"
    if(Test-Path $dest){throw "Already published to $dest, use a new BuildRoot."}
    $null=New-Item -ItemType Directory -Path (Split-Path $dest) -Force
    Copy-Item -LiteralPath $out -Destination $dest -Recurse -Exclude '*.pdb','Manifest_*.txt'
    if(!(Test-Path "$dest\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe")){throw "No Shipping executable in $dest"}
    Write-Output "READY $dest"
}
