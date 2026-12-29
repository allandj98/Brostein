[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Source,
    [Parameter(Mandatory)][string]$Output,
    [string]$WorkRoot='C:\workspace\DrivBetaInstaller',
    [version]$Version='0.2.3.0'
)
$ErrorActionPreference='Stop'
if($Version.Revision -lt 0 -or $Version -le [version]'0.0.0.0'){throw 'Expected a positive four-part version.'}
$root=(Resolve-Path -LiteralPath $Source).ProviderPath.TrimEnd('\')
$dest=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$work=Join-Path ($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($WorkRoot)) ([guid]::NewGuid().ToString('N').Substring(0,10))
if(Test-Path -LiteralPath $dest){throw 'Output must be a new folder.'}
foreach($dir in $dest,$work){
    if(($dir+'\').StartsWith(($root+'\'),[StringComparison]::OrdinalIgnoreCase)){throw 'Output and work must be outside Source.'}
}
$base=if(Test-Path -LiteralPath "$root\DRIV-Spill\OsloPluss"){'DRIV-Spill\OsloPluss'}elseif(Test-Path -LiteralPath "$root\DRIV-Spill\Byliv"){'DRIV-Spill\Byliv'}else{'DRIV-Spill\Direkte'}
$assets="$root\$base"
$hub="$base\Worlds\DRIV-Beta\DrivOslo"
$required=@(
    'DRIV-Unreal.exe',"$base\Service\Service.exe","$base\Service\Utstyr.csv",
    "$hub\Binaries\Win64\DrivOslo-Win64-Shipping.exe","$hub\Content\Paks\DrivOslo-Windows.pak",
    "$hub\Content\Paks\DrivOslo-Windows.ucas","$hub\Content\Paks\DrivOslo-Windows.utoc",
    "$hub\Content\Rides\DRIV-Kongsveien\DrivData\kongsveien.csv",
    "$hub\Content\Rides\Norge\DrivData\oslo-3-kings.csv",
    "$hub\Content\Rides\Norge\DrivData\oslo-spesial.csv",
    "$hub\Content\Rides\RoutePhotos\oslo-3-kings-1.jpg",
    "$hub\Content\Rides\RoutePhotos\oslo-spesial-2.jpg"
)
if($base -eq 'DRIV-Spill\OsloPluss'){
    foreach($name in 'enebakk.csv','enebakk-scene.csv','enebakk-roadside.csv','enebakk-stops.csv','oslo-places.csv','tryvann-lots.csv'){
        if(!(Test-Path -LiteralPath "$root\$base\Worlds\DRIV-Beta\DrivOslo\Content\Rides\Norge\DrivData\$name")){throw "Missing route $name"}
    }
}
if($base -in 'DRIV-Spill\Byliv','DRIV-Spill\OsloPluss'){
    foreach($name in 'Oslo.wav','oslo-free.csv','oslo-free-scene.csv','oslo-free-nodes.csv','oslo-free-edges.csv'){
        $required+="$hub\Content\Rides\Norge\DrivData\$name"
    }
}
if(Test-Path -LiteralPath "$assets\Service\node.exe"){$required+="$base\Service\NODE-LICENSE.txt"}
foreach($file in $required){if(!(Test-Path -LiteralPath "$root\$file" -PathType Leaf)){throw "Missing $file"}}
function Get-DrivPayload([string]$Folder){
    foreach($entry in (Get-ChildItem -LiteralPath $Folder -Force)){
        if($entry.Attributes -band [IO.FileAttributes]::ReparsePoint -and $entry.LinkType){throw "Links cannot be included: $entry"}
        if($entry.PSIsContainer){
            if($entry.Name -in 'Logs','Saved','Kontoer','QAData','Innlogging','Profil','Dagbok','Intermediate'){throw "Unexpected data folder: $entry"}
            Get-DrivPayload $entry.FullName
        }else{
            if(!$entry.Length -or $entry.Extension -notin '.exe','.dll','.bgra','.bin','.drv','.ini','.txt','.csv','.tsv','.json','.mjs','.cur','.pcm','.jpg','.wav','.pak','.ucas','.utoc' -or
               $entry.Name -in 'state.json','command.json','parent.pid','pending.txt','ports.txt','qa.local'){throw "Unexpected file: $entry"}
            $entry
        }
    }
}
# Only files staged for the single-process client may enter the installer.
$entries=@(Get-Item -LiteralPath "$root\DRIV-Unreal.exe") + @(Get-ChildItem -LiteralPath $root -Filter '*.txt' -File) + @(Get-DrivPayload $assets)
foreach($name in 'GameInputRedist.msi','vc_redist.x64.exe'){
    $candidate="$root\Engine\Extras\Redist\en-us\$name"
    if(Test-Path -LiteralPath $candidate -PathType Leaf){
        $entry=Get-Item -LiteralPath $candidate
        if(!$entry.Length -or $entry.LinkType){ throw "Invalid prerequisite: $name" }
        $entries+=$entry
    }
}
$files=@($entries | ForEach-Object {$_.FullName.Substring($root.Length+1)})
if(($files | Select-Object -Unique).Count -ne $files.Count){throw 'Duplicate names.'}
$qa=Join-Path $work 'QA'
$null=New-Item -ItemType Directory -Path $qa
$zip=Join-Path $work 'Game.zip'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.IO.Compression
$archive=[IO.Compression.ZipFile]::Open($zip,[IO.Compression.ZipArchiveMode]::Create)
try{
    foreach($file in $files){
        $null=[IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,"$root\$file",$file.Replace('\','/'),[IO.Compression.CompressionLevel]::Optimal)
    }
}finally{$archive.Dispose()}
$bytes=($entries | Measure-Object -Property Length -Sum).Sum
$hash=(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
$class=@"
using System.Reflection;
[assembly: AssemblyVersion("$Version")]
[assembly: AssemblyFileVersion("$Version")]
[assembly: AssemblyProduct("DRIV")]
[assembly: AssemblyTitle("DRIV Setup")]
internal static class Build {
    internal const string Hash = "$hash";
    internal const long Bytes = $($bytes.ToString('0',[CultureInfo]::InvariantCulture))L;
    internal static readonly string[] Files = { @"$($files -join '", @"')" };
#if QA
    internal const string QaDir = @"$qa";
#endif
}
"@
[IO.File]::WriteAllText("$work\Build.cs",$class)
$compiler="$env:SystemRoot\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path (Split-Path (Split-Path $PSScriptRoot)) 'DRIV-Start\Modell\DRIV.ico'
$options=@('/target:winexe','/nologo','/platform:x64','/codepage:65001','/optimize+',
    '/r:System.Windows.Forms.dll','/r:System.Drawing.dll','/r:System.IO.Compression.dll','/r:System.IO.Compression.FileSystem.dll',
    '/r:Microsoft.CSharp.dll',"/win32icon:$icon","/win32manifest:$PSScriptRoot\Setup.manifest","/resource:$zip,DRIV.zip")
$sources=@("$PSScriptRoot\Setup.cs","$work\Build.cs")
$qaExe="$work\DRIV-Setup-QA.exe"
& $compiler @options '/define:QA' "/out:$qaExe" @sources
if($LASTEXITCODE){throw 'Could not compile installer tests.'}
$check=Start-Process -FilePath $qaExe -WindowStyle Hidden -PassThru
if(!$check.WaitForExit(240000)){$check.Kill();throw "QA timeout in $qa"}
if(!(Test-Path -LiteralPath "$qa\result.txt")){throw "QA failed in $qa"}
$result=[IO.File]::ReadAllText("$qa\result.txt")
if($check.ExitCode -or !$result.StartsWith('PASS')){throw $result}
$installed="$qa\Programs\DRIV Unreal\App"
foreach($file in $files){
    if((Get-FileHash -LiteralPath "$root\$file").Hash -ne (Get-FileHash -LiteralPath "$installed\$file").Hash){
        throw "Extracted file differs from source: $file"
    }
}
$binary="$work\DRIV-Setup.exe"
& $compiler @options "/out:$binary" @sources
if($LASTEXITCODE){throw 'Could not compile installer.'}
$null=New-Item -ItemType Directory -Path $dest
$out=Join-Path $dest 'DRIV-Setup.exe'
[IO.File]::Copy($binary,$out,$false)
[pscustomobject]@{
    File=$out; Version=$Version; Files=$files.Count; InstalledBytes=$bytes; Bytes=(Get-Item -LiteralPath $out).Length
    Signed=$false; SHA256=(Get-FileHash -LiteralPath $out).Hash; Tests=$result; TestApp=$installed; Log="$qa\result.txt"
}
