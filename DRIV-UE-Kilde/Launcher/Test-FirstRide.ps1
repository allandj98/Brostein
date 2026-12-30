[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
[string]$Slot='U4',[ValidateSet('Direct','Cmd','Desktop')][string]$Entry='Direct',
[string]$Course='ghettodromen',[switch]$Reopen,[switch]$Guest)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Output).Path
$exe=Join-Path $root 'DRIV-Unreal.exe'
$slotPath="$root\DRIV-Spill\$Slot"
$expected=Join-Path $slotPath 'Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe'
$hash=(Get-FileHash -LiteralPath $expected).Hash
$work=[IO.Directory]::CreateDirectory($Work).FullName
$qa=[IO.Directory]::CreateDirectory("$work\First-$Entry-$([Guid]::NewGuid().ToString('N').Substring(0,8))").FullName
$utf=[Text.UTF8Encoding]::new($false)
$null=[IO.Directory]::CreateDirectory("$qa\User")
$qaHome=[IO.Directory]::CreateDirectory("$qa\StandaloneQA").FullName
if($Entry -eq 'Desktop'){
    $lnk=Join-Path ([Environment]::GetFolderPath('Desktop')) 'DRIV.lnk'
    $shortcut=(New-Object -ComObject WScript.Shell).CreateShortcut($lnk)
    if($shortcut.Arguments -or $shortcut.TargetPath -notin $exe,"$root\DRIV-Start\DRIV.exe"){throw 'Shortcut target changed'}
    $exe=$shortcut.TargetPath
}
if($Entry -eq 'Cmd'){$exe=Join-Path $root 'Start-DRIV.cmd'}
$before=$env:DRIV_QA_HOME
$env:DRIV_QA_HOME=$qaHome
function Run-Ride([string[]]$plan){
    [IO.File]::WriteAllText("$qa\qa.local",'1',$utf)
    [IO.File]::WriteAllLines("$qa\plan.txt",$plan,$utf)
    $options="--route=$Course --select=1 -RenderOffscreen -DrivHubTest=""$qa"" -UserDir=""$qa\User"" -nosound -unattended -NoCrashDialog"
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $proc=Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory (Split-Path $exe) -WindowStyle Hidden -PassThru
    $game=$null;$peak=0L;$moving=0;$last=''
    while($clock.Elapsed.TotalSeconds -lt 210){
        if(!$game -and (Test-Path "$qa\parent.pid")){
            $n=[IO.File]::ReadAllText("$qa\parent.pid").Trim()
            if($n -match '^\d+$'){
                $candidate=Get-Process -Id ([int]$n) -ErrorAction SilentlyContinue
                if($candidate -and $candidate.Path -eq $expected){$game=$candidate}
            }
        }
        if($game){
            if($game.HasExited){break}
            $game.Refresh();$peak=[Math]::Max($peak,$game.WorkingSet64)
        }elseif($proc.HasExited -and $Entry -ne 'Cmd'){break}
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
    if($data.error -or $data.riding -or $data.diaryManual.Count -ne 1 -or $data.diaryTrainer.Count){throw "Unexpected diary $qa"}
    if((Get-FileHash $expected).Hash -ne $hash){throw "Build changed"}
    Write-Host "PASS $Entry $hash $qa $Course 251W manual, first ride signal $moving s, peak $peak B"
}
try{
    if($Guest){$login=@('ready','click guest','in')}
    else{
        $secret=[Guid]::NewGuid().ToString('N').Substring(0,16)
        & "$PSScriptRoot\..\Service\New-LocalProfile.ps1" -Username RideTest -Kg 90 -Path "$qaHome\local-user.dat" -Password (ConvertTo-SecureString -AsPlainText -Force -String $secret)
        $login=@('ready','click password',("input "+$secret),'click keep','click localLogin','in')
    }
    $ride=$login+@('click watts','input 251','click manual','route-plan','click start','act skip','road','ride-plan','pedal 260','tick','shot OnRoad','finish','wait','act journal','shot Diary')
    Run-Ride $ride
    $seen=Get-Content "$qa\menu-*.txt" -First 1
    if(!$seen.StartsWith($Course+'|')){throw "Wrong course $seen"}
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
