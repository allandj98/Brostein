[CmdletBinding()]
param([string]$Destination)
$ErrorActionPreference='Stop'
& "$PSScriptRoot\Join-RouteData.ps1"
$beta=Join-Path (Split-Path $PSScriptRoot) 'DRIV-Beta'
$archives=Join-Path $beta 'Route/HamarSpania'
$editor=Join-Path $beta 'Content/DrivData'
if(!$Destination){$Destination=$editor}
$folder=[IO.Directory]::CreateDirectory($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)).FullName
$expected=[ordered]@{
    'hamar-gasbu'       = '861D0D0AB0421693D4EB45127DFD699D2D6DAC858CFC1CFC62983D51807BAA44'
    'gasbu-arena'       = 'EEAAC654D024CD886569FB7510127DC9E7105E65075F305A24F563E00F0FA55A'
    'hamar-tangen'      = '7E6E32D89D232D4485B359C51047E131DCD418EC0955A7157B650C5CE01C9B0F'
    'torrox-competa-green' = 'E7F86A7C27CA793BADB92AE473F1193C1FF75C6201E0AAC78108AA5B9B9C9B60'
    'torrox-competa-places' = 'C371F419997B2EED653CD8B15495BF5F514B6B920B25CB6B610EAB43678BED07'
    'torrox-competa' = '721ACE1691F7AE0FF935F55D1A684019E9C4449FB9062224BF50AE95578C3698'
    'torrox-frigiliana-green' = '470F451EEB972DFF34F3D6540FBE9D97CD23F612E25E6FC8F1A0CFA1C945895A'
    'torrox-frigiliana-places' = '58F980BD1CF939A547649C658169E73EE61B33127084F3DF3D7D7BE4ED1C06CC'
    'torrox-frigiliana' = '40E49490DD385474E51886D62D40F998ACDDB50384C04FAFBF20187D0826A98D'
    'torrox-gran-vuelta-green' = '1ECF76F00B45E4FDADC09CFD50076861F8C18C102C8F9B30CC9381987F828351'
    'torrox-gran-vuelta-places' = 'C48B744DD80F78198C261DA78B84299617F686E43D6B32551C3318CB6F82AE43'
    'torrox-gran-vuelta' = 'A4AFBA90BBB539C293945EB3C94E5F5F150E10C89AAC64080AC3E413C0B7BAE1'
    'torrox-relief' = 'E54C39B34B569B4BA8E81E25651188178445964D569C6860CBE4E15681AED8CD'
}
foreach($id in $expected.Keys){
    $target=Join-Path $folder "$id.bin"
    $archive=Join-Path $archives "$id.bin.gz"
    if([IO.File]::Exists($target)){
        if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -eq $expected[$id]){continue}
        if($folder -eq [IO.Path]::GetFullPath($editor)){throw "Local course data differs. Save or move $target before expanding."}
    }
    # Validate the entire stream before replacing an older staged version.
    $temp=$target+'.'+[guid]::NewGuid().ToString('N')+'.tmp'
    try{
        $source=[IO.File]::OpenRead($archive)
        try{
            $gzip=[IO.Compression.GZipStream]::new($source,[IO.Compression.CompressionMode]::Decompress)
            try{
                $stream=[IO.File]::Open($temp,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
                try{$gzip.CopyTo($stream)}finally{$stream.Dispose()}
            }finally{$gzip.Dispose()}
        }finally{$source.Dispose()}
        if((Get-FileHash -LiteralPath $temp -Algorithm SHA256).Hash -ne $expected[$id]){throw "Invalid course archive $archive"}
        if([IO.File]::Exists($target)){[IO.File]::Replace($temp,$target,[NullString]::Value)}
        else{[IO.File]::Move($temp,$target)}
    }finally{
        if([IO.File]::Exists($temp)){Remove-Item -LiteralPath $temp -Force}
    }
}
