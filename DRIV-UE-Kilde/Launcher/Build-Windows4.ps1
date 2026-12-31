# Prepare a private candidate. Does not upload, install or promote any file.
[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$FullSlot,
 [Parameter(Mandatory)][string]$Work,
 [Parameter(Mandatory)][string]$PublicKey,
 [Parameter(Mandatory)][string]$PrivateKey,
 [Parameter(Mandatory)][ValidateRange(1,2147483647)][int]$Sequence,
 [string]$RouteUrl='', [string]$ReleaseUrl='',
 [ValidateSet('stable','beta')][string]$Channel='beta',
 [string]$Python='python'
)
$ErrorActionPreference='Stop'
$ue=Split-Path $PSScriptRoot
$repo=Split-Path $ue
$source=(Resolve-Path -LiteralPath $FullSlot).ProviderPath
$root=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Work)
$key=(Resolve-Path -LiteralPath $PrivateKey).ProviderPath
foreach($dir in @($repo,$source,$root)){
    if($key.StartsWith($dir.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){ throw 'Keep the private signing key outside the project, input and output.' }
}
if(Test-Path $root){throw 'Supply a new staging directory.'}
foreach($url in $RouteUrl,$ReleaseUrl){
    if(!$url){continue}
    $u=[uri]$url
    if(!$u.IsAbsoluteUri -or ($u.Scheme -ne 'https' -and !($u.IsLoopback -and $u.Scheme -eq 'http')) -or $u.UserInfo -or $u.Query -or $u.Fragment){throw 'Use HTTPS or local test HTTP without credentials.'}
}
if(!(Test-Path "$source\Service\Service.exe") -or !(Test-Path "$source\Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe")){throw 'First build the full Windows package.'}
$portable="$root\Portable"
$slot="$portable\DRIV-Spill\U4"
& $Python "$PSScriptRoot\pack.py" $source $slot "$root\Feed" --sequence $Sequence
if($LASTEXITCODE){throw 'Route packaging failed.'}
& "$ue\Update\Sign.ps1" -Path "$slot\catalog.json" -PrivateKey $key
Copy-Item "$slot\catalog.json.sig" "$root\Feed"
[IO.File]::WriteAllText("$slot\routes.txt",($RouteUrl.Trim()+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
Copy-Item "$ue\Installer\DRIV.txt" $portable -Force
$rooms="$slot\Online\rooms5a"
$null=[IO.Directory]::CreateDirectory($rooms)
foreach($file in 'README.md','bridge.mjs','protocol.mjs','rates.mjs','server.mjs','start.mjs'){Copy-Item "$repo\Online\rooms5a\$file" $rooms -Force}
& "$PSScriptRoot\Build.ps1" -Slot $slot
[IO.File]::WriteAllText("$slot\Versjon.txt","Brostein 0.4.9.3 - Windows x64 - Unreal Engine 5.9"+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
& "$ue\Update\Build.ps1" -Output $portable -PublicKey $PublicKey -Version 0.4.9.3 -Channel $Channel -Feed $ReleaseUrl
& "$ue\Installer\Build.ps1" -Source $portable -Output "$root\Setup" -WorkRoot "$root\Installer" -Version 0.4.9.3
