[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[string]$ServerRuntime)
$ErrorActionPreference='Stop'
$null=New-Item -ItemType Directory -Path $Output -Force
$compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon=Join-Path $PSScriptRoot '..\..\DRIV-UE-Kilde\Brand\Brostein.ico'
& $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "/resource:$PSScriptRoot\courses.mjs,Courses" "/win32icon:$icon" "/out:$Output\Brostein-Group.exe" "$PSScriptRoot\GroupWire.cs" "$PSScriptRoot\GroupWindow.cs" "$PSScriptRoot\GroupHost.cs"
if($LASTEXITCODE){throw 'Brostein Group build failed'}

# A developer-only build can omit the service. For a local hosting build
# supply a trusted Node installation and include the scripts before signing.
if ($ServerRuntime) {
    $runtime=Get-Item -LiteralPath $ServerRuntime
    if ($runtime.Name -ine 'node.exe' -or $runtime.VersionInfo.FileMajorPart -notin 24,26 -or
        (Get-AuthenticodeSignature -FilePath $runtime.FullName).Status -ne 'Valid') {
        throw 'Specify a trusted, signed Node.js 24 or 26 binary.'
    }
    $folder=Join-Path $Output 'private'
    $null=New-Item -ItemType Directory -Path $folder -Force
    if (Test-Path -LiteralPath (Join-Path $folder 'tunnel.json')){throw 'Never package private settings.'}
    foreach ($file in 'server.mjs','together.mjs','protocol.mjs','courses.mjs','rates.mjs','roads.mjs',
        'private\game-host.mjs','private\tunnel.mjs') {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination (Join-Path $Output $file) -Force
    }
    Copy-Item -LiteralPath $runtime.FullName -Destination (Join-Path $folder 'node.exe') -Force
}