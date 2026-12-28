[CmdletBinding()]
param([string]$Destination)
$ErrorActionPreference='Stop'
$source=Join-Path (Split-Path $PSScriptRoot) 'DRIV-Beta/Content/DrivData'
if(!$Destination){$Destination=$source}
$target=Join-Path $Destination 'kopparen-land.bin'
$inputFile=Join-Path $source 'kopparen-land.bin.gz'
$file=[IO.File]::OpenRead($inputFile)
try{
    $gzip=[IO.Compression.GZipStream]::new($file,[IO.Compression.CompressionMode]::Decompress)
    $stream=[IO.MemoryStream]::new()
    try{
        $gzip.CopyTo($stream)
        if($stream.Length -lt 20 -or [BitConverter]::ToUInt32($stream.GetBuffer(),0) -ne 0x314e5346){
            throw 'Unexpected Kopparen terrain format.'
        }
        [IO.File]::WriteAllBytes($target,$stream.ToArray())
    }finally{ $stream.Dispose(); $gzip.Dispose() }
}finally{ $file.Dispose() }
