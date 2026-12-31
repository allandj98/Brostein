# Run only after review. Output is an unpublished feed directory, never a Git push.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Source,
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$PrivateKey,
    [Parameter(Mandatory)][version]$Version,
    [ValidateSet('stable','beta','development')][string]$Channel='beta',
    [version]$Minimum='0.4.0.0',
    [version]$Maximum='0.5.65534.65534',
    [Parameter(Mandatory)][string]$Notes
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Payload.ps1"
if($Version.Revision -lt 0 -or $Version -lt $Minimum -or $Version -gt $Maximum){throw 'Release version outside game compatibility window.'}
$root=(Resolve-Path -LiteralPath $Source).ProviderPath.TrimEnd('\')
$out=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$key=(Resolve-Path -LiteralPath $PrivateKey).ProviderPath
foreach($dir in $root,$out){
    if($key.StartsWith($dir.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Keep signing keys outside source, staging and server directories.'}
}
if(Test-Path -LiteralPath "$out\$Channel.json"){throw 'Build to a fresh staging directory. Review before promoting.'}
$catalog="$root\catalog.json"
$meta=[IO.File]::ReadAllText($catalog) | ConvertFrom-Json
if(!$meta.minGame -or !$meta.maxGame -or $Version -lt [version]$meta.minGame -or $Version -gt [version]$meta.maxGame){
    throw 'The route catalog is incompatible with this game version.'
}
$rsa=[Security.Cryptography.RSA]::Create()
try {
    $rsa.FromXmlString([IO.File]::ReadAllText($key))
    $sig=[Convert]::FromBase64String([IO.File]::ReadAllText("$catalog.sig"))
    if(!$rsa.VerifyData([IO.File]::ReadAllBytes($catalog),$sig,[Security.Cryptography.HashAlgorithmName]::SHA256,[Security.Cryptography.RSASignaturePadding]::Pkcs1)){
        throw 'Catalog signature does not match the release key.'
    }
} finally {$rsa.Dispose()}
$files=@(Get-DrivPayload $root)
$null=[IO.Directory]::CreateDirectory("$out\objects")
$items=@(foreach($file in $files){
    $name=$file.FullName.Substring($root.Length+1).Replace('\','/')
    $hash=(Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant()
    if(!(Test-Path -LiteralPath "$out\objects\$hash")){Copy-Item -LiteralPath $file.FullName -Destination "$out\objects\$hash"}
    [ordered]@{path=$name;size=$file.Length;sha256=$hash}
})
foreach($req in 'Launcher.exe','Service/Service.exe','Worlds/DRIV-Beta/DrivOslo/Binaries/Win64/DrivOslo-Win64-Shipping.exe','catalog.json','catalog.json.sig'){
    if($items.path -notcontains $req){throw "Missing $req"}
}
$doc=[ordered]@{
    schema=1; id='driv.windows'; platform='win-x64'; channel=$Channel; version=$Version.ToString()
    compatibleFrom=$Minimum.ToString(); compatibleTo=$Maximum.ToString(); dependencies=@('netfx48'); bootstrap=1
    notes=$Notes; size=[long]($files | Measure-Object Length -Sum).Sum; files=$items
}
$manifest="$out\$Channel.json"
[IO.File]::WriteAllText($manifest,($doc | ConvertTo-Json -Depth 6 -Compress))
& "$PSScriptRoot\Sign.ps1" -Path $manifest -PrivateKey $key
Get-FileHash -LiteralPath $manifest
