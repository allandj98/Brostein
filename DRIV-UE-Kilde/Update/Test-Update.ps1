# This test never touches the live game, the Start menu, user profiles or a remote server.
[CmdletBinding()]
param([string]$WorkRoot=[IO.Path]::GetTempPath(),[string]$Python='python')
$ErrorActionPreference='Stop'
$work=Join-Path ($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($WorkRoot)) ('test-'+[guid]::NewGuid().ToString('N').Substring(0,8))
Write-Host "Test directory $work"
$null=[IO.Directory]::CreateDirectory($work)
[IO.File]::WriteAllText("$work\FixtureRelease.cs",'internal static class Release { internal const string Anchor=""; }')
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /main:OriginTests /codepage:65001 /r:System.Drawing.dll /r:System.Windows.Forms.dll /r:System.Web.Extensions.dll "/out:$work\Origins.exe" "$PSScriptRoot\Test-Origins.cs" "$PSScriptRoot\Download.cs" "$PSScriptRoot\Manifest.cs" "$PSScriptRoot\Trust.cs" "$work\FixtureRelease.cs"
if($LASTEXITCODE){throw 'Could not compile update origin test'}
& "$work\Origins.exe"
if($LASTEXITCODE){throw 'Bad update addresses'}
$root="$work\Portable"
$assets="$root\DRIV-Spill\U4"
$hub="$assets\Worlds\DRIV-Beta\DrivOslo"
$key="$work\qa.key"
& "$PSScriptRoot\New-Key.ps1" -PrivateKey $key -PublicKey "$work\qa.pub"
$seed='starter'
$hash=[BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([Text.Encoding]::ASCII.GetBytes($seed))).Replace('-','').ToLowerInvariant()
$paths=@(
    "$root\DRIV.txt","$assets\Service\Service.exe","$assets\Service\Utstyr.csv",
    "$hub\Content\Paks\DrivOslo-Windows.pak","$hub\Content\Paks\DrivOslo-Windows.ucas","$hub\Content\Paks\DrivOslo-Windows.utoc",
    "$hub\Content\Rides\RoutePhotos\oslo-3-kings-1.jpg","$hub\Content\Rides\RoutePhotos\oslo-spesial-2.jpg",
    "$assets\catalog.json","$assets\routes.txt","$assets\Seed\$hash","$assets\message.txt"
)
foreach($path in $paths){
    $null=[IO.Directory]::CreateDirectory((Split-Path $path))
    [IO.File]::WriteAllText($path,$seed)
}
[IO.File]::WriteAllText("$assets\catalog.json",'{"minGame":"0.4.0.0","maxGame":"0.4.99.99","packages":[],"routes":[]}')
& "$PSScriptRoot\Sign.ps1" -Path "$assets\catalog.json" -PrivateKey $key
[IO.File]::WriteAllText("$work\Fixture.cs",@"
using System;
using System.Threading;
using System.IO;
internal class Fixture {
    static int Main(string[] args){
        if (Array.IndexOf(args,"--hold")>=0){Thread.Sleep(30000);return 0;}
        if (File.Exists("bad.txt")) return 2;
        string report=Environment.GetEnvironmentVariable("DRIV_FIXTURE");
        File.WriteAllLines(report,new[]{
            Environment.GetEnvironmentVariable("DRIV_RELEASE_VERSION"),
            Environment.GetEnvironmentVariable("DRIV_UPDATE_STATUS"),
            Environment.CurrentDirectory,String.Join("|",args)
        });
        File.WriteAllText(Environment.GetEnvironmentVariable("DRIV_READY_FILE"),"ready");
        if (File.Exists("game-failure.txt")) {
            File.WriteAllText(Environment.GetEnvironmentVariable("DRIV_BAD_GAME_FILE"),"failed");
            return 3;
        }
        return 0;
    }
}
"@)
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /target:winexe /nologo /optimize+ "/out:$assets\Launcher.exe" "$work\Fixture.cs"
if($LASTEXITCODE){throw 'Fixture compile failed.'}
$null=[IO.Directory]::CreateDirectory("$hub\Binaries\Win64")
Copy-Item "$assets\Launcher.exe" "$hub\Binaries\Win64\DrivOslo-Win64-Shipping.exe"
# The synthetic launcher is managed code. Feed the packaging test isolated
# byte fixtures instead of copying an installed Visual Studio runtime.
$fixtureRuntime=Join-Path $work 'Runtime'
$null=[IO.Directory]::CreateDirectory($fixtureRuntime)
foreach($file in 'msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll'){
    [IO.File]::WriteAllText((Join-Path $fixtureRuntime $file),$seed)
}
& "$PSScriptRoot\Build.ps1" -Output $root -PublicKey "$work\qa.pub" -Runtime $fixtureRuntime
& "$PSScriptRoot\..\Installer\Build.ps1" -Source $root -WorkRoot "$work\Installer" -Output "$work\Setup" -Version 0.4.0.0
[IO.File]::WriteAllText("$assets\message.txt",'a' * 300000)
& "$PSScriptRoot\New-Release.ps1" -Source $assets -Output "$work\good" -PrivateKey $key -Version 0.4.1.0 -Channel stable -Notes 'Updated file'
[IO.File]::WriteAllText("$assets\bad.txt",'startup failure')
& "$PSScriptRoot\New-Release.ps1" -Source $assets -Output "$work\bad" -PrivateKey $key -Version 0.4.2.0 -Channel stable -Notes 'Rejected startup'
[IO.File]::Move("$assets\bad.txt","$assets\game-failure.txt")
& "$PSScriptRoot\New-Release.ps1" -Source $assets -Output "$work\crash" -PrivateKey $key -Version 0.4.3.0 -Channel stable -Notes 'Rejected game'
foreach($test in 'old','wrong','limit','escape'){
    $null=[IO.Directory]::CreateDirectory("$work\$test")
    $copy=Get-Content "$work\good\stable.json" -Raw | ConvertFrom-Json
    if($test -eq 'old'){$copy.version='0.3.9.0'}
    if($test -eq 'wrong'){$copy.channel='beta'}
    if($test -eq 'limit'){
        $copy.size+=[long]100TB
        $copy.files[0].size+=[long]100TB
    }
    if($test -eq 'escape'){$copy.files[0].path='../outside.txt'}
    [IO.File]::WriteAllText("$work\$test\stable.json",($copy|ConvertTo-Json -Depth 6 -Compress))
    & "$PSScriptRoot\Sign.ps1" -Path "$work\$test\stable.json" -PrivateKey $key
}
& $Python "$PSScriptRoot\test_update.py" $work
if($LASTEXITCODE){throw 'Bootstrap tests failed.'}

# Exercise the actual 0.5 trust path separately from the legacy upgrade fixture.
# Only the selected local channel is embedded. Neither one is ever published.
[IO.File]::Delete("$assets\game-failure.txt")
[IO.File]::WriteAllText("$assets\catalog.json",'{"minGame":"0.5.0.0","maxGame":"0.5.99.99","packages":[],"routes":[]}')
& "$PSScriptRoot\Sign.ps1" -Path "$assets\catalog.json" -PrivateKey $key
foreach($channel in 'development','beta'){
    $feed="$work\base-$channel"
    & "$PSScriptRoot\New-Release.ps1" -Source $assets -Output $feed -PrivateKey $key -Version 0.5.0.0 -Channel $channel -Notes 'Verified base'
    & "$PSScriptRoot\Build.ps1" -Output $root -PublicKey "$work\qa.pub" -Version 0.5.0.0 -Channel $channel -BaseManifest "$feed\$channel.json"
    function Assert-BrosteinBase([int]$Expected) {
        foreach($entry in 'DRIV-Unreal.exe','Brostein.exe','Start-DRIV.cmd','Start-Brostein.cmd'){
            if($entry.EndsWith('.cmd')){
                $p=Start-Process -FilePath $env:ComSpec -WorkingDirectory $root -ArgumentList "/d /c $entry --check" -WindowStyle Hidden -PassThru
            }else{
                $p=Start-Process -FilePath "$root\$entry" -ArgumentList '--check' -WindowStyle Hidden -PassThru
            }
            if(!$p.WaitForExit(30000) -or $p.ExitCode -ne $Expected){throw "Unexpected $entry check for $channel, expected $Expected"}
        }
    }
    Assert-BrosteinBase 0
    $good=[IO.File]::ReadAllBytes("$assets\message.txt")
    try{
        [IO.File]::WriteAllText("$assets\message.txt","modified")
        Assert-BrosteinBase 3
    }finally{[IO.File]::WriteAllBytes("$assets\message.txt",$good)}
    Assert-BrosteinBase 0
    Write-Host "PASS $channel signed base checks and corruption detection"
}
