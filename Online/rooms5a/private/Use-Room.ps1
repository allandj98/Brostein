[CmdletBinding(DefaultParameterSetName='Check')]
param(
    [Parameter(Mandatory)][string]$Endpoint,
    [Parameter(Mandatory,ParameterSetName='Windows')][string]$WindowsFolder,
    [Parameter(Mandatory,ParameterSetName='Mac')][string]$MacEngine,
    [Parameter(Mandatory,ParameterSetName='Mac')][string]$NewBuild
)
# Never change persistent settings, launch another shell or touch a running game.
$ErrorActionPreference='Stop'
$cfg=Get-Content -Raw -LiteralPath $Endpoint -Encoding utf8 | ConvertFrom-Json
if((($cfg.PSObject.Properties.Name | Sort-Object) -join ',') -cne 'host,port' -or
    $cfg.host -isnot [string] -or $cfg.host.Length -gt 253 -or
    $cfg.host -cnotmatch '\A(?=[a-zA-Z0-9.-]*[a-zA-Z])(?:[a-zA-Z0-9](?:[-a-zA-Z0-9]{0,61}[a-zA-Z0-9])?\.)+[a-zA-Z0-9](?:[-a-zA-Z0-9]{0,61}[a-zA-Z0-9])?\z' -or
    $cfg.host -match '\.(invalid|localhost)\z' -or
    ($cfg.port -isnot [int] -and $cfg.port -isnot [long]) -or
    ($cfg.port -ne 443 -and ($cfg.port -lt 1024 -or $cfg.port -gt 65535))){
    throw 'Use only the verified endpoint.json from the private room operator.'
}
if($PSCmdlet.ParameterSetName -eq 'Check'){
    Write-Output 'Endpoint format OK. No connections or settings changed.'
    return
}
$oldName=$env:BROSTEIN_ROOM_HOST
$oldPort=$env:BROSTEIN_ROOM_PORT
try {
    $env:BROSTEIN_ROOM_HOST=$cfg.host
    $env:BROSTEIN_ROOM_PORT=[string]$cfg.port
    if($PSCmdlet.ParameterSetName -eq 'Windows'){
        if([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT){throw 'Windows required.'}
        $dir=(Get-Item -LiteralPath $WindowsFolder).FullName
        $exe=Join-Path $dir 'DRIV-Unreal.exe'
        if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw 'Cannot find DRIV-Unreal.exe.'}
        if(Get-Process -Name 'DrivOslo*','Brostein-Group','DRIV-Unreal','Brostein' -ErrorAction SilentlyContinue){
            throw 'Finish the current ride and close Brostein first.'
        }
        Start-Process -FilePath $exe -WorkingDirectory $dir
    } else {
        if(!$IsMacOS){throw 'macOS required.'}
        $verify=Join-Path $PSScriptRoot '../../../MacRide/Standalone/Tests/Verify051.sh'
        if(!(Test-Path -LiteralPath $verify)){throw 'Use the complete Brostein checkout on Mac.'}
        & /bin/bash $verify $MacEngine $NewBuild
        if($LASTEXITCODE){throw 'Mac test build did not finish.'}
    }
} finally {
    $env:BROSTEIN_ROOM_HOST=$oldName
    $env:BROSTEIN_ROOM_PORT=$oldPort
}
