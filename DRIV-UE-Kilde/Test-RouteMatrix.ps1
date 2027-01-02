# Run in an isolated, fully mounted Windows test package. No signed-in rider.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][string]$Work,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder='U4',
    [string[]]$Only=@(),
    [ValidateRange(1,15)][int]$BatchSize=8
)
$ErrorActionPreference='Stop'
$slot="$Output\DRIV-Spill\$VersionFolder"
$catalog=Get-Content -LiteralPath "$slot\catalog.json" -Raw -Encoding UTF8|ConvertFrom-Json
$ids=[ordered]@{}
foreach($route in $catalog.routes){
    foreach($id in (@($route.id)+@($route.variants))){
        if(!$id){continue}
        if($id -cnotmatch '^[a-z0-9-]+$' -or $ids.Contains($id)){throw "Invalid or duplicate route $id"}
        $ids[$id]=$route.country
    }
}
if($catalog.routes.Count -ne 50 -or $ids.Count -ne 67){throw 'Expected 50 routes and 17 variants.'}
$wanted=@($ids.Keys)
if($Only.Count){
    foreach($id in $Only){if(!$ids.Contains($id)){throw "Unknown route $id"}}
    $wanted=$Only
}
$previous=$env:DRIV_ACTIVE_ROUTES
$failures=@()
try{
    $env:DRIV_ACTIVE_ROUTES=($ids.Keys -join ',')
    for($i=0;$i -lt $wanted.Count;$i+=$BatchSize){
        $batch=$wanted[$i..([Math]::Min($i+$BatchSize,$wanted.Count)-1)]
        $plan=@('ready','click guest','in','click watts','input 251','click manual','route-plan')
        $steps=[ordered]@{}
        foreach($id in $batch){
            $plan+=@("click region:$($ids[$id])","click route:$id")
            $steps[$id]=$plan.Count
            $plan+=@('route-plan','click start','road','ride-plan')
            if($id -in 'tryvann','rvvblue','calperates','fr-huez'){
                $plan+=@('sky50 12 0 0','pedal 220','tick','tick',"shot $id")
            }
            $plan+=@('finish','wait','act routes')
        }
        try{
            $qa=& "$PSScriptRoot\Test-Single.ps1" -Output $Output -Work $Work -VersionFolder $VersionFolder -Plan $plan -Standalone -TimeoutSeconds (60+22*$batch.Count)
            $qa=@($qa)[-1]
            foreach($id in $batch){
                $index=$steps[$id]
                $card=[IO.File]::ReadAllText("$qa\menu-$index.txt").Trim().Split('|')
                $ride=[IO.File]::ReadAllText("$qa\plan-$($index+3).txt").Trim().Split('|')
                if($card[0] -cne $id -or $ride[0] -cne $id -or $ride[1] -ne '251' -or
                    [int]$card[5] -lt 2 -or [int]$card[6] -lt 2){throw "Route, map, profile or power mismatch for $id"}
                Write-Host "STARTED $id 251W $($card[2]) $qa"
            }
            $state=Get-Content -LiteralPath "$qa\state.json" -Raw -Encoding UTF8|ConvertFrom-Json
            if(!$state.guest -or $state.error -or $state.riding -or $state.diaryTrainer.Count -or $state.records.Count){
                throw 'Unexpected persistent results or incomplete return to guest lobby.'
            }
            Write-Host "PASS $batch"
        }catch{
            $failures+=$batch
            Write-Warning "Batch $batch failed. $_"
        }
    }
}finally{$env:DRIV_ACTIVE_ROUTES=$previous}
if($failures.Count){throw "Check batches containing $failures"}
Write-Host "PASS $($wanted.Count) route starts in Unreal."