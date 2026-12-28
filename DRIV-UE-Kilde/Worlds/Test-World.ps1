[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('DRIV-Beta','DRIV-Kongsveien','Solara')][string]$World,
    [string]$BuildRoot='C:\workspace\DrivUEworlds',
    [string]$Folder,
    [switch]$Shots,
    [switch]$EveryRoute,
    [switch]$Simulation
)
$ErrorActionPreference='Stop'
if(!$Folder){$Folder=Join-Path $BuildRoot "Ready\$World"}
$bin=Join-Path $Folder 'DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe'
$exe=Get-Item -LiteralPath $bin
if($exe.VersionInfo.ProductVersion -notlike '*UE5*Release-5.9*'){throw 'Wrong Unreal runtime.'}
$qa=Join-Path $BuildRoot ('Check-'+$World+'-'+[guid]::NewGuid().ToString('N').Substring(0,8))
$null=New-Item -ItemType Directory -Path $qa
if($Simulation){
    if($World -ne 'Solara'){throw 'Simulation requires the combined Solara and Solerna build.'}
    foreach($check in 'SolaraCheck','FtpCheck','SolernaCheck'){
        $startId=@{SolaraCheck=1;FtpCheck=10;SolernaCheck=11}[$check]
        $launch=@('/Engine/Maps/Entry','-SaveToUserDir','-NoP4','-NoSplash','-NoAnalytics','-NoSound','-Unattended','-NoCrashDialog',
            "-UserDir=""$qa""",'-nullrhi',"-Solara=$startId","-$check")
        $proc=Start-Process -FilePath $bin -ArgumentList $launch -WindowStyle Hidden -WorkingDirectory $exe.DirectoryName -PassThru
        try{
            if(!$proc.WaitForExit(240000)){$proc.Kill();throw "Timeout $check"}
            if($proc.ExitCode -ne 0){throw "Failed $check, code $($proc.ExitCode)"}
            Write-Output "PASS $check"
        }finally{$proc.Dispose()}
    }
    return
}
$cases=@(0)
if($World -eq 'Solara'){ $cases=if($EveryRoute){1..20}else{1,10,11,13} }
foreach($n in $cases){
    $session=Join-Path $qa "route-$n"
    $params=@('/Engine/Maps/Entry','-SaveToUserDir','-NoP4','-NoSplash','-NoAnalytics','-NoSound','-NoScreenMessages','-Unattended','-NoCrashDialog',
        "-UserDir=""$qa""","-DrivSession=""$session""",'-DrivSessionCheck','-DrivManualWatts=251','-DrivPersona=1','-KitBike=1','-KitHelmet=0','-RiderWeight=90','-RiderHeight=185')
    if($n){$params+=@("-Solara=$n",'-RideNow')}
    if($Shots){$params+=@('-RenderOffscreen','-DrivSessionShot','-windowed','-ResX=1440','-ResY=810','-preferNvidia')}
    else{$params+='-nullrhi'}
    $process=Start-Process -FilePath $bin -ArgumentList $params -WindowStyle Hidden -WorkingDirectory $exe.DirectoryName -PassThru
    try{
        if(!$process.WaitForExit(180000)){$process.Kill();throw "Timeout $session"}
        $problem=if(Test-Path "$session.error"){Get-Content "$session.error"}
        if($process.ExitCode -ne 0 -or !(Test-Path "$session.ready") -or (Get-Content "$session.ready") -ne 'ready'){
            throw "Failed $World/$n in $qa, code $($process.ExitCode) $problem"
        }
        if($Shots -and !(Test-Path "$session.png")){throw "Screenshot not saved in $qa"}
        Write-Output "PASS $World/$n $($exe.VersionInfo.ProductVersion) $session"
    }finally{$process.Dispose()}
}
