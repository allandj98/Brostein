[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder='OsloPluss')
$ErrorActionPreference='Stop'

# Give the isolated guest one genuine completion and then select a different ride.
$plan=@('ready','click guest','in','click watts','input 251','click manual',
        'click route:tryvann','click start','act skip','road','pedal 6098',
        'station 5880 5960','finish','wait','act routes','click route:oslo-spesial')
$checks=@()
foreach($key in 'length','ascent','done'){
    foreach($press in 1..3){
        $plan+="click sort:$key"
        $checks+=@{step=$plan.Count; field=$key; press=$press}
        $plan+='route-order'
        if($press -lt 3){$plan+="shot Sort-$key-$press"}
    }
}
$options=@{Output=$Output;Work=$Work;Plan=$plan;Standalone=$true;TimeoutSeconds=420}
if($VersionFolder){$options.VersionFolder=$VersionFolder}
$qa=& "$PSScriptRoot\Test-Single.ps1" @options
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
$catalogue=@($state.routes | Where-Object region -eq 'Norge')
# The service supplies all 17 rows. HubInput records the rendered hit
# targets, so the disabled Free Ride row must be absent on all nine passes.
$routes=@($catalogue | Where-Object id -ne 'oslo-free')
if($catalogue.Count -ne 17 -or $routes.Count -ne 16 -or
   @($routes.id | Sort-Object -Unique).Count -ne 16 -or 'enebakk' -notin $routes.id){
    throw "Expected 17 Norwegian rows including Enebakk Rundt and one Oslo Free Ride placeholder in $qa"
}
if(!$state.guest -or $state.error -or
   (@($routes | Where-Object done).id -join ',') -ne 'tryvann'){
    throw "Missing guest completion in $qa"
}
$rank=@{}
foreach($route in $routes){$rank[$route.id]=$rank.Count}
foreach($check in $checks){
    $key=$check.field
    $actual=[IO.File]::ReadAllLines("$qa\order-$($check.step).txt")
    $expected=$routes
    if($check.press -ne 3){
        $desc=($key -eq 'done') -ne ($check.press -eq 2)
        $expected=@($routes|Sort-Object @{Expression={[double]$_.$key};Descending=$desc},
                                      @{Expression={$rank[$_.id]}})
    }
    if($actual.Count -ne (1+$routes.Count) -or $actual[0] -ne 'oslo-spesial' -or 'oslo-free' -in $actual -or
       ($actual[1..$routes.Count] -join ',') -ne ($expected.id -join ',')){
        throw "Unexpected selection or order for $key on click $($check.press) in $qa"
    }
}
Write-Host 'PASS 17 Norway rows, 16 selectable courses, both sort directions, stable ties, completion and reset.'
$qa
