# Build the Windows installer from the exact signed slot. Does not publish or install.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Source,
    [Parameter(Mandatory)][string]$Manifest,
    [Parameter(Mandatory)][string]$PublicKey,
    [Parameter(Mandatory)][string]$Work,
    [Parameter(Mandatory)][string]$Output,
    [string]$WebOutput='', [string]$ReleaseUrl=''
)
$ErrorActionPreference='Stop'
$ue=Split-Path $PSScriptRoot
. "$ue\Update\Payload.ps1"
$root=(Resolve-Path -LiteralPath $Source).ProviderPath.TrimEnd('\')
$work=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Work).TrimEnd('\')
if((Test-Path -LiteralPath $work) -or ($work+'\').StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){
    throw 'Use a new private staging directory outside the signed slot.'
}
$doc=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $Manifest).ProviderPath) | ConvertFrom-Json
if($doc.channel -notin 'development','beta','stable' -or [version]$doc.version -lt [version]'0.5.0.0'){
    throw 'Use the approved channel and signed Windows 0.5 manifest.'
}
if(!$ReleaseUrl){$ReleaseUrl="https://github.com/allandj98/Brostein/releases/download/brostein-windows-$($doc.channel)"}
$portable="$work\Portable"
$slot="$portable\DRIV-Spill\U4"
$files=@(Get-DrivPayload $root)
foreach($file in $files){
    $dest=Join-Path $slot $file.FullName.Substring($root.Length+1)
    $null=[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest))
    [IO.File]::Copy($file.FullName,$dest,$false)
}
Copy-Item -LiteralPath "$PSScriptRoot\DRIV.txt" -Destination $portable
& "$ue\Update\Build.ps1" -Output $portable -PublicKey $PublicKey -Version $doc.version -Channel $doc.channel -Feed $ReleaseUrl -BaseManifest $Manifest | Out-Host
& "$PSScriptRoot\Build.ps1" -Source $portable -Output $Output -Version $doc.version -WorkRoot "$work\Installer"

if($WebOutput){
    & "$PSScriptRoot\Build.ps1" -Source $portable -Output $WebOutput -Version $doc.version -WorkRoot "$work\Installer" -WebManifest $Manifest -ReleaseUrl $ReleaseUrl
}
