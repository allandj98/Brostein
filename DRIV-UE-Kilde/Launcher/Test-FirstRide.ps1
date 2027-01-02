[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
[ValidatePattern('^U4(-[a-f0-9]{32})?$')][string]$Slot,
[ValidateSet('Direct','Cmd','Desktop')][string]$Entry='Direct',
[ValidatePattern('^[a-z0-9_-]+$')][string]$Course='ghettodromen',
[switch]$Reopen,[switch]$Guest,[switch]$Legacy,[switch]$FullTryvann,
[ValidateRange(640,7680)][int]$Width=1920,[ValidateRange(480,4320)][int]$Height=1080)
$ErrorActionPreference='Stop'
if($FullTryvann){
    if($PSBoundParameters.ContainsKey('Course') -and $Course -ne 'tryvann'){throw 'FullTryvann requires tryvann.'}
    $Course='tryvann'
}
$root=(Resolve-Path -LiteralPath $Output).Path
$pointer=Join-Path $root 'DRIV-Spill\active-u4.json'
$version=$null
if(Test-Path -LiteralPath $pointer){
    $active=Get-Content -LiteralPath $pointer -Raw -Encoding UTF8 | ConvertFrom-Json
    if($active.pending -or $active.slot -cnotmatch '^U4(-[a-f0-9]{32})?$' -or !$active.installed){throw 'Invalid or pending installation.'}
    if($Slot -and $Slot -ne $active.slot){throw 'Requested slot is not active.'}
    $Slot=$active.slot
    $version=$active.installed
}elseif(!$Slot){$Slot='U4'}
$slotPath="$root\DRIV-Spill\$Slot"
$expected=Join-Path $slotPath 'Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe'
$fileVersion=(Get-Item -LiteralPath $expected).VersionInfo.FileVersion
if($version -and [version]$version -ge [version]'0.5.0.0' -and $fileVersion -ne $version){throw 'Installed version differs from Unreal.'}
$hash=(Get-FileHash -LiteralPath $expected).Hash
$branded=(!$Legacy -and (Test-Path -LiteralPath "$root\Brostein.exe" -PathType Leaf))
$exe=if($branded){"$root\Brostein.exe"}else{"$root\DRIV-Unreal.exe"}
if($Entry -eq 'Desktop'){
    $desktop=[Environment]::GetFolderPath('Desktop')
    $lnk=if(!$Legacy -and (Test-Path -LiteralPath "$desktop\Brostein.lnk")){"$desktop\Brostein.lnk"}else{"$desktop\DRIV.lnk"}
    if(!(Test-Path -LiteralPath $lnk -PathType Leaf)){throw 'Desktop shortcut is missing.'}
    $shortcut=(New-Object -ComObject WScript.Shell).CreateShortcut($lnk)
    if($shortcut.Arguments -or $shortcut.TargetPath -notin "$root\Brostein.exe","$root\DRIV-Unreal.exe","$root\DRIV-Start\DRIV.exe"){throw 'Shortcut target changed'}
    $exe=$shortcut.TargetPath
}
if($Entry -eq 'Cmd'){$exe=if($branded){"$root\Start-Brostein.cmd"}else{"$root\Start-DRIV.cmd"}}
if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw "Missing entry point $exe"}
$work=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Work)
if(($work+'\').StartsWith($root.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Use a test directory outside the installation.'}
# The .NET Framework diary still needs space for nested session and export paths.
$qa=Join-Path $work "First-$Entry-$([Guid]::NewGuid().ToString('N').Substring(0,8))"
if($qa.Length -gt 64 -or (Test-Path -LiteralPath $qa)){throw 'Use a shorter, unused QA path.'}
$utf=[Text.UTF8Encoding]::new($false)
$null=[IO.Directory]::CreateDirectory("$qa\User")
$qaHome=[IO.Directory]::CreateDirectory("$qa\StandaloneQA").FullName
$before=$env:DRIV_QA_HOME
$env:DRIV_QA_HOME=$qaHome
function Run-Ride([string[]]$plan){
    [IO.File]::WriteAllText("$qa\qa.local",'1',$utf)
    [IO.File]::WriteAllLines("$qa\plan.txt",$plan,$utf)
    if((Test-Path -LiteralPath "$slotPath\.mounted") -or (Get-Process -Name 'DrivOslo-Win64-Shipping' -ErrorAction Ignore)){throw 'A ride is already open.'}
    $options="--route=$Course --select=1 -ResX=$Width -ResY=$Height -RenderOffscreen -DrivHubTest=""$qa"" -UserDir=""$qa\User"" -nosound -unattended -NoCrashDialog"
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $launchTime=Get-Date
    $proc=Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory (Split-Path $exe) -WindowStyle Hidden -PassThru
    $game=$null;$peak=0L;$moving=0;$last=''
    while($clock.Elapsed.TotalSeconds -lt 210){
        if(!$game -and (Test-Path "$qa\parent.pid")){
            $n=[IO.File]::ReadAllText("$qa\parent.pid").Trim()
            if($n -match '^\d+$'){
                $candidate=Get-Process -Id ([int]$n) -ErrorAction SilentlyContinue
                if($candidate -and $candidate.Path -eq $expected -and $candidate.StartTime -ge $launchTime){
                    $game=$candidate
                    $running=$game.MainModule.FileVersionInfo.FileVersion
                    Write-Host "PATH $($game.Path) $running"
                    if($running -ne $fileVersion){throw 'Unexpected running Unreal version.'}
                }
            }
        }
        if($game){
            if($game.HasExited){break}
            $game.Refresh();$peak=[Math]::Max($peak,$game.WorkingSet64)
        }elseif($proc.HasExited -and $Entry -notin 'Cmd','Desktop'){break}
        if([IO.File]::Exists("$qa\last.txt")){
            try{$step=[IO.File]::ReadAllText("$qa\last.txt")}catch{continue}
            if($step -ne $last){
                $last=$step
                if($step -match ' ride-plan'){$moving=$clock.Elapsed.TotalSeconds}
                Write-Host ("{0:n2} {1}" -f $clock.Elapsed.TotalSeconds,$step)
            }
        }
        Start-Sleep -Milliseconds 160
    }
    if($game -and !$game.HasExited){$game.Kill();throw "Isolated test timed out $qa"}
    if(!$proc.WaitForExit(15000)){throw 'Test did not close'}
    if(!$game -or !(Test-Path "$qa\done.txt") -or $proc.ExitCode -or (Test-Path "$qa\missing.txt")){throw "Failed $Entry $qa $last"}
    $data=Get-Content "$qa\state.json" -Raw -Encoding UTF8 | ConvertFrom-Json
    if($data.error -or $data.riding -or $data.diaryManual.Count -ne 1 -or $data.diaryTrainer.Count -or
        ($FullTryvann -and $data.diaryManual[0].route -ne 'tryvann')){throw "Unexpected diary $qa"}
    if((Get-FileHash $expected).Hash -ne $hash){throw "Build changed"}
    Write-Host "PASS $Entry $hash $qa $Course 251W manual, first ride signal $moving s, peak $peak B"
}
try{
    if($Guest){$login=@('ready','shot Login','click guest','in')}
    else{
        $secret=[Guid]::NewGuid().ToString('N').Substring(0,16)
        & "$PSScriptRoot\..\Service\New-LocalProfile.ps1" -Username RideTest -Kg 90 -Path "$qaHome\local-user.dat" -Password (ConvertTo-SecureString -AsPlainText -Force -String $secret)
        $login=@('ready','shot Login','click password',("input "+$secret),'click keep','click localLogin','in')
    }
    $ride=$login+@('click watts','input 251','click manual','route-plan','click start','act skip','road','ride-plan','pedal 260','tick','shot OnRoad','finish','wait','act journal','shot Diary')
    if($FullTryvann){
        $ride=$login+@('shot Home','click watts','input 251','click manual','route-plan','route-index','shot Routes',
            'click start','road','ride-plan','sky50 14 0 0','pedal 260','tick','tick','shot HUD',
            'pedal 2350','station 2350 2420','tick','tick','shot Hill',
            'pedal 5700','station 5700 5800','tick','tick','shot Summit',
            'pedal 6098','station 5880 5960','tick','shot Finish','finish','wait','tick',
            'shot Summary','act journal','shot Diary')
    }
    Run-Ride $ride
    $seen=Get-Content "$qa\menu-*.txt" -First 1 | Select-Object -First 1
    if(!$seen.StartsWith($Course+'|')){throw "Wrong course $seen"}
    [IO.File]::WriteAllText("$qa\plan.txt",'')
    if($Reopen -and !$Guest){
        foreach($file in 'last.txt','done.txt','state.json','parent.pid','command.json','plan.txt'){
            if(Test-Path "$qa\$file"){Move-Item -LiteralPath "$qa\$file" -Destination "$qa\$file.first"}
        }
        Run-Ride @('ready','in','act journal','shot Saved')
    }
}finally{
    $env:DRIV_QA_HOME=$before
    if(Test-Path "$qa\plan.txt"){[IO.File]::WriteAllText("$qa\plan.txt",'')}
}
