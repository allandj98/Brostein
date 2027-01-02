[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Output).ProviderPath
if(!(Test-Path -LiteralPath "$root\Brostein.exe" -PathType Leaf)){throw 'Select the folder with Brostein.exe.'}
$dest=Join-Path $root 'Fellestur'
if(Test-Path -LiteralPath $dest){throw 'Build in a separate folder. Keep any existing tools.'}
$stage=Join-Path $root ('Room-'+[guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path $stage
$compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
& $compiler /nologo /target:exe /platform:x64 /optimize+ /codepage:65001 /r:System.Web.Extensions.dll "/win32icon:$PSScriptRoot\..\Brand\Brostein.ico" "/out:$stage\Brostein-Rom.exe" "$PSScriptRoot\Tools\BrosteinRoom.cs" "$PSScriptRoot\..\Update\Trust.cs"
if($LASTEXITCODE){throw 'Room helper build failed.'}
$commands=@{'Brostein-Server-Start'='--start';'Brostein-Server-Stopp'='--stop';'Start-Fellestur'='--test-room'}
foreach($name in $commands.Keys){
    [IO.File]::WriteAllLines("$stage\$name.cmd",@(
        '@echo off','setlocal DisableDelayedExpansion',
        'if /i "%~1"=="--check" goto check',
        ('"%~dp0Brostein-Rom.exe" '+$commands[$name]),
        'if not errorlevel 1 exit /b 0','pause','exit /b 1',
        ':check','"%~dp0Brostein-Rom.exe" --check','exit /b %errorlevel%'
    ),[Text.Encoding]::ASCII)
}
# The sibling staging directory was created here and is never reused.
[IO.Directory]::Move($stage,$dest)
