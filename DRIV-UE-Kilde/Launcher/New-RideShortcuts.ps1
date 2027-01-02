[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Output).ProviderPath
if(!(Test-Path -LiteralPath "$root\Start-Brostein.cmd" -PathType Leaf)){throw 'Select the folder with Start-Brostein.cmd.'}
$folder=Join-Path $root 'Rutesnarveier'
$routes=[ordered]@{
    'Dawn-Patrol'='dawn-patrol'
    'Enebakk-Rundt'='enebakk'
    'Gaasbu'='hamar-gasbu'
    'Kopparen'='kopparen'
    'Maridalen'='maridalen'
    'Oslo-3-kings'='oslo-3-kings'
    'Oslo-spesial'='oslo-spesial'
    'Ring3'='ring3'
    'Sorkedalen'='sorkedalen'
    'Tryvann'='tryvann'
}
$null=[IO.Directory]::CreateDirectory($folder)
if((Get-Item -LiteralPath $folder).LinkType){throw 'Use a regular folder for shortcuts.'}
foreach($name in $routes.Keys){
    $path=Join-Path $folder "Start-$name.cmd"
    # Retain any custom shortcuts. Always go through the currently installed updater.
    if(Test-Path -LiteralPath $path){continue}
    $lines=@('@echo off','setlocal EnableExtensions DisableDelayedExpansion',
        ('call "%~dp0..\Start-Brostein.cmd" %* --route='+$routes[$name]),'exit /b %ERRORLEVEL%')
    $stream=[IO.File]::Open($path,'CreateNew','Write','None')
    try{
        $bytes=[Text.Encoding]::ASCII.GetBytes(($lines -join [Environment]::NewLine)+[Environment]::NewLine)
        $stream.Write($bytes,0,$bytes.Length)
    }finally{$stream.Dispose()}
}
