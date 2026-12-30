[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$PublicKey,
    [string]$Feed='',
    [ValidateSet('stable','beta')][string]$Channel='stable',
    [version]$Version='0.4.0.0',
    [string]$Runtime=''
)
$ErrorActionPreference='Stop'
$target=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if($Version.Revision -lt 0 -or $Version -le [version]'0.0.0.0'){ throw 'Use a four-part version.' }
if($Feed){
    $u=[uri]$Feed
    if(!$u.IsAbsoluteUri -or ($u.Scheme -ne 'https' -and !($u.IsLoopback -and $u.Scheme -eq 'http')) -or $u.UserInfo -or $u.Query -or $u.Fragment){ throw 'Feed must be HTTPS or local test HTTP, without credentials or query parameters.' }
}
$anchor=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $PublicKey).ProviderPath)
$rsa=[Security.Cryptography.RSA]::Create()
try {
    $rsa.FromXmlString($anchor)
    if($rsa.KeySize -lt 2048 -or $rsa.ToXmlString($false) -cne $anchor.Trim()){ throw 'Use only the public RSA XML.' }
} finally { $rsa.Dispose() }
$null=[IO.Directory]::CreateDirectory($target)
$bin="$target\DRIV-Spill\U4\Worlds\DRIV-Beta\DrivOslo\Binaries\Win64"
if(Test-Path -LiteralPath "$bin\DrivOslo-Win64-Shipping.exe"){
    if(!$Runtime){
        $Runtime=(Get-ChildItem "$env:ProgramFiles\Microsoft Visual Studio\2022\*\VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT" -Directory | Sort-Object FullName -Descending | Select-Object -First 1).FullName
    }
    if($Runtime){Copy-Item -Path "$Runtime\*.dll" -Destination $bin -Force}
    foreach($dll in 'msvcp140','vcruntime140','vcruntime140_1'){
        if(!(Test-Path -LiteralPath "$bin\$dll.dll")){ throw 'Supply -Runtime with the app-local Microsoft.VC143.CRT x64 redistributable directory.' }
    }
}
$compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path (Split-Path (Split-Path $PSScriptRoot)) 'DRIV-Start\Modell\DRIV.ico'
$work=Join-Path ([IO.Path]::GetTempPath()) ('DrivBoot-'+[guid]::NewGuid().ToString('N'))
$null=[IO.Directory]::CreateDirectory($work)
[IO.File]::WriteAllText("$work\Release.cs",@"
using System.Reflection;
[assembly: AssemblyVersion("$Version")]
[assembly: AssemblyFileVersion("$Version")]
[assembly: AssemblyProduct("DRIV")]
[assembly: AssemblyTitle("DRIV")]
internal static class Release {
    internal const string Anchor = "$($anchor.Trim())";
    internal const string DefaultChannel = "$Channel";
    internal const string DefaultFeed = "$([Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($Feed)))";
    internal const string Version = "$Version";
}
"@)
& $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Web.Extensions.dll "/win32icon:$icon" "/win32manifest:$PSScriptRoot\..\Installer\Setup.manifest" "/out:$work\DRIV-Unreal.exe" "$work\Release.cs" "$PSScriptRoot\Trust.cs" "$PSScriptRoot\Bootstrap.cs" "$PSScriptRoot\Download.cs" "$PSScriptRoot\Manifest.cs"
if($LASTEXITCODE){throw 'Bootstrap build failed.'}
Copy-Item -LiteralPath "$work\DRIV-Unreal.exe" -Destination $target -Force
[IO.File]::WriteAllText("$target\DRIV-Release.pub",$anchor.Trim())
[IO.File]::WriteAllLines("$target\Start-DRIV.cmd",@(
    '@echo off','setlocal DisableDelayedExpansion','cd /d "%~dp0"',
    'if /i "%~1"=="--check" goto check',
    'start "" "%~dp0DRIV-Unreal.exe" %*','exit /b %ERRORLEVEL%',
    ':check','start "" /wait "%~dp0DRIV-Unreal.exe" --check','exit /b %ERRORLEVEL%'
),[Text.Encoding]::ASCII)
Get-Item -LiteralPath "$target\DRIV-Unreal.exe" | Select-Object FullName,Length
