[CmdletBinding()]
param(
    [ValidateSet('DRIV-Beta','DRIV-Kongsveien','Solara')][string]$World='DRIV-Beta',
    [string]$BuildRoot='C:\workspace\DrivOnlineQA',
    [string]$Unreal="$env:USERPROFILE\Epic Games\UE_5.9",
    [switch]$CookOnly,[switch]$SkipCook,[switch]$SkipBuild
)
$ErrorActionPreference='Stop'
$src=Join-Path (Split-Path $PSScriptRoot) $World
$work=Join-Path $BuildRoot $World
$stage=Join-Path $work 'Project'
$engine=Join-Path $Unreal 'Engine'
$uat=Join-Path $engine 'Build\BatchFiles\RunUAT.bat'
if (!(Test-Path $uat)) { throw 'Unreal 5.9 RunUAT.bat mangler' }
if ($stage -eq $src) { throw 'Bruk separat byggemappe' }
foreach ($d in @('Temp','User','Logs','Project','Cache','Archive')) {
    $null=New-Item -ItemType Directory -Force -Path (Join-Path $work $d)
}
foreach($d in @('Config','Source','Content','Binaries\Win64')){
    & robocopy.exe (Join-Path $src $d) (Join-Path $stage $d) /E /R:1 /W:1 /XJ /NFL /NDL /NJH /NJS /NP /XD Developers Python /XF *.pdb
    if($LASTEXITCODE -ge 8){ throw "Kopiering feilet for $d" }
}
Copy-Item -LiteralPath "$src\DrivOslo.uproject" -Destination $stage -Force
$ini=Join-Path $stage 'Config\DefaultGame.ini'
$more = @('','[/Script/UnrealEd.ProjectPackagingSettings]','bIncludeDebugFiles=False','bCompressed=True','bUseZenStore=False')
if(Test-Path "$stage\Content\DrivNature"){ $more+='+DirectoriesToAlwaysStageAsUFS=(Path="DrivNature")' }
foreach ($tree in @('Foliage','Rocks','Terrain')){
    if(Test-Path "$stage\Content\Stylized_PBR_Nature\$tree\Assets"){ $more+="+DirectoriesToAlwaysCook=(Path=""/Game/Stylized_PBR_Nature/$tree/Assets"")" }
}
Add-Content -LiteralPath $ini -Value $more -Encoding ascii
$env:TEMP=$env:TMP="$work\Temp"
$ddc="$BuildRoot\SharedCache"; if(Test-Path "$BuildRoot\DRIV-Beta\Cache"){$ddc="$BuildRoot\DRIV-Beta\Cache"}
$env:UBA_ROOT="$work\Temp\Uba"
$env:uebp_LogFolder="$work\Logs"
$env:uebp_FinalLogFolder="$work\Logs"
$env:uebp_EngineSavedFolder="$work\User\Automation"
$env:DOTNET_CLI_HOME="$work\User"
$env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
$env:UE_SDKS_ROOT=''
$flags=@('BuildCookRun',"-project=$stage\DrivOslo.uproject",'-nocompileuat','-noturnkeyvariables','-nop4','-unattended','-utf8output','-platform=Win64','-clientconfig=Shipping','-skipbuildeditor','-map=/Engine/Maps/Entry','-NoXGE','-NoUBA','-UbtArgs=-NoUBA -NoUBALocal -MaxParallelActions=2 -WaitMutex','-nodebuginfo')
if ($SkipCook) { $flags+='-skipcook' } else { $flags+='-cook' }
if (!$CookOnly -and !$SkipBuild) { $flags+='-build' }
if ($CookOnly) { $flags+='-skipstage' } else { $flags+=@('-stage','-pak','-compressed','-archive',"-archivedirectory=$work\Archive") }
$flags+="-AdditionalCookerOptions=-UserDir=$work\User -DDC=(InstalledEnginePak,Local) -NoZenAutoLaunch -LocalDataCachePath=$ddc -NoShaderWorkerTrace -NoRemoteShaderCompile -NoAssetRegistryCacheRead -ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75 -ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=12"
& $uat @flags
if ($LASTEXITCODE) { throw "Unreal BuildCookRun stoppet ($LASTEXITCODE)" }


