param(
    [string]$Folder="Selector48",
    [int]$X=1280,
    [int]$Y=720,
    [switch]$Photos,
    [switch]$PlanOnly,
    [switch]$CheckOnly
)
# Use the isolated QA profile and official launcher wrapper. Every click below
# must be available in Slate. The launched Champs ride proves planner wattage
# did not change the actual manual input.
$ErrorActionPreference="Stop"
$wd=[IO.Path]::GetFullPath("$PSScriptRoot\..\..\..\..")
if($Folder -notmatch '^[A-Z0-9_-]+$'){throw 'Bad test directory name'}
$qa="$wd\$Folder"
$steps=[Collections.Generic.List[string]]::new()
$checks=[ordered]@{}
function Record-Selector48([string]$key,[string[]]$actions){
    foreach($action in $actions){$steps.Add($action)}
    $checks[$key]=$steps.Count
    $steps.Add('route-index')
}
Record-Selector48 'all' @('ready','click guest','in','click watts','input 220','click manual','act edit:kg','input 90','click accept','click region:')
foreach($name in 'Norge','Belgia','Spania','Frankrike'){Record-Selector48 $name @("click region:$name")}
$steps.Add('shot France')
$areas=[ordered]@{paris=3;roubaix=3;azur=3;ventoux=3;oisans=2;galibier=2}
foreach($area in $areas.Keys){
    $steps.Add('click areas')
    if($area -eq 'paris'){$steps.Add('shot Areas')}
    Record-Selector48 "area-$area" @("click area:$area")
    $steps.Add("shot Area-$area")
}
$steps.Add('click resetfilters')
$queries=[ordered]@{
    'Alpe d Huez'='fr-huez';'alpedhuez'='fr-huez';"Alpe d’Huez"='fr-huez';'Eze'='fr-corniches';
    'Galibier'='fr-galibier';'Bedoin'='fr-bedoin';'Arenberg'='fr-enfer';'Madone'='fr-madone';
    'Monaco'='fr-riviera';'Rue Lepic'='fr-montmartre';'Champs Elysees'='fr-champs';'Paris Roubaix'='fr-roubaix';
    'Malaucene'='fr-malaucene';'Éze'='fr-corniches'
}
foreach($query in $queries.Keys){
    Record-Selector48 "search-$query" @('click search',"input $query")
    $steps.Add('click clearsearch')
}
Record-Selector48 'ascending' @('click sort:time')
Record-Selector48 'descending' @('click sort:time')
Record-Selector48 'champs' @('click route:fr-champs')
foreach($time in 60,90,120,150,180){
    Record-Selector48 "budget-$time" @("click limit:$time")
    if($time -eq 60){$steps.Add('shot ShortOption')}
}
Record-Selector48 'plan300' @('click limit:0','click planwatts','input 300','click accept')
Record-Selector48 'plan280' @('click planwatts','input 280','click accept')
Record-Selector48 'classic' @('click filters','click kind:classic','click back')
Record-Selector48 'stone' @('click resetfilters','click filters','click flag:stone','shot Filters','click back')
Record-Selector48 'finished' @('click resetfilters','click filters','click flag:completed','click back')
Record-Selector48 'unfinished' @('click filters','click flag:unfinished','click back')
$steps.Add('click resetfilters')
$variants='champs-4','grand-seine','arenberg','riviera-retour','madone-monaco','bedoin-retour','malaucene-retour','sault-retour','telegraphe-valloire','telegraphe-galibier','galibier-double','galibier-valloire'
foreach($id in $variants){
    Record-Selector48 "variant-$id" @("click route:fr-$id")
    $steps.Add("shot Variant-$id")
}
Record-Selector48 'warmup' @('click oslo','click fr:15','click fr:higher','click fr:training','click fr:steady','shot WarmUp','click oslo')
Record-Selector48 'favorite' @('click favorite','click filter:favorites')
Record-Selector48 'restored' @('click region:Frankrike')
Record-Selector48 'english' @('act language','click route:fr-galibier','shot Descent','click route:fr-champs','shot ChampsEN')
foreach($action in 'click oslo','click fr:night','shot Evening','click oslo','click start','act skip','road','ride-plan','shot Rider','finish','wait','act routes','route-plan','click quit','click exit','hold'){$steps.Add($action)}
if($PlanOnly){$steps;return}
$name48="src\DRIV-UE-Kilde\Hub\QA\$Folder-plan.txt"
if(!$CheckOnly){
    if(Test-Path "$wd\$name48"){throw "Existing plan $Folder"}
    [IO.File]::WriteAllLines("$wd\$name48",$steps,[Text.UTF8Encoding]::new($false))
    & "$wd\run48.ps1" -Place "$wd\Preview\DRIV-Spill\Test48" -Folder $Folder -Route fr-champs -Power 220 -X $X -Y $Y -Custom $name48 -CloseButton -Limit 960
}
if((Get-Content "$qa\plan.txt" -Raw -Encoding UTF8).Trim() -ne ($steps -join [Environment]::NewLine)){throw 'Scenario mismatch'}
$state=Get-Content "$qa\state.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$byId=@{}
foreach($c in $state.routes){$byId[$c.id]=$c}
$rows=[ordered]@{}
$controls=@{}
foreach($label in $checks.Keys){
    $k=$checks[$label]
    $records=@(Get-Content "$qa\index-$k.txt" -Encoding UTF8)
    $ctrl=([IO.File]::ReadAllText("$qa\filter-$k.txt")).Split('|')
    $controls[$label]=$ctrl
    if($records[0] -ne $ctrl[0] -or $ctrl[2] -ne 220){throw "Selection/manual power $label"}
    if($ctrl[3] -ne $controls.all[3] -or $ctrl[4] -ne $controls.all[4]){throw "Trainer target changed $label"}
    $seen=@{}
    $rows[$label]=@(
        foreach($entry in $records | Select-Object -Skip 1){
            $id,$s,$area=$entry.Split('|')
            $c=$byId[$id]
            if(!$c -or [int]$s -le 0 -or $id -eq 'oslo-free'){throw "Invalid row $label $entry"}
            $family=if($c.parent){$c.parent}else{$id}
            if($seen.ContainsKey($family)){throw "Duplicate family $label $entry"}
            $seen[$family]=$true
            if($id.StartsWith('fr-')){
                $field='seconds'+$ctrl[1]
                $expected=[int]$c.$field
                if($id -in 'fr-galibier-valloire','fr-galibier' -and $label -in 'warmup','favorite','restored','english'){$expected+=900}
                if($expected -ne [int]$s){throw "Plan $label $entry expected $expected"}
            }
            [pscustomobject]@{id=$id;family=$family;sec=[int]$s;area=$area;length=[int]$c.length}
        }
    )
    if($label -in 'all','Norge','Spania','Belgia','Frankrike'){
        $values=@($rows[$label] | ForEach-Object {$_.length})
        if(($values -join ',') -ne (($values | Sort-Object -Descending) -join ',')){throw "Not longest first $label"}
    }
}
foreach($pair in @{all=50;Norge=25;Belgia=3;Spania=6;Frankrike=16;classic=3;finished=0;unfinished=16;favorite=1}.GetEnumerator()){
    if($rows[$pair.Key].Count -ne $pair.Value){throw "Count $($pair.Key) $($rows[$pair.Key].Count) vs $($pair.Value)"}
}
foreach($area in $areas.Keys){
    $items=$rows["area-$area"]
    if($items.Count -ne $areas[$area] -or @($items | Where-Object area -ne $area).Count){throw "Area $area"}
}
foreach($query in $queries.Keys){
    if($rows["search-$query"].family -notcontains $queries[$query]){throw "No match for $query"}
}
foreach($label in 'ascending','descending'){
    $seconds=$rows[$label].sec
    if(($seconds -join ',') -ne (($seconds | Sort-Object -Descending:($label -eq 'descending')) -join ',')){throw "Time order $label"}
}
foreach($time in 60,90,120,150,180){
    foreach($r in $rows["budget-$time"]){if($r.sec -gt $time*60){throw "Time limit $time failed for $($r.id)"}}
}
if($byId['fr-champs'].seconds220 -gt 3600 -and $byId['fr-champs-4'].seconds220 -le 3600 -and $rows['budget-60'].id -notcontains 'fr-champs-4'){throw 'No short option'}
if($controls['budget-60'][0] -ne 'fr-champs'){throw 'Unrequested change of variant'}
if($controls.plan300[1] -ne 300 -or $controls.plan280[1] -ne 280){throw 'Planning watts did not change'}
foreach($id in $variants){
    $label="variant-$id"
    if($controls[$label][0] -ne "fr-$id" -or $rows[$label].id -notcontains "fr-$id"){throw "Wrong variant $id"}
    if($Photos -and ($controls[$label][7] -ne 1 -or $controls[$label][8] -ne 1)){throw "Missing photos $id"}
}
if($rows.favorite.id -ne 'fr-galibier-valloire' -or $rows.restored.id -notcontains 'fr-galibier-valloire'){throw 'Lost favorite or variant'}
foreach($r in $rows.stone){if($byId[$r.id].cobbles -le 0){throw "Invalid cobblestone filter $($r.id)"}}
foreach($action in $steps){
    if(!$action.StartsWith('shot ')){continue}
    $png=[IO.File]::ReadAllBytes("$qa\$($action.Substring(5)).png")
    $width=$png[18]*256+$png[19]
    $height=$png[22]*256+$png[23]
    if($width -ne $X -or $height -ne $Y){throw "Wrong viewport for $action. Read $width x $height"}
}
$summary="PASS $Folder. $X x $Y. $($checks.Count) route lists, $($queries.Count) searches, $($variants.Count) variants, sorting, areas, time limits, warm-up, favorites, 220 W ride with planner at 280 W and trainer target unchanged."
[IO.File]::WriteAllText("$qa\selector-result.txt",$summary)
$summary
