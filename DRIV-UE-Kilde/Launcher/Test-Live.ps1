param([Parameter(Mandatory)][string]$Work, [string]$Slot, [string]$Manifest, [switch]$Online, [switch]$Demand)
$ErrorActionPreference='Stop'
$qa=Join-Path $Work ('Live-'+[guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path $qa
$compiler="$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
& $compiler /nologo /codepage:65001 /r:System.Web.Extensions.dll /r:System.Drawing.dll /r:System.Security.dll "/out:$qa\live.exe" "$PSScriptRoot\..\Update\Trust.cs" "$PSScriptRoot\Content.cs" "$PSScriptRoot\Live.cs" "$PSScriptRoot\Tests\LiveTests.cs"
if($LASTEXITCODE){throw 'Build failed'}
if($Demand){
    & "$qa\live.exe" --demand "$qa\Synthetic"
}elseif($Online){
    & "$qa\live.exe" --online
}else{
    if(!$Slot -or !$Manifest){throw 'Use an isolated, disposable test installation and a generated live.json'}
    $slotDir=(Resolve-Path -LiteralPath $Slot).ProviderPath
    if(!(Test-Path -LiteralPath "$slotDir\.live-test") -or (Test-Path -LiteralPath "$slotDir\.mounted")){throw 'An empty .live-test marker in the disposable slot is required'}
    & "$qa\live.exe" $slotDir "$qa\Launcher" $Manifest
}
if($LASTEXITCODE){throw 'Live channel verification failed'}
