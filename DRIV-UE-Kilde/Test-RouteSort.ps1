[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder='OsloPluss',
      [switch]$MenuOnly)
$ErrorActionPreference='Stop'

$plan=@('ready','click guest','in','click watts','input 251','click manual')
if(!$MenuOnly){
    # Let the guest complete a ride to exercise both directions of the completion column.
    $plan+=@('click route:tryvann','click start','act skip','road','pedal 6098',
             'station 5880 5960','finish','wait','act routes')
}
$plan+='click route:oslo-spesial'
$checks=@()
foreach($case in @(
    @('','Norge','length',$true),
    @('sort:length','Norge','length',$false),
    @('region:Spania','Spania','length',$false),
    @('region:Belgia','Belgia','length',$false),
    @('region:Norge','Norge','length',$false),
    @('sort:length','Norge','length',$true),
    @('region:Spania','Spania','length',$true),
    @('region:Belgia','Belgia','length',$true),
    @('region:Norge','Norge','length',$true),
    @('sort:ascent','Norge','ascent',$false),
    @('sort:ascent','Norge','ascent',$true),
    @('sort:done','Norge','done',$true),
    @('sort:done','Norge','done',$false),
    @('sort:length','Norge','length',$true)
)){
    if($case[0]){$plan+="click $($case[0])"}
    $checks+=@{step=$plan.Count; country=$case[1]; field=$case[2]; descending=$case[3]}
    $plan+='route-order'
    if($checks.Count -in 1,2,7,8,10,12){$plan+="shot Sort-$($checks.Count)-$($case[1])"}
}
$options=@{Output=$Output;Work=$Work;Plan=$plan;Standalone=$true;TimeoutSeconds=420}
if($VersionFolder){$options.VersionFolder=$VersionFolder}
$previous=$env:DRIV_ROUTE_ORDER
try{
    $env:DRIV_ROUTE_ORDER=$null
    $qa=& "$PSScriptRoot\Test-Single.ps1" @options
}finally{
    $env:DRIV_ROUTE_ORDER=$previous
}
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$norway=@($state.routes | Where-Object region -eq 'Norge')
if($norway.Count -ne 17 -or 'oslo-free' -notin $norway.id -or 'enebakk' -notin $norway.id){
    throw "Missing Norwegian routes in $qa"
}
if(!$state.guest -or $state.error -or (!$MenuOnly -and (@($norway | Where-Object done).id -join ',') -ne 'tryvann')){
    throw "Unexpected guest state in $qa"
}
$rank=@{}
foreach($route in $state.routes){$rank[$route.id]=$rank.Count}
foreach($check in $checks){
    $key=$check.field
    $actual=[IO.File]::ReadAllLines("$qa\order-$($check.step).txt")
    $routes=@($state.routes | Where-Object {$_.region -eq $check.country -and $_.id -ne 'oslo-free'})
    $expected=@($routes | Sort-Object @{Expression={[double]$_.$key};Descending=$check.descending},
                                        @{Expression={$rank[$_.id]}})
    if($actual.Count -ne (1+$expected.Count) -or 'oslo-free' -in $actual -or
       ($check.country -eq 'Norge' -and $actual[0] -ne 'oslo-spesial') -or
       ($expected.Count -and $actual[0] -notin $expected.id) -or
       (($actual | Select-Object -Skip 1) -join ',') -ne ($expected.id -join ',')){
        throw "Wrong visible order or selection for $($check.country) on step $($check.step) in $qa"
    }
}
Write-Host 'PASS country folders, descending length by default, ascending and descending directions, stable ties and restored selection.'
$qa
