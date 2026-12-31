[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutDir)
$ErrorActionPreference = 'Stop'
$repo = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source = Join-Path $repo 'DRIV-UE-Kilde'
$launcher = Join-Path $source 'Launcher'
$dest = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutDir)
$null = [IO.Directory]::CreateDirectory($dest)
$exe = Join-Path $dest 'Brostein-Launcher-Windows.exe'
if (Test-Path -LiteralPath $exe) { throw 'Choose an empty output directory.' }
$compiler = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon = Join-Path $source 'Brand\Brostein.ico'
$logo = Join-Path $source 'Brand\tempo.png'
# Share route selection and verified lazy downloads with the native launcher.
$sources = @("$source\Update\Trust.cs", "$source\Update\Manifest.cs", "$source\Cloud\DrivCloud.cs",
             "$launcher\Program.cs", "$launcher\Window.cs", "$launcher\Live.cs", "$launcher\Content.cs",
             "$launcher\Garage.cs", "$launcher\Landing.cs", "$launcher\RouteLibrary.cs",
             "$PSScriptRoot\Portable.cs")
& $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /main:Portable `
    /r:System.Security.dll /r:System.Net.Http.dll /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll `
    "/out:$exe" "/win32icon:$icon" "/resource:$logo,Brostein.tempo.png" $sources
if ($LASTEXITCODE -ne 0) { throw 'DRIV portable launcher compilation failed.' }
Write-Output $exe
