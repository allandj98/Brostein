# Assemble the large source inputs without overwriting local work.
[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$parts=[ordered]@{
    'DRIV-Beta/Content/DrivData/calpe-relief.bin'=10
    'DRIV-Beta/Content/DrivData/calpecosta-places.bin'=2
    'DRIV-Beta/Content/DrivData/calperates-places.bin'=2
    'DRIV-Beta/Content/DrivData/calpevall-places.bin'=2
    'DRIV-Beta/Route/Atlas/Maps/belgia.dmap'=5
    'DRIV-Beta/Route/Atlas/Maps/calpe.dmap'=2
    'DRIV-Beta/Route/Atlas/Maps/oslo.dmap'=3
    'DRIV-Beta/Route/HamarSpania/hamar-gasbu.bin.gz'=2
}
$manifest=Get-Content -LiteralPath "$PSScriptRoot\Test-RouteData.py" -Encoding UTF8
foreach($name in $parts.Keys){
    $pattern='^([0-9a-f]{64})  '+[regex]::Escape($name)+'$'
    $entries=@($manifest -match $pattern)
    if($entries.Count -ne 1){throw "Missing or ambiguous digest for $name"}
    $expected=$entries[0].Substring(0,64)
    $target=Join-Path $root $name
    if([IO.File]::Exists($target)){
        if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $expected){
            throw "Local data differs. Save or move $target before joining parts."
        }
        continue
    }
    $temp=$target+'.'+[guid]::NewGuid().ToString('N')+'.tmp'
    try{
        $output=[IO.File]::Open($temp,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
        try{
            for($i=1;$i -le $parts[$name];$i++){
                $source=[IO.File]::OpenRead($target+('.part{0:D2}' -f $i))
                try{$source.CopyTo($output)}finally{$source.Dispose()}
            }
        }finally{$output.Dispose()}
        if((Get-FileHash -LiteralPath $temp -Algorithm SHA256).Hash -ne $expected){
            throw "Invalid source parts for $name"
        }
        [IO.File]::Move($temp,$target)
    }finally{
        if([IO.File]::Exists($temp)){Remove-Item -LiteralPath $temp -Force}
    }
}
