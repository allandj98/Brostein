[CmdletBinding()]
param(
    [string]$Destination = 'C:\workspace\DrivUEApp\Service',
    [string]$BuildRoot = 'C:\workspace\DrivUEService',
    [switch]$CoreOnly,
    [switch]$Standalone,
    [switch]$RunStandaloneTests,
    # Former fixed port identifies this build's existing local profile only.
    # Windows allocates both listening ports independently on every start.
    [ValidateRange(1025,65534)][int]$TestPort=42758,
    [switch]$GenerateOnly
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\..\SourceChecks.ps1"
$root=Split-Path (Split-Path $PSScriptRoot)
$legacy=Join-Path $root 'DRIV-Start'
$online=Join-Path $root 'Online'
$stage=Join-Path $BuildRoot ([guid]::NewGuid().ToString('N').Substring(0,8))
$app=Join-Path $stage 'output'
$src=Join-Path $stage 'src'
$utf8=[Text.UTF8Encoding]::new($false)
if($RunStandaloneTests -and !$Standalone){throw 'Use -Standalone for standalone tests.'}
if($Standalone){
    if(!$PSBoundParameters.ContainsKey('Destination')){$Destination='C:\workspace\DrivStandalone\Service'}
    foreach($old in 'node.exe','Preview','server','Online.txt','NODE-LICENSE.txt'){
        if(Test-Path -LiteralPath "$Destination\$old"){throw 'Use a clean destination without local test server files.'}
    }
}
$folders=@($src,$app)
if(!$Standalone){$folders+=@("$app\server","$app\Preview")}
foreach($p in $folders){
    $null=New-Item -ItemType Directory -Force -Path $p
}
function Get-ServiceSource([string]$Name) {
    return [IO.File]::ReadAllText((Join-Path $legacy $Name))
}
function Set-ServiceSource([string]$Name,[string]$Content) {
    [IO.File]::WriteAllText((Join-Path $src $Name),$Content,$utf8)
}
function Get-ServiceSlice([string]$Source,[string]$Body,[string]$Begin,[string]$End,[int]$Starts=1) {
    Assert-SourceCount $Source $Body $Begin $Starts
    Assert-SourceCount $Source $Body $End
    $from=$Body.IndexOf($Begin,[StringComparison]::Ordinal)
    $to=$Body.IndexOf($End,$from,[StringComparison]::Ordinal)
    if($to -lt 0){throw "$Source - end marker [$End] precedes [$Begin]"}
    return $Body.Substring($from,($to-$from))
}
function Set-ServiceReplacement([string]$Source,[string]$Body,[string]$Before,[string]$After){
    Assert-SourceCount $Source $Body $Before
    return $Body.Replace($Before,$After)
}
# WindowsBase is needed by the dispatcher for BLE callbacks. No legacy menus,
# XAML, PresentationFramework or Studio.dll in this process.
foreach($name in 'Konto','Nett','DagbokLager','DagbokTall','Fit','FtmsStyring','Motstand','RideBars','Puls','Plagg','Ryttervalg','Veistemme','GirTest','MotstandTest','Rutepakker','Ruteliste'){
    if($Standalone -and $name -in 'Konto','Nett','Rutepakker','Ruteliste','Ryttervalg'){continue}
    Copy-Item -LiteralPath "$legacy\$name.cs" -Destination $src
}
Copy-Item -LiteralPath "$root\DRIV-Beta\Bridge\DrivSensor.cs" -Destination $src
foreach($name in 'Backend','Sensors','Game','Groups','RideProgress'){
    if($Standalone -and $name -in 'Game','Groups'){continue}
    Copy-Item -LiteralPath "$PSScriptRoot\$name.cs" -Destination $src
}
if($Standalone){
    Copy-Item -LiteralPath "$PSScriptRoot\Standalone.cs" -Destination $src
    $riders=Get-ServiceSource 'Ryttervalg.cs'
    $riders=Set-ServiceReplacement 'Ryttervalg.cs' $riders 'new RiderGoal("Allan")' 'new RiderGoal("Nord")'
    $riders=$riders.Replace((Get-ServiceSlice 'Ryttervalg.cs' $riders '        new RiderGoal("Frozone"' '        new RiderGoal("Volt"'),("        new RiderGoal(string.Empty),"+[Environment]::NewLine)*4)
    $riders=Set-ServiceReplacement 'Ryttervalg.cs' $riders 'id>=0 && id<goals.Length' 'id>=0 && id<goals.Length && (id<2 || id>=6)'
    Set-ServiceSource 'Ryttervalg.cs' $riders
    $game=[IO.File]::ReadAllText("$PSScriptRoot\Game.cs")
    $game=Set-ServiceReplacement 'Game.cs' $game 'bool tour,Nett.Event ev,bool probe' 'bool tour,bool probe'
    $game=$game.Replace((Get-ServiceSlice 'Game.cs' $game '            if(ev!=null){' '            start.Arguments+=GearArgs();'),'')
    $game=Set-ServiceReplacement 'Game.cs' $game 'if(bridge!=null){bridge.Dispose();bridge=null;}' ''
    Set-ServiceSource 'Game.cs' $game
}
if($CoreOnly){
    Set-ServiceSource 'TemporaryExtras.cs' 'partial class Driv { void ResetExtras(){} void ExtraState(System.Collections.Generic.Dictionary<string,object> d){} bool ExtraAction(string a,string v){return false;} }'
}else{
    $extensions=Get-ChildItem -LiteralPath $PSScriptRoot -File | Where-Object {$_.Name -in 'Stats.cs','Equipment.cs','Extras.cs'}
    if(!$extensions){throw 'Missing statistics and equipment bridge.'}
    foreach($file in $extensions){Copy-Item -LiteralPath $file.FullName -Destination $src}
}
# Share the existing profile format, journal validation and recovery. Omit the
# store and all reward mutators from the Windows service at compile time.
$career=Get-ServiceSource 'Karriere.cs'
$career=$career.Replace((Get-ServiceSlice 'Karriere.cs' $career '    internal sealed class Item {' '    internal sealed class Chest {'),'')
$career=$career.Replace((Get-ServiceSlice 'Karriere.cs' $career '    internal readonly List<Item> Items' '    internal double Metres'),'')
$career=Set-ServiceReplacement 'Karriere.cs' $career '        LoadCatalog(home);' ''
$career=$career.Replace((Get-ServiceSlice 'Karriere.cs' $career '    // Editable balance table.' '    internal List<Time> Board('),'')
$career=$career.Replace((Get-ServiceSlice 'Karriere.cs' $career '    internal bool Record(string session,' '    // Read the newest snapshot' 2),'')
Set-ServiceSource 'Karriere.cs' $career
$tours=Get-ServiceSlice 'Turdata.cs' (Get-ServiceSource 'Turdata.cs') 'using System;' '    static void TestLiveChest('
$tours=$tours.Replace((Get-ServiceSlice 'Turdata.cs' $tours '    string lastRideGain=' '    string GearArgs()'),'    string lastRideGain="";'+[Environment]::NewLine)
$tours=$tours.Replace((Get-ServiceSlice 'Turdata.cs' $tours '        if(checkpoint){' '    void RecoverRides()'),@'
        if(checkpoint)return false;
        ArchiveTour(id,fields);
        SaveRideProgress(course,id,uuid,trainer,meters,climb,kcal,split,laps,mode.HasValue);
        return laps>0;
    }
'@ + [Environment]::NewLine)
Set-ServiceSource 'Turdata.cs' ($tours+'}')
$shared=@'
using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Globalization;
using System.Web.Script.Serialization;
'@
$solerna=Get-ServiceSlice 'Solerna.cs' (Get-ServiceSource 'Solerna.cs') 'sealed partial class Course' 'partial class Driv {'
Set-ServiceSource 'Solerna.cs' ($shared+[Environment]::NewLine+$solerna)
$model=$shared+[Environment]::NewLine+'partial class Driv {'+[Environment]::NewLine
$model+=Get-ServiceSlice 'Hjelmer.cs' (Get-ServiceSource 'Hjelmer.cs') '    static Outfit HelmetModel' '    int helmetGroup;'
$model+=Get-ServiceSlice 'Dagbok.cs' (Get-ServiceSource 'Dagbok.cs') '    static string Jval(' '    void DiaryButton('
Set-ServiceSource 'Parts.cs' ($model+'}')
# Only the installed Shipping game selected by ID can be launched.
$data=Get-ServiceSource 'Data.cs'
$data=Set-ServiceReplacement 'Data.cs' $data 'if(!Installed(kong)&&Installed(stable))kong=stable;' ''
$data=Set-ServiceReplacement 'Data.cs' $data 'if(IsIsland&&(folder!=null||!IslandInstalled))' 'if(IsIsland&&(folder==null||Atlas==null||!File.Exists(Data)))'
$editor=Get-ServiceSlice 'Data.cs' $data '        if(folder==null){' '            string bin=Path.Combine(folder,'
$data=$data.Replace($editor,'        if(folder==null)throw new InvalidDataException("Mangler spillfiler.");{'+[Environment]::NewLine)
$data=Set-ServiceReplacement 'Data.cs' $data 'if(!File.Exists(exe))exe=Path.Combine(bin,"DrivOslo.exe");' ''
if($Standalone){
    $data=Set-ServiceReplacement 'Data.cs' $data 'internal double Kg=90;' 'internal double Kg=75;'
    $data=Set-ServiceReplacement 'Data.cs' $data '0,0,185,1};' '0,0,175,1};'
    $data=$data.Replace((Get-ServiceSlice 'Data.cs' $data '        if(File.Exists(Path.Combine(root,"Online.txt"))){' '        return list;'),'')
    $data=Set-ServiceReplacement 'Data.cs' $data 'if(!File.Exists(Path.Combine(root,"Online.txt")))list.AddRange(IslandRoutes(sol));' 'list.AddRange(IslandRoutes(sol));'
    $data=$data.Replace((Get-ServiceSlice 'Data.cs' $data '    internal static List<Course> ExtraRoutes(' '    double[] curve;'),'')
    $data=$data.Replace((Get-ServiceSlice 'Data.cs' $data '    internal static string Engine(){' '    internal ProcessStartInfo Launch('),'')
    $data=$data.Replace((Get-ServiceSlice 'Data.cs' $data '        string cache=@' '        string cmd='),'')
    $data=$data.Replace((Get-ServiceSlice 'Data.cs' $data '        if(folder==null&&Directory.Exists(cache))' '        if(preview)cmd+='),'')
}
Set-ServiceSource 'Data.cs' $data
if(!$Standalone){
$node=(Get-Command node.exe -CommandType Application | Select-Object -First 1).Source
if([int](& $node -p "process.versions.node.split('.')[0]") -lt 24){throw 'Local testing requires Node.js 24 or later.'}
Set-ServiceSource 'Runtime.cs' ('partial class Driv { const string RuntimeNode=@"'+$node.Replace('"','""')+'"; }')
# Keep the previous local account folder and Windows-protected login across
# restarts. Only the bundled simulated account uses these stable identifiers.
$apiId="http://127.0.0.1:$TestPort"
$authId="http://127.0.0.1:$($TestPort+1)"
$account=Get-ServiceSource 'Konto.cs'
$account=Set-ServiceReplacement 'Konto.cs' $account 'purpose=Encoding.UTF8.GetBytes("DRIV/desktop/v1/"+Api.Root+"/"+origin);' ('if(origin!=Driv.LocalAuthOrigin)throw new InvalidDataException("Uventet lokal innloggingstjeneste.");'+[Environment]::NewLine+'        purpose=Encoding.UTF8.GetBytes("DRIV/desktop/v1/'+$apiId+'/'+$authId+'");')
Set-ServiceSource 'Konto.cs' $account
# Test-only, with a fresh in-memory account and organiser credential per
# launch. No production endpoint, old packs or external requests.
$server=[IO.File]::ReadAllText("$online\Preview\local-server.mjs")
$server=Set-ServiceReplacement 'local-server.mjs' $server "const host = '127.0.0.1', authPort = 42749, gamePort = 42748;" "const host = '127.0.0.1'; let authPort;"
$server=Set-ServiceReplacement 'local-server.mjs' $server "const authOrigin = 'http://' + host + ':' + authPort;" ''
$server=Set-ServiceReplacement 'local-server.mjs' $server 'async function bind(server, port)' 'async function bind(server)'
$server=Set-ServiceReplacement 'local-server.mjs' $server 'server.listen({host,port,exclusive:true});' 'server.listen({host,port:0,exclusive:true});'
$server=Set-ServiceReplacement 'local-server.mjs' $server "await once(server, 'listening');" "await once(server, 'listening'); return server.address().port;"
$server=Set-ServiceReplacement 'local-server.mjs' $server '  await bind(createServer(' '  authPort = await bind(createServer('
$server=Set-ServiceReplacement 'local-server.mjs' $server '}, authRequest),authPort);' "}, authRequest)); const authOrigin = 'http://' + host + ':' + authPort;"
$server=Set-ServiceReplacement 'local-server.mjs' $server '  await bind(makeServer(' '  const gamePort = await bind(makeServer('
$server=Set-ServiceReplacement 'local-server.mjs' $server 'anonKey}),gamePort);' 'anonKey}));'
$obsolete=Get-ServiceSlice 'local-server.mjs' $server '  const folder = process.argv[2];' '  // Keep the account lookup'
$server=$server.Replace($obsolete,'  const adminToken = randomBytes(32).toString("hex");'+[Environment]::NewLine)
$server=Set-ServiceReplacement 'local-server.mjs' $server 'makeServer({host,folder,database:' 'makeServer({host,adminToken,database:'
$server=Set-ServiceReplacement 'local-server.mjs' $server "console.log('READY');" "console.log('READY', gamePort, authPort, adminToken);"
[IO.File]::WriteAllText("$app\Preview\local-server.mjs",$server,$utf8)
foreach($name in 'downloads','rides','server'){Copy-Item -LiteralPath "$online\server\$name.mjs" -Destination "$app\server"}
$access=[IO.File]::ReadAllText("$online\server\access.mjs")
$access=Set-ServiceReplacement 'access.mjs' $access "account:digest(endpoint + '/' + id)" "account:digest('$authId/' + id)"
[IO.File]::WriteAllText("$app\server\access.mjs",$access,$utf8)
}
if($GenerateOnly){return}
Copy-Item -LiteralPath "$legacy\Utstyr.csv" -Destination $app
foreach($name in 'DRIV-Beta','DRIV-Kongsveien','Solara'){
    $path="$app\$name\Content\DrivData"
    $null=New-Item -ItemType Directory -Path $path -Force
    if($name -eq 'Solara'){
        foreach($folder in 'Solara','Solerna'){
            $null=New-Item -ItemType Directory -Path "$path\$folder" -Force
            Get-ChildItem -LiteralPath "$root\$name\Content\DrivData\$folder" -File | Where-Object {$_.Extension -eq '.csv' -or $_.Name -eq 'menu.json'} | Copy-Item -Destination "$path\$folder"
        }
    }else{
        if($name -eq 'DRIV-Beta'){
            foreach($road in 'lysebotn','kopparen','sorkedalen','tryvann-tarn'){
                $csv="$root\$name\Content\DrivData\$road.csv"
                if(Test-Path -LiteralPath $csv){Copy-Item -LiteralPath $csv -Destination $path}
            }
        }
        $profile=if($name -eq 'DRIV-Beta'){'tryvann'}else{'kongsveien'}
        Copy-Item -LiteralPath "$root\$name\Content\DrivData\$profile.csv" -Destination $path
    }
}
$framework="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
$gac="$env:WINDIR\Microsoft.NET\assembly\GAC_MSIL"
$meta=Get-ChildItem -Path "$([Environment]::GetFolderPath('ProgramFilesX86'))\Windows Kits\10\UnionMetadata\10.*\Windows.winmd" -File | Sort-Object FullName | Select-Object -Last 1
$options=@('/nologo','/optimize+','/target:winexe','/main:Driv','/platform:x64','/define:DRIV_GUI','/codepage:65001',"/out:$app\Service.exe",'/r:System.Net.Http.dll','/r:System.Security.dll','/r:System.Web.Extensions.dll',"/r:$framework\WPF\WindowsBase.dll","/r:$($meta.FullName)")
foreach($lib in 'System.Runtime','System.Runtime.WindowsRuntime','System.Runtime.InteropServices.WindowsRuntime','System.Speech'){
    $dll=Get-ChildItem -Path "$gac\$lib\v4.0_4.0.0.0_*\$lib.dll" -File | Select-Object -First 1
    if(!$dll){throw "Missing $lib"}
    $options+="/r:$($dll.FullName)"
}
if($Standalone){$options+='/define:STANDALONE'}
& "$framework\csc.exe" @options "$src\*.cs"
if($LASTEXITCODE){throw "Service build failed in $stage"}
$read=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes("$app\Service.exe"))
if($read.GetReferencedAssemblies().Name -match '^Presentation'){throw 'Unexpected legacy UI dependency'}
$test=Start-Process -FilePath "$app\Service.exe" -WindowStyle Hidden -Wait -PassThru -ArgumentList '--sensor-test'
if($test.ExitCode){throw "Sensor test failed $($test.ExitCode)"}
if($RunStandaloneTests){
    $qa="$stage\QA"
    $null=New-Item -ItemType Directory -Path $qa
    Copy-Item -LiteralPath $app -Destination "$qa\Service" -Recurse
    $qaOptions=@($options | Where-Object {$_ -notlike '/out:*'})+@('/define:STANDALONE_TEST',"/out:$qa\Service\Mock.exe")
    & "$framework\csc.exe" @qaOptions "$src\*.cs" "$PSScriptRoot\FakeClaimHandler.cs"
    if($LASTEXITCODE){throw "Test compiler failed in $stage"}
    & "$PSScriptRoot\Test-Standalone.ps1" -QaRoot $qa
}
$null=New-Item -Path $Destination -ItemType Directory -Force
foreach($entry in (Get-ChildItem -LiteralPath $app)){Copy-Item -LiteralPath $entry.FullName -Destination $Destination -Recurse -Force}
Write-Output "Built and tested $Destination\Service.exe from $stage"
