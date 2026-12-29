# Run once per scenario. Keep DRIV in the foreground during capture.
param(
    [Parameter(Mandatory)][string]$PresentMon,
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$Build,
    [Parameter(Mandatory)][string]$Graphics,
    [Parameter(Mandatory)][ValidateSet('menu','tryvann','kongsveien','solerna-13','long')][string]$Scenario,
    [Parameter(Mandatory)][ValidateRange(1,3)][int]$Run
)
$ErrorActionPreference='Stop'
$game=@(Get-Process -Name DrivOslo-Win64-Shipping)
if($game.Count -ne 1){throw 'Expected one running DRIV Shipping process'}
$game=$game[0]
$tool=Get-Item -LiteralPath $PresentMon
$dir=New-Item -ItemType Directory -Path (Join-Path $Output "$Scenario-$Run")
$duration=if($Scenario -eq 'long'){3600}else{300}
$meta=[ordered]@{
    scenario=$Scenario.ToLowerInvariant()
    run=$Run
    build=$Build
    executableSha256=(Get-FileHash -LiteralPath $game.Path).Hash
    manualWatts=251
    graphics=$Graphics
    cpu=@((Get-CimInstance Win32_Processor).Name)
    gpu=@(Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion)
    ramGiB=[math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory/1GB,1)
    windows=(Get-CimInstance Win32_OperatingSystem).Version
    presentMon=$tool.VersionInfo.FileVersion
    process=$game.Id
    loadSeconds=$null
}
$csv=Join-Path $dir.FullName 'frames.csv'
Read-Host 'Enter, then switch to DRIV. Start the selected ride now (or stay in menu)' | Out-Null
Read-Host 'Press Enter when riding or menu is ready. Return to DRIV within 5 seconds' | Out-Null
Start-Sleep -Seconds 35
$argsList="--process_id $($game.Id) --v1_metrics --timed $duration --terminate_after_timed --output_file `"$csv`""
$monitor=Start-Process -FilePath $tool.FullName -ArgumentList $argsList -PassThru -WindowStyle Hidden
$clock=[Diagnostics.Stopwatch]::StartNew()
$memory=while(!$monitor.HasExited){
    $game.Refresh()
    if($game.HasExited){throw 'DRIV exited during capture'}
    [pscustomobject]@{
        seconds=[int][math]::Floor($clock.Elapsed.TotalSeconds)
        privateBytes=$game.PrivateMemorySize64
        workingSet=$game.WorkingSet64
    }
    if($monitor.WaitForExit(5000)){break}
    if($clock.Elapsed.TotalSeconds -gt $duration+30){throw 'PresentMon timeout'}
}
if($monitor.ExitCode -ne 0 -or !(Test-Path -LiteralPath $csv)){throw 'PresentMon failed. Check ETW permissions and CLI version.'}
$memory | Export-Csv "$dir\memory.csv" -NoTypeInformation
if($Scenario -ne 'menu'){
    $load=Read-Host 'Measured seconds from Start to first moving frame (decimal point)'
    if($load -notmatch '^[0-9]+([.,][0-9]+)?$'){throw 'Invalid load time'}
    $meta.loadSeconds=[double]::Parse($load.Replace(',','.'),[Globalization.CultureInfo]::InvariantCulture)
}
$meta | ConvertTo-Json -Depth 4 | Set-Content "$dir\run.json" -Encoding UTF8
