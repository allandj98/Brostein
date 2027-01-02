[CmdletBinding()]
param([Parameter(Mandatory)][string]$QaRoot,[string]$ReleasePackage='')
$ErrorActionPreference='Stop'
$ipc=Join-Path $QaRoot 'session'
$null=New-Item -ItemType Directory -Path $ipc
$exe=Join-Path $QaRoot 'Service\Mock.exe'
if($ReleasePackage){
    $exe=(Get-Item -LiteralPath "$ReleasePackage\Service\Service.exe").FullName
    if([Reflection.AssemblyName]::GetAssemblyName($exe).Version -lt [version]'0.2.3.0'){throw 'Expected 0.2.3.0 or newer.'}
}
$data=Join-Path $ipc 'StandaloneQA'
$utf=[Text.UTF8Encoding]::new($false)
$proc=$null
function Assert-DrivQA($condition,[string]$reason){if(!$condition){throw $reason}}
function Write-DrivText([string]$name,[string]$text){[IO.File]::WriteAllText($name,$text,$utf)}
function Wait-DrivState([int]$PreviousVersion=-1) {
    $clock=[Diagnostics.Stopwatch]::StartNew()
    while($clock.Elapsed.TotalSeconds -lt 15){
        if($proc.HasExited){throw "Mock exited in $ipc"}
        # The service takes an exclusive handle while acknowledging a command.
        # Poll metadata only and ignore snapshots from the previous command.
        if(![IO.File]::Exists("$ipc\command.json") -and [IO.File]::Exists("$ipc\state.json")){
            try{
                $script:jsonState=[IO.File]::ReadAllText("$ipc\state.json",$utf)
                $next=$jsonState | ConvertFrom-Json
                if([int]$next.version -gt $PreviousVersion){
                    $script:state=$next
                    return
                }
            }catch [IO.IOException]{}
        }
        Start-Sleep -Milliseconds 30
    }
    throw "Test timeout in $ipc"
}
function Start-DrivTest([string]$LaunchMode='') {
    [IO.File]::Delete("$ipc\state.json")
    $oldMode=$env:DRIV_LAUNCH_MODE
    try {
        $env:DRIV_LAUNCH_MODE=$LaunchMode
        $script:proc=Start-Process -WindowStyle Hidden -PassThru -FilePath $exe -ArgumentList ('"'+$ipc+'"')
    }finally{$env:DRIV_LAUNCH_MODE=$oldMode}
    Wait-DrivState
    Assert-DrivQA ($state.ready -and $state.standalone) 'Wrong service mode.'
}
function Send-DrivAction([string]$action,[string]$value='',[switch]$Rejected){
    if($ReleasePackage -and $action -eq 'login'){throw 'Live claims are disabled in this test.'}
    Write-DrivText "$ipc\pending.txt" (@{action=$action;value=$value}|ConvertTo-Json -Compress)
    [IO.File]::Move("$ipc\pending.txt","$ipc\command.json")
    Wait-DrivState $state.version
    if($Rejected){Assert-DrivQA $state.error "Unexpected success for $action"}
    else{Assert-DrivQA (!$state.error) "Failure for $action ($($state.error))"}
    if($action -eq 'login'){Assert-DrivQA (!$jsonState.Contains($value.Split('|')[0])) 'Login value in state.'}
}
function Stop-DrivTest {
    if($proc -and !$proc.HasExited){
        Send-DrivAction 'close'
        Assert-DrivQA ($proc.WaitForExit(6000) -and !$proc.ExitCode) 'Shutdown failed.'
    }
}
function Assert-NewProfile {
    Assert-DrivQA ($state.login -and $state.kg -eq '75.0' -and $state.cm -eq '175' -and $state.avatarId -eq '0') 'Unexpected default profile.'
    Assert-DrivQA (!$state.diary.Count -and !$state.records.Count -and !$state.note -and !$state.statsId -and !$state.mode) 'Shared account data detected.'
    Assert-DrivBaseBike
}
function Assert-DrivBaseBike([int]$Bike=0) {
    $bikes=@($state.equipment | Where-Object id -Match '^0:')
    $names=@('Landeveissykkel','Grussykkel','Temposykkel')
    $weights=@('8','8,7','8')
    Assert-DrivQA (($bikes.id -join ',') -eq '0:0,0:1,0:2' -and ($bikes.name -join ',') -eq ($names -join ',')) 'Wrong bike catalogue.'
    Assert-DrivQA (($bikes.color -join ',') -eq '#16AABB,#DE8A43,#6058E8' -and !($bikes | Where-Object category -ne 'Sykler')) 'Wrong bike appearance or category.'
    Assert-DrivQA (@($bikes | Where-Object active).Count -eq 1 -and $bikes[$Bike].active) 'Expected exactly one selected bike.'
    Assert-DrivQA ($state.equipmentName -eq ($names[$Bike]+' '+[char]183+' '+$weights[$Bike]+' kg') -and $state.appearance -match " -KitBike=$Bike\b") 'Wrong selected bike.'
    Assert-DrivQA ($state.appearance -notmatch 'Driv(Paint|Rim|RearRim)') 'Unexpected alternative bike finish.'
    Assert-DrivQA (!($state.equipment | Where-Object id -Match '^(rim|pro):')) 'Retired equipment exposed.'
    Assert-DrivQA (!($state.equipment | Where-Object {!$_.owned -and $_.id -notlike 'avatar:*'})) 'Accessories unexpectedly locked.'
    Assert-DrivQA ($jsonState -notmatch '"(shopBikes|balance|chests|afford)"\s*:|pizzastykk|kister? åpnet') 'Economy exposed to player.'
}
function Assert-LoggedOut {
    Assert-DrivQA (!$state.login -and !$state.guest -and !$state.name -and !$state.remember -and !$state.appearance -and !$state.route) 'Logout retained identity.'
    Assert-DrivQA ($jsonState -notmatch '"(diary|kg|cm|avatar|stats|fitPath|equipment|routes|note|gear)"\s*:') 'Logout retained profile fields.'
    Assert-DrivQA (!(Test-Path -LiteralPath "$data\profile.dat")) 'Remembered profile not deleted.'
}
function Complete-DrivRide([int]$Expected=1,[int]$Bike=0,[switch]$Gravel,[string]$Aero='0') {
    $route='tryvann'
    $label=@('Landeveissykkel','Grussykkel','Temposykkel')[$Bike]
    if($Gravel){$route+='|gravel';$label+=' '+[char]183+' Grus'}
    Send-DrivAction manual 251
    Send-DrivAction ride $route
    $argsList=$state.rideArgs.Split(' ')
    $kg=@('8','8.7','8')[$Bike]
    Assert-DrivQA ($argsList -contains "-KitBike=$Bike" -and $argsList -contains "-DrivBikeKg=$kg" -and $argsList -contains "-DrivAero=$Aero" -and $state.rideArgs -notmatch 'Driv(Paint|Rim|RearRim)') 'Wrong bike in game.'
    Assert-DrivQA (($argsList -contains '-DrivGravel') -eq $Gravel.IsPresent) 'Incorrect surface.'
    $key=[IO.File]::ReadAllText("$ipc\last-session.txt",$utf)
    Write-DrivText "$key.ready" 'ready'
    Send-DrivAction entered
    Send-DrivAction equip '0:1' -Rejected
    $receipt='DRIV1|1|5590.2|380.0|301.1|1035.6|1042.0|0'
    Write-DrivText "$key.done" 'done'
    Write-DrivText "$key.checkpoint" $receipt
    Start-Sleep -Milliseconds 200
    Assert-DrivQA (!(Test-Path -LiteralPath "$key.reward-1")) 'Finish triggered a reward.'
    Write-DrivText "$key.ride" $receipt
    Send-DrivAction returned
    Assert-DrivQA ($state.diary.Count -eq $Expected -and $state.finished -and $state.records.Count -eq 0) 'Missing manual ride or leaderboard leak.'
    Assert-DrivQA (!($state.routes | Where-Object id -eq 'tryvann').done) 'Manual ride granted route completion.'
    Assert-DrivBaseBike $Bike
    Assert-DrivQA (($state.stats | Where-Object name -eq 'Sykkel').value -eq $label) 'Incorrect bike in diary.'
    Assert-DrivQA (!(Test-Path -LiteralPath "$key.gravel")) 'Surface marker not cleaned up.'
    Send-DrivAction note '6|Isolated test note'
    Send-DrivAction fit $state.statsId
    Assert-DrivQA (Test-Path -LiteralPath $state.fitPath) 'Missing isolated FIT.'
}
function Send-DrivLocalLogin([string]$Password,[int]$Remember,[switch]$Rejected){
    $plain=$utf.GetBytes("TestRider`n$Password`n$Remember")
    try{
        $token=[Convert]::ToBase64String([Security.Cryptography.ProtectedData]::Protect($plain,$null,[Security.Cryptography.DataProtectionScope]::CurrentUser))
    }finally{[Array]::Clear($plain,0,$plain.Length)}
    Send-DrivAction localLogin $token -Rejected:$Rejected
    Assert-DrivQA (!$jsonState.Contains($Password) -and !$jsonState.Contains($token)) 'Login material exposed in state.'
}
function Test-DrivLocalProfile {
    Add-Type -AssemblyName System.Security
    $path=Join-Path $data 'local-user.dat'
    Assert-DrivQA ((Test-Path -LiteralPath "$ipc\qa.local") -and !(Test-Path -LiteralPath $path)) 'Expected an isolated QA profile.'
    $password=[guid]::NewGuid().ToString('N')
    $sec=ConvertTo-SecureString -String $password -AsPlainText -Force
    try{& "$PSScriptRoot\New-LocalProfile.ps1" -Path $path -Username 'TestRider' -Password $sec -Kg 90}
    finally{$sec.Dispose()}
    Start-DrivTest 'profile'
    Assert-LoggedOut
    Assert-DrivQA ($state.localAvailable -and $state.localUser -ceq 'TestRider') 'Local login unavailable.'
    Send-DrivLocalLogin ($password+'x') 1 -Rejected
    Assert-LoggedOut
    Send-DrivLocalLogin $password 1
    Assert-DrivQA ($state.login -and !$state.guest -and $state.remember -and $state.name -eq 'TestRider' -and $state.kg -eq '90.0' -and !$state.diary.Count) 'Incorrect initial local profile.'
    Complete-DrivRide
    $ride=$state.statsId
    Send-DrivAction equip 'set:1'
    Send-DrivAction equip 'set:0'
    Stop-DrivTest
    foreach($file in Get-ChildItem -LiteralPath $ipc -File -Recurse -Force){
        $bytes=[IO.File]::ReadAllBytes($file.FullName)
        Assert-DrivQA (!$utf.GetString($bytes).Contains($password) -and ![Text.Encoding]::Unicode.GetString($bytes).Contains($password)) 'Plaintext password on disk.'
    }
    $saved=(Get-FileHash -LiteralPath "$data\profile.dat").Hash
    Start-DrivTest 'guest'
    Assert-NewProfile
    Assert-DrivQA ($state.guest -and !$state.remember -and $state.name -eq 'Gjest') 'Launcher guest used a remembered profile.'
    Send-DrivAction logout
    Assert-DrivQA (!$state.login -and !$state.name -and !$state.diary.Count) 'Guest logout retained identity.'
    Send-DrivAction guest
    Assert-NewProfile
    Stop-DrivTest
    Assert-DrivQA (!(Get-ChildItem "$data\Guests" -Force)) 'Launcher guest data survived shutdown.'
    Assert-DrivQA ((Get-FileHash -LiteralPath "$data\profile.dat").Hash -eq $saved) 'Guest changed the saved profile.'
    Start-DrivTest 'profile'
    Assert-DrivQA ($state.login -and $state.remember -and $state.name -eq 'TestRider' -and $state.diary.Count -eq 1) 'Remembered local ride missing.'
    Send-DrivAction logout
    Assert-LoggedOut
    Send-DrivLocalLogin $password 0
    Assert-DrivQA ($state.appearance -match ' -KitJersey=1 -KitBibs=1\b' -and
        ($state.equipment | Where-Object id -eq 'set:0').active -and
        !($state.equipment | Where-Object id -eq 'set:1').active) 'Outfit lost after local re-login.'
    Assert-DrivQA ($state.login -and !$state.remember -and $state.diary.Count -eq 1) 'Local re-login failed.'
    Send-DrivAction stats $ride
    Assert-DrivQA ($state.note -eq 'Isolated test note') 'Local ride detail missing.'
    Stop-DrivTest
    Start-DrivTest
    Assert-LoggedOut
    Write-Host 'PASS local credentials, rejection, saved ride, FIT, launcher guest isolation, profile handoff, logout, re-login and private session.'
}
function Test-AssistedRide([string]$Route,[switch]$SwitchRoute){
    $before=($state.career.value -join '|')
    $profile=($state.routes | Where-Object id -eq $Route)
    $request=if($Route -in 'kopparen','maridalen','ring3','dawn-patrol','enebakk','kongsveien','hamar-gasbu','hamar-tangen','torrox-frigiliana','torrox-competa','torrox-gran-vuelta','calpecosta','calpevall','calperates','rvvblue','rvvyellow','rvvred'){"$Route|gravel"}else{$Route}
    Send-DrivAction ride $request
    Assert-DrivQA (($state.rideArgs.Split(' ') -contains '-DrivGravel') -eq ($Route -eq 'kongsveien')) 'Incorrect automatic road selection.'
    $key=[IO.File]::ReadAllText("$ipc\last-session.txt",$utf)
    Write-DrivText "$key.ready" 'ready'
    Send-DrivAction entered
    # The user can speed up after a valid split has already been checkpointed.
    $receipt="DRIV1|1|$($profile.length)|$($profile.ascent)|300|1800|1800|0"
    Write-DrivText "$key.done" 'done'
    Write-DrivText "$key.checkpoint" $receipt
    Write-DrivText "$key.stream" 'sample'
    Write-DrivText "$key.assisted" '1'
    if($SwitchRoute){Write-DrivText "$key.switch" 'routes'}else{Write-DrivText "$key.ride" $receipt}
    Send-DrivAction returned
    Assert-DrivQA (!$state.riding -and !$state.finished -and !$state.statsId -and !$state.note -and !$state.fitPath -and
        $state.switched -eq $SwitchRoute.IsPresent -and $state.message -like 'Hurtigspoling*') "Wrong return from $Route."
    Assert-DrivQA ($state.diary.Count -eq 1 -and $state.records.Count -eq 0 -and ($state.career.value -join '|') -eq $before -and
        ($state.routes | Where-Object id -eq $Route).done -eq $profile.done) "Assisted ride earned credit on $Route."
    Assert-DrivQA (!(Get-ChildItem -Path "$key.*" -File)) "Leftover files on $Route."
}
Write-DrivText "$ipc\qa.local" '1'
Write-DrivText "$ipc\parent.pid" ([string]$PID)
if(!$ReleasePackage){
    $dir=Join-Path $QaRoot 'Worlds\DRIV-Beta\DrivOslo\Binaries\Win64'
    $null=New-Item -ItemType Directory -Path $dir
    # An IPC receipt exercises the same in-process path as Unreal. Never launch the renderer here.
    Write-DrivText "$dir\DrivOslo-Win64-Shipping.exe" 'IPC fixture'
}
try{
    Start-DrivTest
    Assert-LoggedOut
    if(!$ReleasePackage){foreach($key in 'X','Y','Z','0'){Send-DrivAction login (($key*16)+'|1') -Rejected;Assert-LoggedOut}}
    Send-DrivAction guest
    Assert-NewProfile
    $norway=@($state.routes | Where-Object region -eq 'Norge')
    $expectedTotal=26
    $expectedNorway=17
    if($ReleasePackage -and (Test-Path -LiteralPath "$ReleasePackage\catalog.json")){
        # Full U4 test uses a disposable copy with the signed route assets mounted.
        # The service also lists the non-playable Oslo preview.
        $catalog=Get-Content -LiteralPath "$ReleasePackage\catalog.json" -Encoding UTF8 -Raw | ConvertFrom-Json
        $ids=@(foreach($card in $catalog.routes){$card.id;foreach($variant in $card.variants){$variant}})
        $selected=@($state.routes | Where-Object {!$_.comingSoon} | ForEach-Object id)
        Assert-DrivQA ($catalog.routes.Count -eq 50 -and $ids.Count -eq 67 -and
            @($ids|Sort-Object -Unique).Count -eq 67 -and !(Compare-Object $ids $selected -CaseSensitive)) 'Wrong playable route IDs.'
        $expectedNorway=31
        $expectedTotal=68
    }
    Assert-DrivQA ($norway.Count -eq $expectedNorway -and $norway[9].comingSoon -and $norway[9].id -eq 'oslo-free' -and ($norway[2..4].id -join ',') -eq 'sorkedalen,maridalen,ring3') 'Unexpected Norway route list.'
    Assert-DrivQA ($norway[5].id -eq 'oslo-3-kings' -and $norway[5].length -eq 36074 -and $norway[5].ascent -eq 940 -and
        $norway[6].id -eq 'oslo-spesial' -and $norway[6].length -eq 56096 -and $norway[6].ascent -eq 1407) 'Wrong Oslo profiles.'
    $belgium=@('rvvblue','rvvyellow','rvvred')
    $lengths=80400,102000,115800
    for($i=0;$i -lt $belgium.Count;$i++){
        $r=$state.routes | Where-Object id -eq $belgium[$i]
        Assert-DrivQA ($r.region -eq 'Belgia' -and $r.length -eq $lengths[$i] -and $r.ascent -gt 0 -and
            $r.profile.Count -eq 480 -and $r.routeMap.Count -eq 620 -and !$r.free) "Invalid Flanders route $($belgium[$i])"
    }
    $areas=@('hamar-gasbu','hamar-tangen','torrox-frigiliana','torrox-competa','torrox-gran-vuelta','calpecosta','calpevall','calperates')
    $expectedLength=32384,79526,30706,45952,68170,26820,53834,74374
    $expectedAscent=509,705,700,834,1332,464,779,1418
    for($i=0;$i -lt $areas.Count;$i++){
        $row=$state.routes | Where-Object id -eq $areas[$i]
        $region=if($i -lt 2){'Norge'}else{'Spania'}
        Assert-DrivQA ($row.region -eq $region -and $row.length -eq $expectedLength[$i] -and $row.ascent -eq $expectedAscent[$i] -and
            $row.profile.Count -eq 96 -and $row.profile[0] -eq $row.profile[-1]) "Wrong round trip profile for $($areas[$i])."
    }
    $race=$norway[8]
    Assert-DrivQA ($race.id -eq 'enebakk' -and !$race.free -and $race.length -gt 80000 -and $race.length -lt 86000 -and $race.profile.Count -eq 96 -and $race.ascent -gt 550) 'Wrong Enebakk Rundt profile.'
    Send-DrivAction preview oslo-free -Rejected
    Send-DrivAction ride 'oslo-free|gravel' -Rejected
    $dawn=$norway[7]
    Assert-DrivQA ($dawn.id -eq 'dawn-patrol' -and $dawn.length -ge 32000 -and $dawn.length -lt 42000 -and
        $dawn.profile.Count -eq 96 -and $dawn.profile[0] -eq $dawn.profile[-1] -and $dawn.ascent -gt 250) 'Wrong Dawn Patrol loop.'
    $loop=$norway[3]
    $link=$norway[4]
    Assert-DrivQA ($loop.length -eq 17702 -and $loop.ascent -eq 261 -and $loop.profile.Count -eq 96 -and
        $loop.profile[0] -eq $loop.profile[-1]) 'Wrong Maridalen profile.'
    Assert-DrivQA ($link.length -eq 14218 -and $link.ascent -eq 213 -and $link.profile.Count -eq 96 -and
        $link.profile[-1] -eq $loop.profile[0]) 'Wrong Ring 3 profile.'
    $tower=$state.routes | Where-Object id -eq 'tryvann'
    $valley=$state.routes | Where-Object id -eq 'sorkedalen'
    Assert-DrivQA ($tower.length -eq 6012 -and $tower.ascent -eq 392 -and $valley.length -eq 28848 -and $valley.ascent -eq 721) 'Wrong tower profiles.'
    $kopparen=$state.routes | Where-Object id -eq 'kopparen'
    Assert-DrivQA ($kopparen.region -eq 'Norge' -and $kopparen.length -eq 9728 -and $kopparen.ascent -eq 518 -and
        $kopparen.profile.Count -eq 96 -and $kopparen.profile[0] -eq 8.5 -and $kopparen.profile[-1] -eq 480.7) 'Invalid Kopparen profile.'
    if(!$ReleasePackage){
        Assert-DrivQA (!$kopparen.installed) 'Kopparen offered without the Unreal route file.'
        Send-DrivAction preview kopparen -Rejected
        Assert-DrivQA (!$tower.installed -and !$valley.installed) 'Routes offered without access road.'
        $roads=New-Item -ItemType Directory -Path "$QaRoot\Worlds\DRIV-Beta\DrivOslo\Content\Rides\Norge\DrivData"
        Copy-Item -LiteralPath "$QaRoot\Service\DRIV-Beta\Content\DrivData\tryvann-tarn.csv" -Destination $roads.FullName
        Copy-Item -LiteralPath "$QaRoot\Service\DRIV-Beta\Content\DrivData\kopparen.csv" -Destination $roads.FullName
        foreach($id in 'maridalen','ring3','dawn-patrol','enebakk'){
            Copy-Item -LiteralPath "$QaRoot\Service\DRIV-Beta\Content\DrivData\$id.csv" -Destination $roads.FullName
            Send-DrivAction preview $id -Rejected
            Write-DrivText "$($roads.FullName)\$id-scene.csv" 'IPC fixture'
        }
        foreach($id in $belgium){
            Copy-Item -LiteralPath "$QaRoot\Service\DRIV-Beta\Content\DrivData\$id.csv" -Destination $roads.FullName
            Send-DrivAction preview $id -Rejected
            Write-DrivText "$($roads.FullName)\$id.be" 'IPC fixture'
        }
        foreach($id in $areas){
            Copy-Item -LiteralPath "$QaRoot\Service\DRIV-Beta\Content\DrivData\$id.csv" -Destination $roads.FullName
            Send-DrivAction preview $id -Rejected
            Write-DrivText "$($roads.FullName)\$id.bin" 'IPC fixture'
            if($id -like 'torrox-*' -or $id -like 'calpe*'){
                Send-DrivAction preview $id -Rejected
                foreach($suffix in 'places','green'){
                    Write-DrivText "$($roads.FullName)\$id-$suffix.bin" 'IPC fixture'
                }
            }
        }
        Write-DrivText "$($roads.FullName)\calpe-relief.bin" 'IPC fixture'
        Write-DrivText "$($roads.FullName)\torrox-relief.bin" 'IPC fixture'
        Send-DrivAction preview 'hamar-gasbu' -Rejected
        Write-DrivText "$($roads.FullName)\gasbu-arena.bin" 'IPC fixture'
        foreach($name in 'arena','flora','extra0','extra1','extra2','extra3','extra4','extra5'){
            Write-DrivText "$($roads.FullName)\hamar-$name.bin" 'IPC fixture'
        }
        foreach($id in 'sorkedalen','sorkedalen-scene','grefsen','grefsen-scene','ekeberg','ekeberg-scene','oslo-3-kings','oslo-3-kings-retur','oslo-spesial','oslo-spesial-retur'){
            Write-DrivText "$($roads.FullName)\$id.csv" 'IPC fixture'
        }
        foreach($world in 'DRIV-Kongsveien'){
            $null=New-Item -ItemType Directory -Path "$QaRoot\Worlds\DRIV-Beta\DrivOslo\Content\Rides\$world\DrivData"
        }
    }
    foreach($id in ($areas+$belgium+@('maridalen','ring3','dawn-patrol','enebakk'))){
        Send-DrivAction preview "$id|gravel"
        $rideArgs=$state.rideArgs.Split(' ')
        Assert-DrivQA ($state.preview -and $state.world -eq 'DRIV-Beta' -and $rideArgs -contains "-DrivNorge=$id" -and
            $rideArgs -notcontains '-DrivGravel') "Wrong preview or surface for $id."
        Send-DrivAction entered
        Send-DrivAction returned
        Assert-DrivQA (!$state.riding -and !$state.diary.Count) "Preview added a guest ride for $id."
    }
    Write-Host 'PASS Enebakk Rundt, Dawn Patrol, Maridalen and Ring 3 profiles, scenery check, fixed asphalt and preview handoff.'
    Send-DrivAction preview kopparen
    Assert-DrivQA ($state.preview -and $state.world -eq 'DRIV-Beta' -and $state.rideArgs -match ' -DrivNorge=kopparen\b') 'Invalid Kopparen preview request.'
    Send-DrivAction entered
    Send-DrivAction returned
    Assert-DrivQA (!$state.riding -and !$state.diary.Count) 'Kopparen preview added a guest ride.'
    Write-Host 'PASS Kopparen profile, installation and preview handoff.'
    if($ReleasePackage){
        Assert-DrivQA (!($state.routes | Where-Object {!$_.installed -and !$_.comingSoon})) 'Missing installed route.'
        Write-Host "Testing $(@($state.routes | Where-Object {!$_.comingSoon}).Count) playable profiles from $exe"
    }
    Assert-DrivQA ($state.guest -and $state.name -eq 'Gjest' -and !$state.remember) 'Bad guest state.'
    Send-DrivAction kg 81
    Send-DrivAction equip '0:3' -Rejected
    Send-DrivAction equip '0:5' -Rejected
    Send-DrivAction equip 'pro:0' -Rejected
    Send-DrivAction buy '0:5' -Rejected
    foreach($key in 'groups','create','cancel','join','sync','open','signup','leave'){Send-DrivAction $key -Rejected}
    Complete-DrivRide
    Test-AssistedRide kopparen -SwitchRoute
    Test-AssistedRide enebakk
    foreach($area in ($areas+$belgium)){Test-AssistedRide $area}
    Test-AssistedRide dawn-patrol
    Test-AssistedRide maridalen
    Test-AssistedRide ring3
    Test-AssistedRide kongsveien
    Assert-DrivQA ($state.routes.Count -eq $expectedTotal) 'Fictional world in active catalogue.'
    Send-DrivAction preview s10 -Rejected
    Send-DrivAction preview solerna-11 -Rejected
    Test-AssistedRide oslo-3-kings
    Test-AssistedRide oslo-spesial
    Test-AssistedRide ghettodromen
    Test-AssistedRide tryvann
    Write-Host 'PASS assisted checkout, route switch and no saved results across Norwegian courses.'
    Send-DrivAction equip '0:1'
    Assert-DrivBaseBike 1
    Send-DrivAction ride 'ghettodromen|gravel' -Rejected
    Send-DrivAction preview 'kopparen|gravel'
    Assert-DrivQA ($state.rideArgs -notmatch ' -DrivGravel\b' -and $state.rideArgs -match ' -KitBike=1\b' -and $state.rideArgs -match ' -DrivNorge=kopparen\b') 'Kopparen must follow the mapped surface on the selected bike.'
    Send-DrivAction returned
    Send-DrivAction preview 'tryvann|gravel'
    Assert-DrivQA ($state.rideArgs -match ' -DrivGravel\b' -and $state.rideArgs -match ' -DrivPreview\b' -and $state.rideArgs -match ' -KitBike=1\b') 'Missing bike or surface in preview.'
    Send-DrivAction returned
    Complete-DrivRide 2 1 -Gravel
    Send-DrivAction chest '' -Rejected
    Send-DrivAction buy '0:5' -Rejected
    Send-DrivAction equip 'rim:1' -Rejected
    Send-DrivAction equip '3:9'
    Send-DrivAction equip '6:9'
    Send-DrivAction equip '0:2'
    Complete-DrivRide 3 2 -Aero '22.4'
    # QA uses the isolated IPC folder in place of Windows Downloads.
    $firstFit=$state.fitPath
    Assert-DrivQA ((Split-Path -Parent $firstFit) -eq $ipc) 'Expected isolated guest export.'
    $firstFitHash=(Get-FileHash -LiteralPath $firstFit -Algorithm SHA256).Hash
    Send-DrivAction fit $state.statsId
    $secondFit=$state.fitPath
    Assert-DrivQA ($secondFit -ne $firstFit -and (Split-Path -Parent $secondFit) -eq $ipc) 'Repeated export reused the original path.'
    $secondFitHash=(Get-FileHash -LiteralPath $secondFit -Algorithm SHA256).Hash
    Assert-DrivQA (!(Get-ChildItem -LiteralPath $ipc -Filter '.driv-*.tmp' -File -Force)) 'Guest export left a temporary FIT file.'
    Send-DrivAction equip 'set:0'
    Assert-DrivQA ($state.appearance -match ' -KitJersey=1 -KitBibs=1\b') 'Brostein pair missing.'
    foreach($id in 2,5,6){
        Send-DrivAction equip "set:$id"
        $render=-100-$id
        Assert-DrivQA ($state.appearance -match " -KitJersey=$render -KitBibs=$render\b" -and
            ($state.equipment | Where-Object id -eq "set:$id").active) 'Uno-X set missing.'
    }
    Send-DrivAction equip 'set:3'
    Assert-DrivQA ($state.appearance -match ' -KitJersey=-103 -KitBibs=-103\b') 'Collection pair missing.'
    Send-DrivAction equip '1:11'
    Assert-DrivBaseBike 2
    $firstGuest=[IO.File]::ReadAllText("$ipc\last-session.txt",$utf)
    $newCareer=[xml][IO.File]::ReadAllText((Join-Path (Split-Path $firstGuest) 'karriere-v1.xml'))
    Assert-DrivQA ($newCareer.career.slices -eq '0' -and $newCareer.career.beers -eq '0' -and !$newCareer.career.chest -and !$newCareer.career.own -and !$newCareer.career.finished) 'Currency or items granted for first finish.'
    Send-DrivAction logout
    Assert-LoggedOut
    Assert-DrivQA (!(Test-Path -LiteralPath (Split-Path $firstGuest))) 'Guest data not removed.'
    Send-DrivAction guest
    Assert-NewProfile
    Stop-DrivTest
    Assert-DrivQA (!(Get-ChildItem "$data\Guests" -Force)) 'Guest data survived shutdown.'
    Assert-DrivQA ((Get-FileHash -LiteralPath $firstFit -Algorithm SHA256).Hash -eq $firstFitHash) 'Original FIT changed after another export or guest cleanup.'
    Assert-DrivQA ((Get-FileHash -LiteralPath $secondFit -Algorithm SHA256).Hash -eq $secondFitHash) 'Second FIT changed after guest cleanup.'
    Write-Host 'PASS two distinct guest FIT exports preserved after logout, guest switch and shutdown.'
    if($ReleasePackage){
        Write-Host 'PASS release guest mode, three bikes, asphalt and gravel, blocked purchases and chests, accessories, simulated route finishes, records, FIT, cleanup.'
        Test-DrivLocalProfile
        return
    }
    Start-DrivTest
    Assert-LoggedOut
    Send-DrivAction login (('A'*16)+'|1')
    Assert-NewProfile
    Assert-DrivQA ($state.remember -and !$state.guest -and $state.name -eq 'Lik rytter') 'Unverified nickname.'
    Send-DrivAction equip 'avatar:1'
    Send-DrivAction equip '0:2'
    Assert-DrivQA ($state.avatar -eq 'Nord') 'Unexpected rider name.'
    Send-DrivAction profile 'kg:87,5'
    Complete-DrivRide 1 2 -Aero '20'
    $rideA=$state.statsId
    Stop-DrivTest
    # Simulate a remembered profile written by a pre-domain-change client.
    # This runs only in StandaloneQA after the release-package path returns.
    Add-Type -AssemblyName System.Security
    $legacyScope=$utf.GetBytes('DRIV/Windows/v1/https://driv-allan.lovable.app/api/driv/claim')
    $oldProfile=$utf.GetBytes((@{profile=('a'*64);nickname='Lik rytter'} | ConvertTo-Json -Compress))
    $fixture=[Security.Cryptography.ProtectedData]::Protect($oldProfile,$legacyScope,[Security.Cryptography.DataProtectionScope]::CurrentUser)
    Write-DrivText "$data\profile.dat" ([Convert]::ToBase64String($fixture))
    Start-DrivTest
    Assert-DrivQA ($state.login -and $state.remember -and $state.diary.Count -eq 1 -and $state.kg -eq '87.5') 'Pre-domain profile did not reopen.'
    Write-Host 'PASS pre-domain profile and existing ride restored.'
    Assert-DrivBaseBike 2
    Assert-DrivQA ($state.avatar -eq 'Nord') 'Bike selection changed avatar.'
    Stop-DrivTest
    $profileA=Join-Path "$data\Profiles" ('a'*64)
    # An interrupted assisted session cannot be restored as a normal ride at sign-in.
    $stale=Join-Path $profileA ('kopparen_'+[guid]::NewGuid().ToString('N'))
    Write-DrivText "$stale.ready" 'ready'
    Write-DrivText "$stale.done" 'done'
    Write-DrivText "$stale.ride" 'DRIV1|1|9728|518|300|1800|1800|0'
    Write-DrivText "$stale.assisted" '1'
    $careerPath=Join-Path $profileA 'karriere-v1.xml'
    $legacy=[xml][IO.File]::ReadAllText($careerPath)
    $legacy.career.slices='33';$legacy.career.beers='11'
    $owned=$legacy.CreateElement('own');$owned.InnerText='bike/5'
    $null=$legacy.career.AppendChild($owned)
    $pending=$legacy.CreateElement('chest')
    foreach($pair in @{'route'='tryvann';'first'='true';'bike'='bike/1';'beer'='false'}.GetEnumerator()){$pending.SetAttribute($pair.Key,$pair.Value)}
    $null=$legacy.career.AppendChild($pending); $legacy.Save($careerPath)
    $riderPath=Join-Path $profileA 'rytter.txt'
    # A pre-migration profile may contain an index that overlaps a new bike.
    $rider=[IO.File]::ReadAllLines($riderPath)[0..12]
    $rider[1]=$rider[1] -replace '^0,','1,'
    $rider[6]='3';$rider[7]='55';$rider[8]='5';$rider[9]='3';$rider[10]='88'
    [IO.File]::WriteAllLines($riderPath,$rider,$utf)
    Start-DrivTest
    Assert-DrivQA ($state.login -and $state.remember -and $state.kg -eq '87.5' -and $state.diary.Count -eq 1) 'Remember or profile restore failed.'
    Assert-DrivQA (!(($state.routes | Where-Object id -eq 'kopparen').done) -and $state.records.Count -eq 0) 'Recovered an assisted finish.'
    Assert-DrivBaseBike
    Send-DrivAction equip '0:5' -Rejected
    Send-DrivAction buy '0:1' -Rejected
    Send-DrivAction chest '' -Rejected
    Complete-DrivRide 2
    $preserved=[xml][IO.File]::ReadAllText($careerPath)
    Assert-DrivQA ($preserved.career.slices -eq '33' -and $preserved.career.beers -eq '11' -and @($preserved.career.chest).Count -eq 1 -and $preserved.career.chest.bike -eq 'bike/1' -and $preserved.career.own -eq 'bike/5') 'Existing rewards or ownership changed.'
    Assert-DrivQA ([double]$preserved.career.metres -eq 0 -and [double]$preserved.career.climb -eq 0) 'Manual test changed XP.'
    Send-DrivAction logout
    Assert-LoggedOut
    Send-DrivAction login (('B'*16)+'|0')
    Assert-NewProfile
    Send-DrivAction stats $rideA -Rejected
    Send-DrivAction kg 64
    Stop-DrivTest
    Start-DrivTest
    Assert-LoggedOut
    Send-DrivAction login (('A'*15)+'B|1')
    Assert-DrivQA ($state.kg -eq '87.5' -and $state.diary.Count -eq 2) 'Account A was changed by B.'
    Send-DrivAction stats $rideA
    Assert-DrivQA ($state.note -eq 'Isolated test note') 'Note missing.'
    Assert-DrivQA (($state.stats | Where-Object name -eq 'Sykkel').value -eq 'Temposykkel') 'Historical ride changed after switching bike.'
    Send-DrivAction logout
    Send-DrivAction login (('A'*15)+'B|1') -Rejected
    Assert-LoggedOut
    Send-DrivAction login (('B'*15)+'C|1')
    Assert-DrivQA (!$state.diary.Count -and $state.kg -eq '64.0') 'Wrong account B.'
    Stop-DrivTest
    # Simulate both processes stopping before the final receipt was written.
    # Only the mock profile B is used. Keep the middle receipt locked on first boot.
    $profileB=Join-Path "$data\Profiles" ('b'*64)
    $careerB=Join-Path $profileB 'karriere-v1.xml'
    $partial='DRIV1|0|500|10|20|0|100|1'
    $keys=@{}
    foreach($case in 'partial','locked','final','assisted','invalid','error','unready','unfinished'){
        $key=Join-Path $profileB ('tryvann_'+[guid]::NewGuid().ToString('N'))
        $keys[$case]=$key
        if($case -ne 'unready'){Write-DrivText "$key.ready" 'ready'}
        Write-DrivText "$key.checkpoint" $partial
    }
    Write-DrivText ($keys.partial+'.gravel') '1'
    Write-DrivText ($keys.assisted+'.assisted') '1'
    Write-DrivText ($keys.error+'.error') 'failed'
    Write-DrivText ($keys.invalid+'.checkpoint') 'DRIV1|0|broken'
    Write-DrivText ($keys.unfinished+'.checkpoint') 'DRIV1|1|6012|380|301|1035|1042|0'
    Write-DrivText ($keys.locked+'.ride') 'DRIV1|0|700|10|20|0|100|1'
    Write-DrivText ($keys.final+'.ride') 'DRIV1|0|900|10|20|0|100|1'
    [IO.File]::SetLastWriteTimeUtc($keys.partial+'.checkpoint',[DateTime]::UtcNow.AddMinutes(-2))
    [IO.File]::SetLastWriteTimeUtc($keys.locked+'.ride',[DateTime]::UtcNow.AddMinutes(-1))
    # Only the local mock reaches this block. Kill the exact test process,
    # leaving a marked guest session alongside a remembered profile and receipts.
    Assert-DrivQA (!$ReleasePackage -and (Test-Path -LiteralPath "$ipc\qa.local")) 'Expected isolated mock.'
    $rememberedHash=(Get-FileHash -LiteralPath "$data\profile.dat").Hash
    $checkpointHash=(Get-FileHash -LiteralPath ($keys.partial+'.checkpoint')).Hash
    Start-DrivTest 'guest'
    Assert-DrivQA ($state.guest -and !$state.diary.Count) 'Expected an isolated guest.'
    $activeGuests=@(Get-ChildItem -LiteralPath "$data\Guests" -Directory -Force)
    Assert-DrivQA ($activeGuests.Count -eq 1) 'Expected one active guest.'
    $guestPath=$activeGuests[0].FullName
    Assert-DrivQA ([IO.File]::Exists("$guestPath\.driv-guest")) 'Missing guest marker.'
    Write-DrivText "$guestPath\interrupted.checkpoint" $partial
    $untagged=Join-Path "$data\Guests" ([guid]::NewGuid().ToString('N'))
    $null=New-Item -ItemType Directory -Path $untagged
    Write-DrivText "$untagged\keep.txt" 'fixture'
    # Probe the same exclusive lease required before scanning guest folders.
    # Only a Windows sharing violation counts, never a missing or unreadable file.
    $leasePath=Join-Path $data 'driv-session.lock'
    $leaseBlocked=$false
    try{
        $probe=[IO.File]::Open($leasePath,'Open','ReadWrite','None')
        $probe.Dispose()
    }catch{
        $cause=$_.Exception.GetBaseException()
        if($cause -isnot [IO.IOException] -or ($cause.HResult -band 65535) -ne 32){throw}
        $leaseBlocked=$true
    }
    Assert-DrivQA ($leaseBlocked -and !$proc.HasExited) 'Active guest did not hold the exclusive profile lock.'
    $proc.Kill()
    Assert-DrivQA ($proc.WaitForExit(6000)) 'Interrupted mock did not exit.'
    Assert-DrivQA ([IO.File]::Exists("$guestPath\interrupted.checkpoint")) 'Guest fixture did not survive interruption.'
    Assert-DrivQA ([IO.File]::Exists("$ipc\state.json")) 'Expected the QA state file before restart.'
    Start-DrivTest 'guest'
    Assert-DrivQA ($state.guest -and !$state.diary.Count -and ![IO.Directory]::Exists($guestPath)) 'Interrupted guest was reused or retained.'
    Assert-DrivQA ([IO.File]::Exists("$untagged\keep.txt")) 'Unmarked directory was removed.'
    Stop-DrivTest
    Assert-DrivQA ((Get-FileHash -LiteralPath "$data\profile.dat").Hash -eq $rememberedHash) 'Guest restart changed profile.'
    Assert-DrivQA ((Get-FileHash -LiteralPath ($keys.partial+'.checkpoint')).Hash -eq $checkpointHash) 'Guest restart changed a profile checkpoint.'
    [IO.File]::Delete("$untagged\keep.txt")
    [IO.Directory]::Delete($untagged,$false)
    Write-Host 'PASS forced guest interruption, stale marked folder cleanup on restart and preservation of profile, checkpoint and unmarked folder.'
    $lock=[IO.File]::Open($keys.locked+'.ride','Open','Read','None')
    try{
        Start-DrivTest
        $first=[xml][IO.File]::ReadAllText($careerB)
        Assert-DrivQA ($state.diary.Count -eq 2 -and [double]$first.career.metres -eq 1400) 'Recovery skipped a ride or preferred a stale checkpoint.'
        Assert-DrivQA ($state.message -and [IO.File]::Exists($keys.locked+'.ride')) 'Missing retry notice or receipt.'
        $tour=Join-Path "$profileB\Treningsdagbok" ([IO.Path]::GetFileName($keys.partial)+'.tour')
        Assert-DrivQA ([IO.File]::ReadAllText($tour).EndsWith('Grus')) 'Lost checkpoint surface.'
        Assert-DrivQA ([IO.File]::Exists($keys.invalid+'.checkpoint')) 'Invalid checkpoint was promoted.'
        Stop-DrivTest
    }finally{$lock.Dispose()}
    Start-DrivTest
    $retry=[xml][IO.File]::ReadAllText($careerB)
    Assert-DrivQA ($state.diary.Count -eq 3 -and [double]$retry.career.metres -eq 2100) 'Locked receipt was not recovered exactly once.'
    Stop-DrivTest
    # Replay an already credited checkpoint, including its original session ID.
    Write-DrivText ($keys.partial+'.ready') 'ready'
    Write-DrivText ($keys.partial+'.checkpoint') $partial
    Start-DrivTest
    $again=[xml][IO.File]::ReadAllText($careerB)
    Assert-DrivQA ($state.diary.Count -eq 3 -and [double]$again.career.metres -eq 2100 -and !$state.records.Count) 'Replayed or excluded ride received credit.'
    Stop-DrivTest
    Write-Host 'PASS checkpoint recovery, final precedence, exclusions, retry and replay.'
    Write-DrivText "$data\profile.dat" 'invalid-data'
    Start-DrivTest 'profile'
    Assert-DrivQA (!$state.login -and !$state.guest -and $state.error -and !$state.diary.Count) 'Invalid handoff opened a profile.'
    Stop-DrivTest
    Start-DrivTest
    Assert-LoggedOut
    Assert-DrivQA (!(Test-Path -LiteralPath "$ipc\actions.log")) 'Unexpected command log.'
    Assert-DrivQA (@(Get-ChildItem "$data\Profiles" -Directory).Count -eq 2) 'Unexpected profile folder.'
    Write-Host 'PASS guest reset, rejected codes, duplicate claim, A/B isolation, diary, FIT, remember, logout, bad DPAPI, group lock, road/gravel/TT, bike migration, gravel preview and ride, clothes and accessories, disabled shop/chests, manual XP isolation, preserved historical ownership/rewards.'
    Stop-DrivTest
    Test-DrivLocalProfile
}finally{Stop-DrivTest}
