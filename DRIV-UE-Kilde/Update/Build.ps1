[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$PublicKey,
    [string]$Feed='',
    [ValidateSet('stable','beta','development')][string]$Channel='stable',
    [version]$Version='0.4.0.0',
    [string]$Runtime='',
    [string]$BaseManifest=''
)
$ErrorActionPreference='Stop'
$target=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if($Version.Revision -lt 0 -or $Version -le [version]'0.0.0.0'){ throw 'Use a four-part version.' }
if($Feed){
    $u=[uri]$Feed
    if(!$u.IsAbsoluteUri -or ($u.Scheme -ne 'https' -and !($u.IsLoopback -and $u.Scheme -eq 'http')) -or $u.UserInfo -or $u.Query -or $u.Fragment){ throw 'Feed must be HTTPS or local test HTTP, without credentials or query parameters.' }
}
$anchor=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $PublicKey).ProviderPath)
$resources=@()
if($Version -ge [version]'0.5.0.0' -and !$BaseManifest){throw 'Specify -BaseManifest for signed 0.5 installs.'}
$rsa=[Security.Cryptography.RSA]::Create()
try {
    $rsa.FromXmlString($anchor)
    if($rsa.KeySize -lt 2048 -or $rsa.ToXmlString($false) -cne $anchor.Trim()){ throw 'Use only the public RSA XML.' }
    if($BaseManifest){
        $manifest=(Resolve-Path -LiteralPath $BaseManifest).ProviderPath
        $sig=[Convert]::FromBase64String([IO.File]::ReadAllText("$manifest.sig"))
        $bytes=[IO.File]::ReadAllBytes($manifest)
        if($bytes.Length -gt 2097152 -or !$rsa.VerifyData($bytes,$sig,[Security.Cryptography.HashAlgorithmName]::SHA256,[Security.Cryptography.RSASignaturePadding]::Pkcs1)){
            throw 'Base signature does not match the release key.'
        }
        $doc=[Text.Encoding]::UTF8.GetString($bytes) | ConvertFrom-Json
        if($doc.version -ne $Version.ToString() -or $doc.channel -ne $Channel -or $doc.platform -ne 'win-x64'){
            throw 'Base release metadata mismatch.'
        }
        $resources=@("/resource:$manifest,Brostein.Base","/resource:$manifest.sig,Brostein.Base.sig")
    }
} finally { $rsa.Dispose() }
$null=[IO.Directory]::CreateDirectory($target)
$bin="$target\DRIV-Spill\U4\Worlds\DRIV-Beta\DrivOslo\Binaries\Win64"
if(Test-Path -LiteralPath "$bin\DrivOslo-Win64-Shipping.exe"){
    if(!$Runtime -and !$BaseManifest){
        $Runtime=(Get-ChildItem "$env:ProgramFiles\Microsoft Visual Studio\2022\*\VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT" -Directory | Sort-Object FullName -Descending | Select-Object -First 1).FullName
    }
    if($Runtime){Copy-Item -Path "$Runtime\*.dll" -Destination $bin -Force}
    foreach($dll in 'msvcp140','vcruntime140','vcruntime140_1'){
        if(!(Test-Path -LiteralPath "$bin\$dll.dll")){ throw 'Supply -Runtime with the app-local Microsoft.VC143.CRT x64 redistributable directory.' }
    }
}
if($BaseManifest){
    # Check every signed byte in the private staging directory. Do not
    # rewrite runtime DLLs or regenerate launcher components after signing.
    $slot="$target\DRIV-Spill\U4"
    . "$PSScriptRoot\Payload.ps1"
    $files=@(Get-DrivPayload $slot)
    $index=@{}
    foreach($item in $doc.files){$index.Add($item.path,$item)}
    if($index.Count -ne $files.Count){throw 'Wrong number of files in base release.'}
    foreach($item in $files){
        $rel=$item.FullName.Substring($slot.Length+1).Replace('\','/')
        $expected=$index[$rel]
        if(!$expected -or $expected.size -ne $item.Length -or $expected.sha256 -ne (Get-FileHash -LiteralPath $item.FullName).Hash){
            throw "Base release mismatch in $rel"
        }
    }
}
$compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path $PSScriptRoot '..\Brand\Brostein.ico'
$work=Join-Path ([IO.Path]::GetTempPath()) ('DrivBoot-'+[guid]::NewGuid().ToString('N'))
$null=[IO.Directory]::CreateDirectory($work)
[IO.File]::WriteAllText("$work\Release.cs",@"
using System.Reflection;
[assembly: AssemblyVersion("$Version")]
[assembly: AssemblyFileVersion("$Version")]
[assembly: AssemblyProduct("Brostein")]
[assembly: AssemblyTitle("Brostein")]
internal static class Release {
    internal const string Anchor = "$($anchor.Trim())";
    internal const string DefaultChannel = "$Channel";
    internal const string DefaultFeed = "$([Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($Feed)))";
    internal const string Version = "$Version";
}
"@)
& $compiler @resources /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Web.Extensions.dll "/win32icon:$icon" "/win32manifest:$PSScriptRoot\..\Installer\Setup.manifest" "/out:$work\DRIV-Unreal.exe" "$work\Release.cs" "$PSScriptRoot\Trust.cs" "$PSScriptRoot\Bootstrap.cs" "$PSScriptRoot\Download.cs" "$PSScriptRoot\Manifest.cs"
if($LASTEXITCODE){throw 'Bootstrap build failed.'}
[IO.File]::WriteAllText("$target\DRIV-Release.pub",$anchor.Trim())
# Both entry points use the same compiled bootstrap and signed game slots.
foreach($name in 'DRIV','Brostein'){
    $exe=if($name -eq 'DRIV'){'DRIV-Unreal.exe'}else{'Brostein.exe'}
    Copy-Item -LiteralPath "$work\DRIV-Unreal.exe" -Destination "$target\$exe" -Force
    [IO.File]::WriteAllLines("$target\Start-$name.cmd",@(
        '@echo off','setlocal DisableDelayedExpansion','cd /d "%~dp0"',
        'if /i "%~1"=="--check" goto check',
        ('start "" "%~dp0{0}" %*' -f $exe),'exit /b %ERRORLEVEL%',
        ':check',('start "" /wait "%~dp0{0}" --check' -f $exe),'exit /b %ERRORLEVEL%'
    ),[Text.Encoding]::ASCII)
}
Get-Item -LiteralPath "$target\DRIV-Unreal.exe" | Select-Object FullName,Length
