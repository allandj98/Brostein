[CmdletBinding()]
param([Parameter(Mandatory)][string]$QaRoot,[string]$ReleasePackage='')
$ErrorActionPreference='Stop'
$ipc=Join-Path $QaRoot 'session'
$null=New-Item -ItemType Directory -Path $ipc
$exe=Join-Path $QaRoot 'Service\Mock.exe'
if($ReleasePackage){
    $exe=(Get-Item -LiteralPath "$ReleasePackage\Service\Service.exe").FullName
    if([Reflection.AssemblyName]::GetAssemblyName($exe).Version -lt [version]'0.2.2.0'){throw 'Expected 0.2.2.0 or newer.'}
}
$data=Join-Path $ipc 'StandaloneQA'
$utf=[Text.UTF8Encoding]::new($false)
$proc=$null
function Assert-DrivQA($condition,[string]$reason){if(!$condition){throw $reason}}
function Write-DrivText([string]$name,[string]$text){[IO.File]::WriteAllText($name,$text,$utf)}
function Wait-DrivState {
    $clock=[Diagnostics.Stopwatch]::StartNew()
    while($clock.Elapsed.TotalSeconds -lt 15){
        if($proc.HasExited){throw "Mock exited in $ipc"}
        if(!(Test-Path -LiteralPath "$ipc\command.json") -and (Test-Path -LiteralPath "$ipc\state.json")){
            try{
                $script:jsonState=[IO.File]::ReadAllText("$ipc\state.json",$utf)
                $script:state=$jsonState | ConvertFrom-Json
                return
            }catch [IO.IOException]{}
        }
        Start-Sleep -Milliseconds 30
    }
    throw "Test timeout in $ipc"
}
function Start-DrivTest {
    [IO.File]::Delete("$ipc\state.json")
    $script:proc=Start-Process -WindowStyle Hidden -PassThru -FilePath $exe -ArgumentList ('"'+$ipc+'"')
    Wait-DrivState
    Assert-DrivQA ($state.ready -and $state.standalone) 'Wrong service mode.'
}
function Send-DrivAction([string]$action,[string]$value='',[switch]$Rejected){
    if($ReleasePackage -and $action -eq 'login'){throw 'Live claims are disabled in this test.'}
    Write-DrivText "$ipc\pending.txt" (@{action=$action;value=$value}|ConvertTo-Json -Compress)
    [IO.File]::Move("$ipc\pending.txt","$ipc\command.json")
    Wait-DrivState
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
function Assert-DrivBaseBike {
    Assert-DrivQA ($state.equipmentName -like 'Fjord R48*' -and $state.appearance -match ' -KitBike=0\b') 'Missing Fjord R48.'
    Assert-DrivQA ($state.appearance -notmatch 'Driv(Paint|Rim|RearRim)') 'Unexpected alternative bike finish.'
    Assert-DrivQA (!($state.equipment | Where-Object id -Match '^(0|rim|pro):')) 'Bike options exposed.'
    Assert-DrivQA (!($state.equipment | Where-Object {!$_.owned -and $_.id -notlike 'avatar:*'})) 'Accessories unexpectedly locked.'
    Assert-DrivQA ($jsonState -notmatch '"(shopBikes|balance|chests|afford)"\s*:|pizzastykk|kister? åpnet') 'Economy exposed to player.'
}
function Assert-LoggedOut {
    Assert-DrivQA (!$state.login -and !$state.guest -and !$state.name -and !$state.remember -and !$state.appearance -and !$state.route) 'Logout retained identity.'
    Assert-DrivQA ($jsonState -notmatch '"(diary|kg|cm|avatar|stats|fitPath|equipment|routes|note|gear)"\s*:') 'Logout retained profile fields.'
    Assert-DrivQA (!(Test-Path -LiteralPath "$data\profile.dat")) 'Remembered profile not deleted.'
}
function Complete-DrivRide([int]$Expected=1) {
    Send-DrivAction manual 251
    Send-DrivAction ride tryvann
    Assert-DrivQA ($state.rideArgs -match ' -KitBike=0\b' -and $state.rideArgs -match ' -DrivBikeKg=10\b' -and $state.rideArgs -notmatch 'Driv(Paint|Rim|RearRim)') 'Wrong bike in game.'
    $key=[IO.File]::ReadAllText("$ipc\last-session.txt",$utf)
    Write-DrivText "$key.ready" 'ready'
    Send-DrivAction entered
    $receipt='DRIV1|1|5590.2|380.0|301.1|1035.6|1042.0|0'
    Write-DrivText "$key.done" 'done'
    Write-DrivText "$key.checkpoint" $receipt
    Start-Sleep -Milliseconds 200
    Assert-DrivQA (!(Test-Path -LiteralPath "$key.reward-1")) 'Finish triggered a reward.'
    Write-DrivText "$key.ride" $receipt
    Send-DrivAction returned
    Assert-DrivQA ($state.diary.Count -eq $Expected -and $state.finished -and $state.records.Count -eq 1) 'Missing ride or record.'
    Assert-DrivBaseBike
    Send-DrivAction note '6|Isolated test note'
    Send-DrivAction fit $state.statsId
    Assert-DrivQA (Test-Path -LiteralPath $state.fitPath) 'Missing isolated FIT.'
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
    if($ReleasePackage){
        Assert-DrivQA (!($state.routes | Where-Object {!$_.installed})) 'Missing installed route.'
        Write-Host "Testing $($state.routes.Count) installed profiles from $exe"
    }
    Assert-DrivQA ($state.guest -and $state.name -eq 'Gjest' -and !$state.remember) 'Bad guest state.'
    Send-DrivAction kg 81
    Send-DrivAction equip '0:5' -Rejected
    Send-DrivAction equip 'pro:0' -Rejected
    Send-DrivAction buy '0:5' -Rejected
    foreach($key in 'groups','create','cancel','join','sync','open','signup','leave'){Send-DrivAction $key -Rejected}
    Complete-DrivRide
    Send-DrivAction chest '' -Rejected
    Send-DrivAction buy '0:5' -Rejected
    Send-DrivAction equip 'rim:1' -Rejected
    Send-DrivAction equip '3:9'
    Send-DrivAction equip '6:9'
    Send-DrivAction equip 'set:3'
    Send-DrivAction equip '1:11'
    Assert-DrivBaseBike
    $firstGuest=[IO.File]::ReadAllText("$ipc\last-session.txt",$utf)
    $newCareer=[xml][IO.File]::ReadAllText((Join-Path (Split-Path $firstGuest) 'karriere-v1.xml'))
    Assert-DrivQA ($newCareer.career.slices -eq '0' -and $newCareer.career.beers -eq '0' -and !$newCareer.career.chest -and !$newCareer.career.own -and $newCareer.career.finished -eq 'tryvann') 'Currency or items granted for first finish.'
    Send-DrivAction logout
    Assert-LoggedOut
    Assert-DrivQA (!(Test-Path -LiteralPath (Split-Path $firstGuest))) 'Guest data not removed.'
    Send-DrivAction guest
    Assert-NewProfile
    Stop-DrivTest
    Assert-DrivQA (!(Get-ChildItem "$data\Guests" -Force)) 'Guest data survived shutdown.'
    if($ReleasePackage){Write-Host 'PASS release guest mode, Fjord R48, blocked purchases and chests, accessories, simulated route finish, records, FIT, cleanup.';return}
    Start-DrivTest
    Assert-LoggedOut
    Send-DrivAction login (('A'*16)+'|1')
    Assert-NewProfile
    Assert-DrivQA ($state.remember -and !$state.guest -and $state.name -eq 'Lik rytter') 'Unverified nickname.'
    Send-DrivAction equip 'avatar:1'
    Assert-DrivQA ($state.avatar -eq 'Nord') 'Unexpected rider name.'
    Send-DrivAction profile 'kg:87,5'
    Complete-DrivRide
    $rideA=$state.statsId
    Stop-DrivTest
    $profileA=Join-Path "$data\Profiles" ('a'*64)
    $careerPath=Join-Path $profileA 'karriere-v1.xml'
    $legacy=[xml][IO.File]::ReadAllText($careerPath)
    $legacy.career.slices='33';$legacy.career.beers='11'
    $owned=$legacy.CreateElement('own');$owned.InnerText='bike/5'
    $null=$legacy.career.AppendChild($owned)
    $pending=$legacy.CreateElement('chest')
    foreach($pair in @{'route'='tryvann';'first'='true';'bike'='bike/1';'beer'='false'}.GetEnumerator()){$pending.SetAttribute($pair.Key,$pair.Value)}
    $null=$legacy.career.AppendChild($pending); $legacy.Save($careerPath)
    $riderPath=Join-Path $profileA 'rytter.txt'
    $rider=[IO.File]::ReadAllLines($riderPath)
    $rider[1]=$rider[1] -replace '^0,','5,'
    $rider[6]='3';$rider[7]='55';$rider[8]='5';$rider[9]='3';$rider[10]='88'
    [IO.File]::WriteAllLines($riderPath,$rider,$utf)
    Start-DrivTest
    Assert-DrivQA ($state.login -and $state.remember -and $state.kg -eq '87.5' -and $state.diary.Count -eq 1) 'Remember or profile restore failed.'
    Assert-DrivBaseBike
    Send-DrivAction equip '0:5' -Rejected
    Send-DrivAction buy '0:1' -Rejected
    Send-DrivAction chest '' -Rejected
    Complete-DrivRide 2
    $preserved=[xml][IO.File]::ReadAllText($careerPath)
    Assert-DrivQA ($preserved.career.slices -eq '33' -and $preserved.career.beers -eq '11' -and @($preserved.career.chest).Count -eq 1 -and $preserved.career.chest.bike -eq 'bike/1' -and $preserved.career.own -eq 'bike/5') 'Existing rewards or ownership changed.'
    Assert-DrivQA ([double]$preserved.career.metres -gt 11180 -and [double]$preserved.career.climb -eq 760) 'XP progress lost.'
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
    Send-DrivAction logout
    Send-DrivAction login (('A'*15)+'B|1') -Rejected
    Assert-LoggedOut
    Send-DrivAction login (('B'*15)+'C|1')
    Assert-DrivQA (!$state.diary.Count -and $state.kg -eq '64.0') 'Wrong account B.'
    Stop-DrivTest
    Write-DrivText "$data\profile.dat" 'invalid-data'
    Start-DrivTest
    Assert-LoggedOut
    Assert-DrivQA (!(Test-Path -LiteralPath "$ipc\actions.log")) 'Unexpected command log.'
    Assert-DrivQA (@(Get-ChildItem "$data\Profiles" -Directory).Count -eq 2) 'Unexpected profile folder.'
    Write-Host 'PASS guest reset, rejected codes, duplicate claim, A/B isolation, diary, FIT, remember, logout, bad DPAPI, group lock, only Fjord R48, clothes and accessories, disabled shop/chests, XP progress, preserved historical ownership/rewards.'
}finally{Stop-DrivTest}
