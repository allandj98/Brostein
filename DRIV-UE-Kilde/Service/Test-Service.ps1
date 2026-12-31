[CmdletBinding()]
param(
    [string]$Package='C:\workspace\DrivUEApp',
    [string[]]$Probe=@(),
    [string]$QaRoot='C:\workspace\DrivUEService',
    [switch]$WithSummary,
    # Emulate the hub's IPC messages and receipts. No Unreal process is launched.
    [switch]$InProcess
)
$ErrorActionPreference='Stop'
$qa=Join-Path $QaRoot ('ServiceTest-'+[guid]::NewGuid().ToString('N').Substring(0,8))
$null=New-Item -ItemType Directory -Force -Path $qa
Write-Host "Isolated service QA $qa"
$exe=Join-Path $Package 'Service\Service.exe'
$utf=[Text.UTF8Encoding]::new($false)
[IO.File]::WriteAllText("$qa\qa.local",'',$utf)
[IO.File]::WriteAllText("$qa\parent.pid",[string]$PID,$utf)
function Get-ServiceState {
    # Allow the game's state publisher to finish replacing its last snapshot.
    for($i=0;;$i++){
        try{$script:state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json;return}
        catch{if($i -ge 7){throw};Start-Sleep -Milliseconds 30}
    }
}
function Wait-ServiceState([int]$Seconds=22){
    $end=(Get-Date).AddSeconds($Seconds)
    while(!(Test-Path "$qa\state.json") -or (Test-Path "$qa\command.json")){
        if($process.HasExited -or (Get-Date) -gt $end){
            if(Test-Path "$qa\service-error.txt"){Get-Content "$qa\service-error.txt" | Write-Host}
            throw "IPC timeout or process exit ($($process.ExitCode))"
        }
        Start-Sleep -Milliseconds 65
    }
    Get-ServiceState
}
function Start-TestServer {
    if(Test-Path "$qa\state.json"){Remove-Item -LiteralPath "$qa\state.json"}
    $script:process=Start-Process -WindowStyle Hidden -FilePath $exe -ArgumentList ('"'+$qa+'"') -PassThru
    Wait-ServiceState
    if(!$state.ready -or $state.error){throw "Startup error $($state.error)"}
}
function Send-TestCommand([string]$Action,[string]$Value='',[switch]$FailExpected){
    $packet=@{action=$Action;value=$Value}|ConvertTo-Json -Compress
    [IO.File]::WriteAllText("$qa\pending.json",$packet,$utf)
    [IO.File]::Move("$qa\pending.json","$qa\command.json")
    Wait-ServiceState
    if($FailExpected -and !$state.error){throw "Unexpected success for $Action"}
    if(!$FailExpected -and $state.error){throw "Service error after $Action $($state.error)"}
}
function Stop-TestServer {
    if($process -and !$process.HasExited){
        Send-TestCommand 'close'
        if(!$process.WaitForExit(9000)){throw 'Shutdown failed'}
    }
}
try{
    Start-TestServer
    if($state.login){throw 'Not a fresh profile'}
    Send-TestCommand ride tryvann -FailExpected
    Send-TestCommand login 000000 -FailExpected
    Send-TestCommand login '123456|1'
    if(!$state.login -or !$state.remember -or $state.name -ne 'Allan'){throw 'Login failed'}
    if($state.routes.Count -ne 23){throw "Unexpected count $($state.routes.Count) routes"}
    foreach($route in $state.routes){if(!$route.profile.Count){throw "Missing profile $($route.id)"}}
    $norway=@($state.routes|Where-Object region -eq 'Norge')
    if($norway.Count -ne 17 -or 'enebakk' -notin $norway.id -or 'dawn-patrol' -notin $norway.id -or 'maridalen' -notin $norway.id -or 'ring3' -notin $norway.id -or 'sorkedalen' -notin $norway.id -or 'kopparen' -notin $norway.id -or 'Oslo' -in $state.routes.region){throw 'Invalid Norway route list'}
    $up=$norway|Where-Object id -eq 'lysebotn-opp'
    $ab=$norway|Where-Object id -eq 'lysebotn-sirdal'
    $ba=$norway|Where-Object id -eq 'sirdal-lysebotn'
    $oval=$norway|Where-Object id -eq 'ghettodromen'
    if($up.length -ne 7500 -or $oval.length -ne 250 -or $oval.ascent -ne 0 -or $ab.length -ne $ba.length -or
        $ab.length -lt 47000 -or $ab.ascent -le $ba.ascent -or $ab.profile[0] -ne $ba.profile[-1] -or
        $ab.profile[-1] -ne $ba.profile[0]){throw 'Incorrect distances, elevation gain or directions'}
    Write-Host "PASS local login, session lock, 20 routes & elevation profiles"
    Send-TestCommand manual 1801 -FailExpected
    Send-TestCommand manual 251
    Send-TestCommand gear '+1'
    Send-TestCommand grade 50
    if($state.watts -ne 251 -or $state.mode -ne 'manual' -or $state.gear -ne 13 -or $state.grade -ne 50){throw 'Power/gear issue'}
    Send-TestCommand groups
    Send-TestCommand create 'tryvann|Oslo rundt|2|8'
    if($state.groups.Count -ne 1 -or $state.groups[0].capacity -ne 8){throw 'Event creation failed'}
    $id=$state.groups[0].id
    Send-TestCommand signup $id
    if(!$state.groups[0].joined){throw 'Signup missing'}
    Send-TestCommand leave $id
    if($state.groups[0].joined){throw 'Leave failed'}
    Send-TestCommand cancel $id
    if($state.groups.Count){throw 'Cancel failed'}
    Send-TestCommand sync
    Write-Host "PASS manual, gears, resistance, local group create/registration/withdrawal/cancel, sync"
    if($WithSummary){
        if(!$state.equipment.Count){throw 'Equipment catalog missing'}
        Send-TestCommand equip 'avatar:1'
        if($state.avatar -ne 'Allan' -or $state.appearance -notmatch 'DrivPersona=1'){throw 'Failed to apply Allan'}
        Send-TestCommand equip '0:1'
        if($state.avatar -ne 'Allan' -or $state.appearance -notmatch 'KitBike=1\b'){throw 'Bike changed the avatar'}
        Send-TestCommand equip 'avatar:0'
        Send-TestCommand equip '0:0'
        Send-TestCommand equip '0:3' -FailExpected
        Send-TestCommand equip '3:1'
        Send-TestCommand color '3:3344FF'
        Send-TestCommand color '3:reset'
        Send-TestCommand profile 'kg:90,5'
        Send-TestCommand height '185'
        Send-TestCommand body '1'
        if($state.kg -ne '90.5' -or $state.appearance -notmatch 'RiderWeight=90\.5'){throw 'Profile failed'}
        Send-TestCommand profile 'kg:300' -FailExpected
        Send-TestCommand equip 'avatar:8' -FailExpected
        Write-Host "PASS avatar, profile, color, item validation and lock"
    }
    if($InProcess){
        if($state.routes.Where({!$_.installed}).Count){throw 'Incomplete integrated layout'}
        Send-TestCommand preview kongsveien
        if(!$state.preview -or !$state.riding -or $state.playing -or $state.gamePid -ne $PID -or
           $state.rideArgs -notmatch '-DrivPreview' -or $state.rideArgs -match '-DrivSession=|-DrivAutoStart'){
            throw 'Incorrect preview request'
        }
        Send-TestCommand entered
        if(!$state.playing){throw 'No preview acknowledgement'}
        Send-TestCommand returned
        if($state.riding -or $state.finished){throw 'Preview saved a ride'}
        Send-TestCommand ride tryvann
        Send-TestCommand entered -FailExpected
        Send-TestCommand returned error -FailExpected
        if($state.riding -or $state.rideArgs){throw 'Failed load stuck in ride'}
        Send-TestCommand open tryvann
        if($state.rideArgs -notmatch '-DrivGroupPort=\d+' -or $state.gamePid -ne $PID){throw 'Group bridge missing'}
        $groupKey=Get-Content "$qa\last-session.txt" -Raw
        [IO.File]::WriteAllText($groupKey+'.ready','ready',$utf)
        Send-TestCommand entered
        [IO.File]::WriteAllText($groupKey+'.switch','routes',$utf)
        Send-TestCommand returned
        if(!$state.switched -or $state.riding -or $state.finished){throw 'Route switch failed'}
        Write-Host 'PASS preview, load failure recovery, group route switch in same process'
        if(!$Probe.Count){$Probe=@($state.routes.id)}
    }
    foreach($name in $Probe){
        if($name -eq 'oslo-free'){continue}
        if($InProcess){
            Send-TestCommand ride $name
            $world=switch($name){ {$_ -in 'tryvann','lysebotn-opp','lysebotn-sirdal','sirdal-lysebotn','ghettodromen','kopparen','sorkedalen','maridalen','ring3','dawn-patrol','enebakk','oslo-free','oslo-3-kings','oslo-spesial','hamar-gasbu','hamar-tangen','torrox-frigiliana','torrox-competa','torrox-gran-vuelta','rvvblue','rvvyellow','rvvred'}{'DRIV-Beta'} kongsveien{'DRIV-Kongsveien'} default{throw "Unknown course $name"}}
            $key=Get-Content "$qa\last-session.txt" -Raw
            if($state.world -ne $world -or $state.gamePid -ne $PID -or $state.preview -or $state.playing -or
               !$state.rideArgs.Contains($key) -or $state.rideArgs -notmatch '-DrivAutoStart' -or
               $state.rideArgs -notmatch '-DrivManualWatts=251' -or $state.rideArgs -notmatch '-DrivBikeKg='){
                throw "Incorrect ride request $name"
            }
            if($name -in 'lysebotn-sirdal','sirdal-lysebotn','lysebotn-opp','ghettodromen','kopparen','sorkedalen','maridalen','ring3','dawn-patrol','enebakk','oslo-free','oslo-3-kings','oslo-spesial','hamar-gasbu','hamar-tangen','torrox-frigiliana','torrox-competa','torrox-gran-vuelta','rvvblue','rvvyellow','rvvred'){
                if(!$state.rideArgs.Contains("-DrivNorge=$name ")){throw "Missing course selection $name"}
            }
            [IO.File]::WriteAllText($key+'.ready','ready',$utf)
            Send-TestCommand entered
            if(!$state.playing){throw 'No ride acknowledgement'}
            Send-TestCommand manual 300 -FailExpected
        }else{Send-TestCommand probe $name}
        if(!$state.riding){throw "Did not launch $name"}
        $limit=(Get-Date).AddSeconds(120)
        if($WithSummary){
            $key=Get-Content "$qa\last-session.txt" -Raw
            $saved='DRIV1|0|420.0|7.0|17.5|0.0|70.0|0'
            $samples=foreach($n in 1..70){[string]::Format([CultureInfo]::InvariantCulture,'{0}|{1}|{2}|{3}|251|-1|-1|21.6|100|1.67|0|90',$n,(6*$n),($n/10),($n/4))}
            if($name -eq 'ghettodromen'){
                # Exercise the old 100-finish boundary, plus a partial last lap.
                [IO.File]::WriteAllText($key+'.done','done',$utf)
                $saved='DRIV1|101|25300.0|0.0|632.5|25.0|2530.0|0'
                $samples=foreach($n in 1..2530){
                    [string]::Format([CultureInfo]::InvariantCulture,'{0}|{1}|0|{2}|251|-1|-1|36|90|0|{3}|90',$n,(10*$n),($n/4),[Math]::Floor(($n-1)/25))
                }
            }
            [IO.File]::WriteAllLines($key+'.stream',[string[]]$samples,$utf)
            [IO.File]::WriteAllText($key+'.ride',$saved,$utf)
        }
        if($InProcess){
            Send-TestCommand returned
            if($state.riding -or $state.playing -or $state.rideArgs -or $state.world -or $state.gamePid){
                throw "In-process state not cleared for $name"
            }
            Write-Host "PASS $name service IPC"
        }else{
            do{
                Start-Sleep -Milliseconds 180
                Get-ServiceState
                if((Get-Date) -gt $limit){throw "Timed out $name"}
            }while($state.riding)
            if($state.error -or $state.message -ne 'UE Ready'){throw "Unreal failed $name $($state.error)"}
            Write-Host "PASS $name UE Ready"
        }
        if($WithSummary){
            if(!$state.finished -or $state.finished -ne [IO.Path]::GetFileName($key)){throw 'Saved ride ID missing'}
            $rideId=$state.finished
            Send-TestCommand stats $rideId
            $expectedPoints=70
            if($name -eq 'ghettodromen'){
                $expectedPoints=300
                if($state.laps.Count -ne 102 -or $state.laps[100].name -notlike 'Runde 101 *250 m' -or
                    $state.laps[101].name -notlike '*50 m'){throw 'Track splits or partial lap missing'}
            }
            if($state.graph.Count -ne $expectedPoints -or $state.graph[12].w -ne 251 -or $null -ne $state.graph[12].hr){
                throw 'Bad graph or missing heart-rate handling'
            }
            Send-TestCommand note '7|God flyt i siste bakke'
            if($state.rpe -ne '7' -or $state.note -ne 'God flyt i siste bakke'){throw 'Ride note failed'}
            Send-TestCommand fit $rideId
            $firstFit=$state.fitPath
            Send-TestCommand fit $rideId
            if($firstFit -eq $state.fitPath -or !(Test-Path -LiteralPath $firstFit)){throw 'FIT export was overwritten'}
            $fit=Get-Item -LiteralPath $state.fitPath
            if(!$fit -or $fit.Length -lt 60){throw 'Missing FIT file'}
            Write-Host "PASS test receipt, synthetic 251 W graph, missing HR, note, RPE and duplicate FIT exports"
        }
    }
    Stop-TestServer
    Start-TestServer
    if(!$state.login -or !$state.remember){throw 'Automatic login failed.'}
    if($WithSummary -and ($state.kg -ne '90.5' -or $state.diary.Count -ne $Probe.Count)){
        throw 'Lost isolated profile or diary at restart'
    }
    Send-TestCommand logout
    if($state.login -or $state.remember){throw 'Logout still remembered.'}
    Stop-TestServer
    Start-TestServer
    if($state.login){throw 'Login should be cleared.'}
    Write-Host "PASS restart, remember, logout and clean restart"
}finally{
    Stop-TestServer
}
