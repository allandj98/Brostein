[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder='HamarSpania',
      [ValidateSet('Hamar','Spania')][string]$Region='Hamar')
$ErrorActionPreference='Stop'
$plan=@('ready','click guest','in','click watts','input 251','click manual')
$routes=[ordered]@{'hamar-gasbu'=32384;'hamar-tangen'=79526}
if($Region -eq 'Spania'){
    $plan+='click region:Spania'
    $routes=[ordered]@{'torrox-frigiliana'=30706;'torrox-competa'=45952;'torrox-gran-vuelta'=68170}
}
$first=$true
foreach($id in $routes.Keys){
    if(!$first){$plan+='act routes'}
    $plan+=@("click route:$id","shot $id-menu",'click photo:1','click photo:2','click photo:0','click start','act skip','road')
    if($id -eq 'hamar-gasbu'){
        $plan+=@('pedal 18','station 18 53','shot Vikingskipet','pedal 14620','station 14620 14690','key E','tick','shot Reprise','pedal 16100','station 16100 16180','shot Nedkjoring','pedal 22492','station 8956 9600','shot Nybakke','pedal 22600','station 22600 22700','shot Hjem')
    }elseif($id -eq 'torrox-frigiliana'){
        $plan+=@('pedal 3870','station 3870 3940','shot Kyst')
    }
    $end=$routes[$id]
    $plan+=@("pedal $($end-45)","station $($end-45) $($end-1)","pedal $($end+12)",'tick','tick')
    if($Region -eq 'Spania'){$plan+=@('station 0 300',"shot $id-round")}
    $plan+=@('finish','wait',"shot $id-stats")
    $first=$false
}
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -VersionFolder $VersionFolder -Standalone -Plan $plan -TimeoutSeconds 400
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
if(!$state.guest -or $state.riding -or $state.error -or $state.mode -ne 'manual' -or $state.watts -ne 251){throw "Unexpected guest state in $qa"}
foreach($id in $routes.Keys){
    $entry=$state.routes|Where-Object id -eq $id
    if(!$entry.done -or !$entry.title -or $entry.title -notin $state.diary.name){throw "Completion missing for $id in $qa"}
}
$qa
