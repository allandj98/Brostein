[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Source,
    [Parameter(Mandatory)][string]$Output,
    [string]$WorkRoot='C:\workspace\DrivBetaInstaller',
    [version]$Version='0.2.3.0',
    [string]$WebManifest='',
    [string]$ReleaseUrl='',
    [string]$Guide=''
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
$base=if(Test-Path -LiteralPath "$root\DRIV-Spill\U4"){'DRIV-Spill\U4'}elseif(Test-Path -LiteralPath "$root\DRIV-Spill\OsloPluss"){'DRIV-Spill\OsloPluss'}elseif(Test-Path -LiteralPath "$root\DRIV-Spill\Byliv"){'DRIV-Spill\Byliv'}else{'DRIV-Spill\Direkte'}
$assets="$root\$base"
$hub="$base\Worlds\DRIV-Beta\DrivOslo"
$required=@(
    'DRIV-Unreal.exe',"$base\Service\Service.exe","$base\Service\Utstyr.csv",
    "$hub\Binaries\Win64\DrivOslo-Win64-Shipping.exe","$hub\Content\Paks\DrivOslo-Windows.pak",
    "$hub\Content\Paks\DrivOslo-Windows.ucas","$hub\Content\Paks\DrivOslo-Windows.utoc",
    "$hub\Content\Rides\RoutePhotos\oslo-3-kings-1.jpg",
    "$hub\Content\Rides\RoutePhotos\oslo-spesial-2.jpg"
)
$u4=$base -eq 'DRIV-Spill\U4'
$branded=$u4 -and ((Test-Path -LiteralPath "$root\Brostein.exe") -or (Test-Path -LiteralPath "$root\Start-Brostein.cmd"))
if($u4) {
    $required+=@('DRIV-Release.pub','Start-DRIV.cmd',"$base\Launcher.exe","$base\catalog.json","$base\catalog.json.sig","$base\routes.txt")
    # Older U4 packages have neither alias. Never ship a partial or mismatched pair.
    if($branded){ $required+=@('Brostein.exe','Start-Brostein.cmd') }
    foreach($dll in 'vcruntime140','vcruntime140_1','msvcp140'){ $required+="$hub\Binaries\Win64\$dll.dll" }
    if(!(Get-ChildItem -LiteralPath "$assets\Seed" -File)){throw 'Missing starter route.'}
} else {
    $required+=@(
    "$hub\Content\Rides\DRIV-Kongsveien\DrivData\kongsveien.csv",
    "$hub\Content\Rides\Norge\DrivData\oslo-3-kings.csv",
    "$hub\Content\Rides\Norge\DrivData\oslo-spesial.csv"
    )
}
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
. "$PSScriptRoot\..\Update\Payload.ps1"
# Include only build inputs and credits. No logs or developer test files.
$entries=@(Get-Item -LiteralPath "$root\DRIV-Unreal.exe") + @(Get-DrivPayload $assets)
if(Test-Path -LiteralPath "$root\DRIV.txt"){ $entries+=Get-Item -LiteralPath "$root\DRIV.txt" }
else { throw 'Missing DRIV.txt with licensing and attribution.' }
if($u4){ $entries+=@(Get-Item -LiteralPath "$root\DRIV-Release.pub","$root\Start-DRIV.cmd") }
if($branded){
    $aliases=@(Get-Item -LiteralPath "$root\Brostein.exe","$root\Start-Brostein.cmd")
    if(($aliases | Where-Object LinkType) -or
       (Get-FileHash -LiteralPath "$root\Brostein.exe").Hash -ne (Get-FileHash -LiteralPath "$root\DRIV-Unreal.exe").Hash -or
       [IO.File]::ReadAllText("$root\Start-Brostein.cmd") -cne [IO.File]::ReadAllText("$root\Start-DRIV.cmd").Replace('DRIV-Unreal.exe','Brostein.exe')){
        throw 'Rebuild both Brostein entry points with Update\Build.ps1.'
    }
    $entries+=$aliases
}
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
$channel=''
if($WebManifest){
    if(!$u4 -or $Version -lt [version]'0.5.0.0'){throw 'Web installations require a signed Windows 0.5.0.0 release or later.'}
    $WebManifest=(Resolve-Path -LiteralPath $WebManifest).ProviderPath
    $doc=[IO.File]::ReadAllText($WebManifest) | ConvertFrom-Json
    $channel=$doc.channel
    if($channel -cnotin 'development','beta','stable' -or $doc.version -ne $Version.ToString() -or $doc.platform -ne 'win-x64' -or $doc.id -ne 'driv.windows'){throw 'Wrong web release.'}
    if(!$ReleaseUrl){$ReleaseUrl="https://github.com/allandj98/Brostein/releases/download/brostein-windows-$channel"}
    $u=[uri]$ReleaseUrl
    if(!$u.IsAbsoluteUri -or ($u.Scheme -ne 'https' -and !($u.IsLoopback -and $u.Scheme -eq 'http')) -or $u.UserInfo -or $u.Query -or $u.Fragment){throw 'Invalid release origin.'}
    $rsa=[Security.Cryptography.RSA]::Create()
    try{
        $rsa.FromXmlString([IO.File]::ReadAllText("$root\DRIV-Release.pub"))
        $sig=[Convert]::FromBase64String([IO.File]::ReadAllText("$WebManifest.sig"))
        if(!$rsa.VerifyData([IO.File]::ReadAllBytes($WebManifest),$sig,[Security.Cryptography.HashAlgorithmName]::SHA256,[Security.Cryptography.RSASignaturePadding]::Pkcs1)){throw 'Invalid web manifest signature.'}
    }finally{$rsa.Dispose()}
    $assetEntries=@($entries | Where-Object {$_.FullName.StartsWith($assets+'\',[StringComparison]::OrdinalIgnoreCase)})
    if($doc.files.Count -ne $assetEntries.Count -or $doc.size -ne ($assetEntries | Measure-Object Length -Sum).Sum){throw 'Build the bootstrap using the same manifest first.'}
    $index=@{}
    foreach($member in $doc.files){$index.Add($member.path,$member)}
    foreach($entry in $assetEntries){
        $rel=$entry.FullName.Substring($assets.Length+1).Replace('\','/')
        $expected=$index[$rel]
        if(!$expected -or $entry.Length -ne $expected.size -or (Get-FileHash -LiteralPath $entry.FullName).Hash -ne $expected.sha256){
            throw "Web release file mismatch in $rel"
        }
    }
}
if($Guide){$Guide=(Resolve-Path -LiteralPath $Guide).ProviderPath}
$qa=Join-Path $work 'QA'
$null=New-Item -ItemType Directory -Path $qa
$zip=Join-Path $work 'Game.zip'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.IO.Compression
$archive=[IO.Compression.ZipFile]::Open($zip,[IO.Compression.ZipArchiveMode]::Create)
try{
    foreach($file in $files){
        if($WebManifest -and $file.StartsWith($base+'\',[StringComparison]::OrdinalIgnoreCase)){continue}
        $inputPath=if($Guide -and $file -eq 'DRIV.txt'){$Guide}else{"$root\$file"}
        $null=[IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$inputPath,$file.Replace('\','/'),[IO.Compression.CompressionLevel]::Fastest)
    }
}finally{$archive.Dispose()}
$bytes=($entries | Measure-Object -Property Length -Sum).Sum
if($Guide){$bytes+=(Get-Item -LiteralPath $Guide).Length-(Get-Item -LiteralPath "$root\DRIV.txt").Length}
$hash=(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
$anchor=''
if($u4){
    $anchor=[IO.File]::ReadAllText("$root\DRIV-Release.pub").Trim()
    if($anchor -cnotmatch '^<RSAKeyValue><Modulus>[A-Za-z0-9+/=]+</Modulus><Exponent>[A-Za-z0-9+/=]+</Exponent></RSAKeyValue>$'){throw 'Expected public RSA key.'}
}
$class=@"
using System.Reflection;
[assembly: AssemblyVersion("$Version")]
[assembly: AssemblyFileVersion("$Version")]
[assembly: AssemblyProduct("Brostein")]
[assembly: AssemblyTitle("Brostein Setup")]
internal static class Release { internal const string Anchor = "$anchor"; }
internal static class Build {
    internal const string Hash = "$hash";
    internal const string Origin = "$([Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($ReleaseUrl)))";
    internal const string Channel = "$channel";
    internal const long Bytes = $($bytes.ToString('0',[CultureInfo]::InvariantCulture))L;
    internal static readonly string[] Files = { @"$($files -join '", @"')" };
#if QA
    internal const string QaDir = @"$qa";
#endif
}
"@
[IO.File]::WriteAllText("$work\Build.cs",$class)
$compiler="$env:SystemRoot\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path $PSScriptRoot '..\Brand\Brostein.ico'
$options=@('/target:winexe','/nologo','/platform:x64','/codepage:65001','/optimize+',
    '/r:System.Windows.Forms.dll','/r:System.Drawing.dll','/r:System.IO.Compression.dll','/r:System.IO.Compression.FileSystem.dll',
    '/r:Microsoft.CSharp.dll','/r:System.Web.Extensions.dll',"/win32icon:$icon","/win32manifest:$PSScriptRoot\Setup.manifest")
$sources=@("$PSScriptRoot\Setup.cs","$work\Build.cs","$PSScriptRoot\..\Update\Trust.cs","$PSScriptRoot\..\Update\Manifest.cs")
& $compiler @options '/define:REMOVE' "/out:$work\Avinstaller.exe" @sources
if($LASTEXITCODE){throw 'Could not compile uninstaller.'}
$options+=@("/resource:$zip,DRIV.zip","/resource:$work\Avinstaller.exe,Remove.exe")
if($WebManifest){
    $sources+=@("$PSScriptRoot\WebPayload.cs","$PSScriptRoot\..\Update\Download.cs")
    $options+=@("/resource:$WebManifest,Brostein.Manifest","/resource:$WebManifest.sig,Brostein.Signature")
    $binary="$work\Brostein-WebSetup.exe"
    & $compiler @options '/define:WEB' "/out:$binary" @sources
    if($LASTEXITCODE){throw 'Could not compile web installer.'}
    $null=New-Item -ItemType Directory -Path $dest
    $out=Join-Path $dest 'Brostein-WebSetup.exe'
    [IO.File]::Copy($binary,$out,$false)
    [pscustomobject]@{
        File=$out; Version=$Version; Files=$files.Count; InstalledBytes=$bytes; Bytes=(Get-Item -LiteralPath $out).Length
        RemoteBytes=$doc.size; Signed=$false; SHA256=(Get-FileHash -LiteralPath $out).Hash; Channel=$channel
    }
    return
}
$qaExe="$work\Brostein-Setup-QA.exe"
& $compiler @options '/define:QA' "/out:$qaExe" @sources
if($LASTEXITCODE){throw 'Could not compile installer tests.'}
$check=Start-Process -FilePath $qaExe -WindowStyle Hidden -PassThru
if(!$check.WaitForExit(480000)){$check.Kill();throw "QA timeout in $qa"}
if(!(Test-Path -LiteralPath "$qa\result.txt")){throw "QA failed in $qa"}
$result=[IO.File]::ReadAllText("$qa\result.txt")
if($check.ExitCode -or !$result.StartsWith('PASS')){throw $result}
$installed="$qa\Programs\Brostein\App"
foreach($file in $files){
    $inputPath=if($Guide -and $file -eq 'DRIV.txt'){$Guide}else{"$root\$file"}
    if((Get-FileHash -LiteralPath $inputPath).Hash -ne (Get-FileHash -LiteralPath "$installed\$file").Hash){
        throw "Extracted file differs from source: $file"
    }
}
if($u4 -and $Version -ge [version]'0.5.0.0'){
    $verify=Start-Process -FilePath "$installed\DRIV-Unreal.exe" -ArgumentList '--check' -WindowStyle Hidden -PassThru
    if(!$verify.WaitForExit(120000) -or $verify.ExitCode){throw 'Installed signed base did not pass verification.'}
    $result+=', signed base and all checksums'
}
$binary="$work\Brostein-Setup.exe"
& $compiler @options "/out:$binary" @sources
if($LASTEXITCODE){throw 'Could not compile installer.'}
$null=New-Item -ItemType Directory -Path $dest
$out=Join-Path $dest 'Brostein-Setup.exe'
[IO.File]::Copy($binary,$out,$false)
[pscustomobject]@{
    File=$out; Version=$Version; Files=$files.Count; InstalledBytes=$bytes; Bytes=(Get-Item -LiteralPath $out).Length
    Signed=$false; SHA256=(Get-FileHash -LiteralPath $out).Hash; Tests=$result; TestApp=$installed; Log="$qa\result.txt"
}
