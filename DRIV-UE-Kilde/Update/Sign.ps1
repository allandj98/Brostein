[CmdletBinding()]
param([Parameter(Mandatory)][string]$Path,[Parameter(Mandatory)][string]$PrivateKey)
$ErrorActionPreference='Stop'
$source=(Resolve-Path -LiteralPath $Path).ProviderPath
$rsa=[Security.Cryptography.RSA]::Create()
try {
    $rsa.FromXmlString([IO.File]::ReadAllText((Resolve-Path -LiteralPath $PrivateKey).ProviderPath))
    if($rsa.KeySize -lt 2048){ throw 'RSA key is too short.' }
    $sig=$rsa.SignData([IO.File]::ReadAllBytes($source),[Security.Cryptography.HashAlgorithmName]::SHA256,[Security.Cryptography.RSASignaturePadding]::Pkcs1)
    [IO.File]::WriteAllText("$source.sig",[Convert]::ToBase64String($sig))
} finally { $rsa.Dispose() }
