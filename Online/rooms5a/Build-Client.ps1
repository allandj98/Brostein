[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$null=New-Item -ItemType Directory -Path $Output -Force
$compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path $PSScriptRoot '..\..\DRIV-UE-Kilde\Brand\Brostein.ico'
& $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "/resource:$PSScriptRoot\courses.mjs,Courses" "/win32icon:$icon" "/out:$Output\Brostein-Group.exe" "$PSScriptRoot\GroupWire.cs" "$PSScriptRoot\GroupWindow.cs"
if($LASTEXITCODE){throw 'Brostein Group build failed'}
