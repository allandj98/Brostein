$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$temp=Join-Path ([IO.Path]::GetTempPath()) ("driv-"+[guid]::NewGuid().ToString('N'))
$build="$temp\DRIV-UE-Kilde"

function Invoke-Generation([string]$Target){
    if($Target -eq 'Service'){
        & "$build\Service\Build.ps1" -Standalone -GenerateOnly -BuildRoot "$temp\out" -Destination "$temp\app"
    }else{
        & "$build\Build-Hub.ps1" -GenerateOnly -Work "$temp\hub"
    }
}

function Test-Marker($Target,$Relative,$Marker,$Count){
    $path=Join-Path $temp $Relative
    $original=[IO.File]::ReadAllText($path)
    $index=$original.IndexOf($Marker,[StringComparison]::Ordinal)
    if($index -lt 0){throw "Bad test marker in $path"}
    try {
        foreach($delta in -1,1){
            $changed=if($delta -lt 0){$original.Remove($index,$Marker.Length)}else{$original.Insert($index,$Marker)}
            [IO.File]::WriteAllText($path,$changed)
            $errorText=''
            try { Invoke-Generation $Target } catch { $errorText=$_.Exception.Message }
            $expected="rule [$Marker] expected $Count, found $($Count+$delta)"
            if(!$errorText.Contains((Split-Path $path -Leaf)) -or !$errorText.Contains($expected)){
                throw "$Relative - wanted $expected, got [$errorText]"
            }
            Write-Host "PASS $Relative $expected"
        }
    } finally { [IO.File]::WriteAllText($path,$original) }
}

try {
    foreach($dir in 'DRIV-Beta\Source\DrivOslo','DRIV-Kongsveien\Source\DrivOslo','Solara\Source\DrivOslo',
                     'DRIV-UE-Kilde','DRIV-UE-Kilde\Hub','DRIV-UE-Kilde\Service','DRIV-Start','DRIV-Beta\Bridge'){
        $null=New-Item -ItemType Directory -Force -Path "$temp\$dir"
        Get-ChildItem "$root\$dir" -File | Where-Object { $_.Extension -in '.h','.inl','.cpp','.cs','.ps1' } |
            Copy-Item -Destination "$temp\$dir"
    }
    Invoke-Generation Hub
    Invoke-Generation Service
    foreach($file in 'DrivRide.cpp','Kong\KongDrivRide.cpp','Island\IslandDrivRide.cpp'){
        $ride=[IO.File]::ReadAllText("$temp\hub\Project\Source\DrivOslo\$file")
        if(!$ride.Contains('DrivHub::Leave();')){throw "Missing hub exit in $file"}
    }
    $tours=Get-ChildItem "$temp\out" -Recurse -Filter Turdata.cs
    if(![IO.File]::ReadAllText($tours.FullName).Contains('SaveRideProgress(')){throw 'Missing ride progress'}
    $counts=@{'DRIV-Beta'=9; 'DRIV-Kongsveien'=10; Solara=3}
    foreach($world in $counts.Keys){
        Test-Marker Hub "$world\Source\DrivOslo\DrivRide.cpp" 'FPlatformMisc::RequestExit(false);' $counts[$world]
    }
    Test-Marker Hub 'Solara\Source\DrivOslo\DrivGameMode.h' '#include "DrivGameMode.generated.h"' 1
    Test-Marker Service 'DRIV-Start\Karriere.cs' '    internal bool Record(string session,' 2
    Test-Marker Service 'DRIV-Start\Turdata.cs' '    void RecoverRides()' 1
    Test-Marker Service 'DRIV-Start\Data.cs' 'internal double Kg=90;' 1
} finally {
    if(Test-Path -LiteralPath $temp){Remove-Item -LiteralPath $temp -Recurse -Force}
}
