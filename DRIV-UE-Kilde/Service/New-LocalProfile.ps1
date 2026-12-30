# Run as the Windows user who will play. Never put a password on the command line.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[\p{L}0-9_.-]{1,32}$')][string]$Username,
    [Security.SecureString]$Password,
    [ValidateRange(35,200)][double]$Kg=75,
    [ValidateRange(135,225)][int]$Cm=175,
    [string]$Path=(Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'DRIV-Unreal\local-user.dat')
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Security
if(!$Password){$Password=Read-Host 'DRIV - passord' -AsSecureString}
if($Password.Length -lt 8 -or $Password.Length -gt 128){throw 'Use 8-128 characters.'}
$target=[IO.Path]::GetFullPath($Path)
if([IO.File]::Exists($target)){throw 'A local account already exists.'}
$salt=[byte[]]::new(16)
$profile=[byte[]]::new(32)
$rng=[Security.Cryptography.RandomNumberGenerator]::Create()
try{$rng.GetBytes($salt);$rng.GetBytes($profile)}finally{$rng.Dispose()}
$secretPtr=[Runtime.InteropServices.Marshal]::SecureStringToBSTR($Password)
try{
    $chars=[char[]]::new($Password.Length)
    [Runtime.InteropServices.Marshal]::Copy($secretPtr,$chars,0,$chars.Length)
    if($chars -contains [char]10 -or $chars -contains [char]13){throw 'Password must be on one line.'}
    $bytes=[Text.Encoding]::UTF8.GetBytes($chars)
    $kdf=[Security.Cryptography.Rfc2898DeriveBytes]::new($bytes,$salt,600000,[Security.Cryptography.HashAlgorithmName]::SHA256)
    try{$verifier=$kdf.GetBytes(32)}finally{$kdf.Dispose()}
}finally{
    [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($secretPtr)
    if($chars){[Array]::Clear($chars,0,$chars.Length)}
    if($bytes){[Array]::Clear($bytes,0,$bytes.Length)}
}
$record=@{
    username=$Username
    profile=([BitConverter]::ToString($profile)).Replace('-','').ToLowerInvariant()
    kg=$Kg
    cm=$Cm
    salt=[Convert]::ToBase64String($salt)
    verifier=[Convert]::ToBase64String($verifier)
} | ConvertTo-Json -Compress
$utf=[Text.Encoding]::UTF8
$encrypted=[Security.Cryptography.ProtectedData]::Protect($utf.GetBytes($record),$utf.GetBytes('DRIV/local-user/v1'),'CurrentUser')
$null=[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
$tmp=$target+'.'+[Guid]::NewGuid().ToString('N')+'.tmp'
try{
    [IO.File]::WriteAllBytes($tmp,$encrypted)
    [IO.File]::Move($tmp,$target)
}finally{[IO.File]::Delete($tmp)}
