[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutDir)
$ErrorActionPreference = 'Stop'
$repo = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source = Join-Path $repo 'DRIV-UE-Kilde'
$launcher = Join-Path $source 'Launcher'
$dest = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutDir)
$null = [IO.Directory]::CreateDirectory($dest)
$exe = Join-Path $dest 'DRIV-Launcher-Windows.exe'
if (Test-Path -LiteralPath $exe) { throw 'Choose an empty output directory.' }
$compiler = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$icon = Join-Path $repo 'DRIV-Start\Modell\DRIV.ico'
# This build adds a second source for missing signed route objects on starter installations.
# Keep the installed launcher's build and source unchanged.
$original = [IO.File]::ReadAllText("$launcher\Content.cs")
$hook = 'var src=File.Exists(seed)?seed:Feed==""?Mirror(p.sha256):null;'
if ($original.IndexOf($hook) -lt 0 -or $original.IndexOf($hook) -ne $original.LastIndexOf($hook)) {
    throw 'Review the portable download hook after changes to Content.cs.'
}
$generated = Join-Path $dest ('Content-' + [Guid]::NewGuid().ToString('N') + '.cs')
try {
    $line = 'if(src!=null && !File.Exists(src) && FetchPublicRoute(p,target))return;'
    [IO.File]::WriteAllText($generated, $original.Replace($hook, $hook + [Environment]::NewLine + $line))
    $sources = @("$source\Update\Trust.cs", "$source\Update\Manifest.cs", "$source\Cloud\DrivCloud.cs",
                 "$launcher\Program.cs", "$launcher\Window.cs", "$launcher\Live.cs", $generated,
                 "$PSScriptRoot\Portable.cs")
    & $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /main:Portable `
        /r:System.Security.dll /r:System.Net.Http.dll /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll `
        "/out:$exe" "/win32icon:$icon" $sources
    if ($LASTEXITCODE -ne 0) { throw 'DRIV portable launcher compilation failed.' }
} finally {
    if (Test-Path -LiteralPath $generated) { Remove-Item -LiteralPath $generated }
}
Write-Output $exe
