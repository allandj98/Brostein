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
    $null=New-Item -ItemType Directory -Force -Path "$temp\DRIV-Start\Modell"
    $icon="$root\DRIV-Start\Modell\DRIV.ico"
    Copy-Item -LiteralPath $icon -Destination "$temp\DRIV-Start\Modell"
    Invoke-Generation Hub
    $gameIcon="$temp\hub\Project\Build\Windows\Application.ico"
    if((Get-FileHash -LiteralPath $gameIcon).Hash -ne (Get-FileHash -LiteralPath $icon).Hash){
        throw 'Unreal and launcher icons differ'
    }
    Invoke-Generation Service
    if(Test-Path -LiteralPath "$temp\hub\Project\Source\DrivOslo\Island"){throw 'Unexpected archived world in Norway build'}
    foreach($file in 'DrivRide.cpp','Kong\KongDrivRide.cpp'){
        $ride=[IO.File]::ReadAllText("$temp\hub\Project\Source\DrivOslo\$file")
        if(!$ride.Contains('DrivHub::Leave();')){throw "Missing hub exit in $file"}
    }
    $tours=Get-ChildItem "$temp\out" -Recurse -Filter Turdata.cs
    if(![IO.File]::ReadAllText($tours.FullName).Contains('SaveRideProgress(')){throw 'Missing ride progress'}
    $counts=@{'DRIV-Beta'=9; 'DRIV-Kongsveien'=10}
    foreach($world in $counts.Keys){
        Test-Marker Hub "$world\Source\DrivOslo\DrivRide.cpp" 'FPlatformMisc::RequestExit(false);' $counts[$world]
    }
    Test-Marker Hub 'DRIV-Kongsveien\Source\DrivOslo\DrivGameMode.h' '#include "DrivGameMode.generated.h"' 1
    Test-Marker Hub 'DRIV-Beta\Source\DrivOslo\DrivGameMode.cpp' 'FCommandLine::Get()' 17
    Test-Marker Hub 'DRIV-Beta\Source\DrivOslo\DrivRide.cpp' 'FCommandLine::Get()' 23
    Test-Marker Service 'DRIV-Start\Karriere.cs' '    internal bool Record(string session,' 2
    Test-Marker Service 'DRIV-Start\Turdata.cs' '    void RecoverRides()' 1
    Test-Marker Service 'DRIV-Start\Data.cs' 'internal double Kg=90;' 1

    # A removed input and a renamed input must not silently survive a rebuild.
    $module="$temp\hub\Project\Source\DrivOslo"
    $probe="$build\Hub\Before.cpp"
    $worldProbe="$temp\DRIV-Kongsveien\Source\DrivOslo\Probe.h"
    [IO.File]::WriteAllText($probe,'// rename')
    [IO.File]::WriteAllText($worldProbe,'// delete')
    Invoke-Generation Hub
    Rename-Item -LiteralPath $probe -NewName After.cpp
    Remove-Item -LiteralPath $worldProbe
    [IO.File]::WriteAllText("$module\User.cpp",'// private')
    $message=''
    try { Invoke-Generation Hub } catch { $message=$_.Exception.Message }
    foreach($name in 'Before.cpp','Kong\KongProbe.h','User.cpp'){
        if(!$message.Contains("$module\$name")){throw "Missing stale file $name in [$message]"}
    }
    if([IO.File]::ReadAllText("$module\User.cpp") -ne '// private'){throw 'User file changed'}

    & "$build\Build-Hub.ps1" -GenerateOnly -Work "$temp\clean"
    function Get-Tree($dir){
        Get-ChildItem -LiteralPath $dir -File -Recurse | ForEach-Object {
            $_.FullName.Substring($dir.Length+1) + ' ' + (Get-FileHash -LiteralPath $_.FullName).Hash
        }
    }
    $clean=Get-Tree "$temp\clean\Project\Source\DrivOslo"
    $reused=Get-Tree $module
    $diff=@(Compare-Object $clean $reused)
    if($diff.Count -ne 3 -or ($diff | Where-Object SideIndicator -ne '=>')){
        throw "Unexpected differences from clean generation: $diff"
    }
    Write-Host 'PASS clean vs reused source tree after rename and deletion'
} finally {
    if(Test-Path -LiteralPath $temp){Remove-Item -LiteralPath $temp -Recurse -Force}
}
