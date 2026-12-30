[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Work,
      [string]$VersionFolder='HamarSpania',[ValidateSet('Oslo','South','Hamar','Scenery')][string]$Region='Oslo')
$ErrorActionPreference='Stop'
$plan=@('ready','click guest','in','click watts','input 251','click manual')
switch ($Region) {
    Oslo { $routes=[ordered]@{'tryvann'=@(20,2800,5820);'kongsveien'=@(20,1810);'maridalen'=@(110,5200)} }
    South { $plan+='click region:Spania'; $routes=[ordered]@{'torrox-frigiliana'=@(20,3860,12600);'torrox-competa'=@(20,15440);'torrox-gran-vuelta'=@(2000)} }
    Hamar { $routes=[ordered]@{'hamar-gasbu'=@(18,6700,14880);'hamar-tangen'=@(3500);'ghettodromen'=@(18)} }
    Scenery { $routes=[ordered]@{'kopparen'=@(140,4640,9410);'lysebotn-opp'=@(16,2800);'enebakk'=@(75,34250)} }
}
$first=$true
foreach($id in $routes.Keys){
    if(!$first){$plan+='act routes'}
    $plan+=@("click route:$id",'click start','act skip','road')
    foreach($metres in $routes[$id]){
        $plan+=@("pedal $metres",'tick','tick',"shot $id-$metres",'key Tab','tick','tick',"shot $id-$metres-wide",'key Tab','tick')
        if($first -and $metres -eq $routes[$id][0]){$plan+="shot $id-hidden"}
        $plan+=@('key Tab','tick')
    }
    $plan+=@('finish','wait')
    $first=$false
}
$qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -VersionFolder $VersionFolder -Standalone -Plan $plan -TimeoutSeconds 480
if($qa -isnot [string]){$qa=$qa[-1]}
$state=[IO.File]::ReadAllText("$qa\state.json")|ConvertFrom-Json
if(!$state.guest -or $state.riding -or $state.error -or $state.mode -ne 'manual' -or $state.watts -ne 251){throw "Unexpected guest state in $qa"}
$qa
