# For isolated development. Keep the signing key off the client and out of Git.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$PrivateKey,[Parameter(Mandatory)][string]$PublicKey)
$ErrorActionPreference='Stop'
$secret=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($PrivateKey)
$public=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($PublicKey)
if($secret -eq $public -or (Test-Path -LiteralPath $secret) -or (Test-Path -LiteralPath $public)){ throw 'Use two new filenames.' }
$repo=(Split-Path (Split-Path $PSScriptRoot)).TrimEnd('\')+'\'
if($secret.StartsWith($repo,[StringComparison]::OrdinalIgnoreCase)){ throw 'Choose a private path outside this source tree.' }
$parameters=[Security.Cryptography.CspParameters]::new(24)
$parameters.Flags=[Security.Cryptography.CspProviderFlags]::CreateEphemeralKey
$rsa=[Security.Cryptography.RSACryptoServiceProvider]::new(3072,$parameters)
$rsa.PersistKeyInCsp=$false
try {
    [IO.File]::WriteAllText($secret,$rsa.ToXmlString($true))
    [IO.File]::WriteAllText($public,$rsa.ToXmlString($false))
} finally { $rsa.Dispose() }
