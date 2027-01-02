# Prepare a private candidate. Does not upload, install or promote any file.
[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$FullSlot,
 [Parameter(Mandatory)][string]$Work,
 [Parameter(Mandatory)][string]$PublicKey,
 [Parameter(Mandatory)][string]$PrivateKey,
 [Parameter(Mandatory)][ValidateRange(1,2147483647)][int]$Sequence,
 [string]$RouteUrl='', [string]$WebOutput='', [string]$ReleaseUrl='',
 [ValidateSet('stable','beta','development')][string]$Channel='beta',
 [string]$Python='python', [string]$ServerRuntime=''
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
if(!$ReleaseUrl){$ReleaseUrl="https://github.com/allandj98/Brostein/releases/download/brostein-windows-$Channel"}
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
# An offline install has no mirror on the receiving machine.
if(!$RouteUrl){
    $catalog=Get-Content -LiteralPath "$slot\catalog.json" -Encoding UTF8 -Raw | ConvertFrom-Json
    foreach($part in $catalog.packages){
        $hash=$part.sha256
        if($hash -cnotmatch '^[0-9a-f]{64}$'){throw 'Invalid route object id.'}
        $target=Join-Path "$slot\Seed" $hash
        if(!(Test-Path -LiteralPath $target)){
            Copy-Item -LiteralPath "$root\Feed\$hash" -Destination $target
        }
        if((Get-FileHash -LiteralPath $target).Hash -ne $hash){throw "Invalid offline data for $($part.id)"}
    }
}
& "$ue\Update\Sign.ps1" -Path "$slot\catalog.json" -PrivateKey $key
Copy-Item "$slot\catalog.json.sig" "$root\Feed"
[IO.File]::WriteAllText("$slot\routes.txt",($RouteUrl.Trim()+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
Copy-Item "$ue\Installer\DRIV.txt" $portable -Force
$rooms="$slot\Online\rooms5a"
$null=[IO.Directory]::CreateDirectory($rooms)
foreach($file in 'README.md','bridge.mjs','protocol.mjs','rates.mjs','roads.mjs','courses.mjs','server.mjs','start.mjs','together.mjs'){Copy-Item "$repo\Online\rooms5a\$file" $rooms -Force}
& "$repo\Online\rooms5a\Build-Client.ps1" -Output $rooms -ServerRuntime $ServerRuntime
& "$PSScriptRoot\Build.ps1" -Slot $slot
[IO.File]::WriteAllText("$slot\Versjon.txt","Brostein 0.5.2.0 - Windows x64 - Unreal Engine 5.9"+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
# Add redistributables before signing. The final bootstrap embeds this exact manifest.
$bin="$slot\Worlds\DRIV-Beta\DrivOslo\Binaries\Win64"
$runtime=(Get-ChildItem "$env:ProgramFiles\Microsoft Visual Studio\2022\*\VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT" -Directory | Sort-Object FullName -Descending | Select-Object -First 1).FullName
if($runtime){Copy-Item -Path "$runtime\*.dll" -Destination $bin -Force}
& "$ue\Update\New-Release.ps1" -Source $slot -Output "$root\Release" -PrivateKey $key -Version 0.5.2.0 -Minimum 0.4.9.0 -Maximum 0.5.2.0 -Channel $Channel -Notes 'Brostein 0.5.2.0 - Offline countries, shared route files and private group rides.'
& "$ue\Update\Build.ps1" -Output $portable -PublicKey $PublicKey -Version 0.5.2.0 -Channel $Channel -Feed $ReleaseUrl -BaseManifest "$root\Release\$Channel.json"
& "$ue\Installer\Build.ps1" -Source $portable -Output "$root\Setup" -WorkRoot "$root\Installer" -Version 0.5.2.0

if($WebOutput){
    & "$ue\Installer\Build.ps1" -Source $portable -Output $WebOutput -WorkRoot "$root\Installer" -Version 0.5.2.0 -WebManifest "$root\Release\$Channel.json" -ReleaseUrl $ReleaseUrl
}
