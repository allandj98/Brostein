[CmdletBinding()]
param([string]$Output='C:\workspace\DrivUEHub\Portable',
      [string]$Worlds='C:\workspace\DrivUEworlds\Ready',
      [string]$Service='C:\workspace\DrivUEApp\Service',
      [string]$Hub='C:\workspace\DrivUEHub\Project\Binaries\Win64\DrivOslo-Win64-Shipping.exe',
      [string]$Node='', [string]$License='', [switch]$Update,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$VersionFolder)
$ErrorActionPreference='Stop'
if($Node -and $License -and (Get-Item -LiteralPath $Node).VersionInfo.ProductMajorPart -ne 26){
    throw 'Package only Node.js 26.'
}
$base='DRIV-Spill'
if($VersionFolder){$base=Join-Path $base $VersionFolder}
$assets=Join-Path $Output $base
$exe=Join-Path $Output 'DRIV-Unreal.exe'
$relative=Join-Path $base 'Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe'
if(!$Update -and ((Test-Path $assets) -or (Test-Path $exe))){throw 'Use fresh staging folder or -Update.'}
if(!(Test-Path "$Service\Service.exe") -or !(Test-Path $Hub)){throw 'Build service and Hub before packaging.'}
& "$PSScriptRoot\Join-RouteData.ps1"
foreach($world in 'DRIV-Beta'){
    $from="$Worlds\$world"
    $to="$assets\Worlds\$world"
    if(!(Test-Path "$from\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe")){throw "Not ready: $world"}
    if(!$Update -or !(Test-Path $to)){
        & robocopy.exe $from $to /E /R:1 /W:1 /XJ /NFL /NDL /NJH /NJS /NP
        if($LASTEXITCODE -ge 8){throw "Copy failed: $world"}
    }
}
$norway=[IO.Directory]::CreateDirectory("$assets\Worlds\DRIV-Beta\DrivOslo\Content\Rides\Norge\DrivData")
& "$PSScriptRoot\Expand-HamarSpania.ps1" -Destination $norway.FullName
foreach($model in 'hamar-arena','hamar-flora','hamar-extra0','hamar-extra1','hamar-extra2','hamar-extra3','hamar-extra4','hamar-extra5'){
    $mesh=Join-Path (Split-Path $PSScriptRoot) "DRIV-Beta\Content\DrivData\$model.bin"
    Copy-Item -LiteralPath $mesh -Destination $norway.FullName -Force
}
foreach($road in 'calpecosta','calpevall','calperates','rvvblue','rvvyellow','rvvred','hamar-gasbu','hamar-tangen','torrox-frigiliana','torrox-competa','torrox-gran-vuelta','lysebotn','kopparen','sorkedalen','sorkedalen-scene','tryvann-tarn','maridalen','maridalen-scene','dawn-patrol','dawn-patrol-scene','enebakk','enebakk-scene','enebakk-roadside','enebakk-stops','oslo-places','tryvann-lots','oslo-free','oslo-free-edges','oslo-free-nodes','oslo-free-scene','ring3','ring3-scene','grefsen','grefsen-scene','ekeberg','ekeberg-scene','oslo-3-kings','oslo-3-kings-retur','oslo-spesial','oslo-spesial-retur'){
    $csv=Join-Path (Split-Path $PSScriptRoot) "DRIV-Beta\Content\DrivData\$road.csv"
    Copy-Item -LiteralPath $csv -Destination $norway.FullName -Force
    if($road -like 'calpe*'){
        foreach($ending in '.bin','-green.bin','-places.bin'){
            Copy-Item (Join-Path (Split-Path $csv) ($road+$ending)) $norway.FullName -Force
        }
        if($road -eq 'calpecosta'){Copy-Item (Join-Path (Split-Path $csv) 'calpe-relief.bin') $norway.FullName -Force}
    }
    if($road -like 'rvv*'){Copy-Item -LiteralPath ([IO.Path]::ChangeExtension($csv,'.be')) -Destination $norway.FullName -Force}
}
Copy-Item -LiteralPath (Join-Path (Split-Path $PSScriptRoot) 'DRIV-Beta\Content\DrivData\oslo-horizon.bin') -Destination $norway.FullName -Force
Copy-Item -LiteralPath (Join-Path (Split-Path $PSScriptRoot) 'Web\Oslo.wav') -Destination "$assets\Worlds\DRIV-Beta\DrivOslo\Content\Rides\Norge\DrivData\Oslo.wav" -Force
$maps=Join-Path $assets 'Worlds\DRIV-Beta\DrivOslo\Content\Rides\Maps'
$null=New-Item -Type Directory -Force -Path $maps
Copy-Item -Path (Join-Path (Split-Path $PSScriptRoot) 'DRIV-Beta\Route\Atlas\Maps\*.dmap') -Destination $maps -Force
Copy-Item -Path (Join-Path (Split-Path $PSScriptRoot) 'DRIV-Beta\Route\Atlas\*.txt') -Destination $assets -Force
Copy-Item -LiteralPath (Join-Path (Split-Path $PSScriptRoot) 'docs\Oppdatering1.md') -Destination $assets -Force
foreach($guide in 'Oppdatering2.md','U2-trening.md','U2-rulle-og-styre.md','U2-analyse.md'){
    Copy-Item -LiteralPath (Join-Path (Split-Path $PSScriptRoot) "docs\$guide") -Destination $assets -Force
}
[IO.File]::WriteAllText("$assets\Versjon.txt","DRIV for Windows · Unreal Engine 5.9 · Oppdatering 1, 2 og 3`r`nTrening, SIM og ERG, Ghost Rider, minikart, dagbok, rytter, grafikk og lyd.`r`nSe Oppdatering2.md for taster og Kartkilder.txt for kartkilder.`r`n",[Text.UTF8Encoding]::new($false))
$photos=Join-Path $assets 'Worlds\DRIV-Beta\DrivOslo\Content\Rides\RoutePhotos'
$null=New-Item -ItemType Directory -Force -Path $photos
Copy-Item "$PSScriptRoot\RoutePhotos\*.jpg" -Destination $photos -Force
& "$PSScriptRoot\Expand-Kopparen.ps1" -Destination $norway.FullName
foreach($name in 'Sorkedalen','Maridalen','Dawn-Patrol','Enebakk-Rundt','Ring3','Oslo-3-kings','Oslo-spesial'){
    Copy-Item -LiteralPath (Join-Path (Split-Path $PSScriptRoot) "Start-$name.cmd") -Destination $Output -Force
}
# Each course uses the same shaders, window and Unreal runtime. Only the
# sampled paths, meshes and route-specific data differ between worlds.
foreach($world in 'DRIV-Kongsveien'){
    $from=Join-Path (Split-Path $PSScriptRoot) "$world\Content\DrivData"
    $to="$assets\Worlds\DRIV-Beta\DrivOslo\Content\Rides\$world\DrivData"
    $rig='rider.drv'
    if(!(Test-Path "$from\$rig")){throw "Missing ride data: $from"}
    & robocopy.exe $from $to /E /R:1 /W:1 /XJ /NFL /NDL /NJH /NJS /NP
    if($LASTEXITCODE -ge 8){throw "Data copy failed: $world"}
}
Copy-Item -LiteralPath $Hub -Destination (Join-Path $Output $relative) -Force
& robocopy.exe $Service "$assets\Service" /E /R:1 /W:1 /XJ /NFL /NDL /NJH /NJS /NP
if($LASTEXITCODE -ge 8){throw 'Service copy failed'}
if($Node -and $License){
    Copy-Item -LiteralPath $Node -Destination "$assets\Service\node.exe" -Force
    Copy-Item -LiteralPath $License -Destination "$assets\Service\NODE-LICENSE.txt" -Force
}
# Reuse the Unreal Windows bootstrap, targeting the game's native Shipping executable.
Copy-Item -LiteralPath "$Worlds\DRIV-Beta\DrivOslo.exe" -Destination $exe -Force
if(-not ('DrivPack.Resources' -as [type])){
Add-Type -TypeDefinition @"
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text;
using System.IO;
namespace DrivPack {
public class Resources {
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern IntPtr BeginUpdateResource(string path,bool clear);
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern bool UpdateResource(IntPtr h,IntPtr type,IntPtr id,ushort language,byte[] data,uint size);
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern bool EndUpdateResource(IntPtr h,bool discard);
    static void Set(IntPtr h,int type,int id,byte[] data) {
        if(!UpdateResource(h,(IntPtr)type,(IntPtr)id,0,data,(uint)data.Length))throw new Win32Exception();
    }
    public static void Configure(string exe,string rel,string command,string icon){
        var h=BeginUpdateResource(exe,false);if(h==IntPtr.Zero)throw new Win32Exception();
        try{
            Set(h,10,201,Encoding.Unicode.GetBytes(rel+"\0"));
            Set(h,10,202,Encoding.Unicode.GetBytes(command+"\0"));
            byte[] ico=File.ReadAllBytes(icon);
            int n=BitConverter.ToUInt16(ico,4);
            byte[] group=new byte[6+14*n]; Array.Copy(ico,group,6);
            for(int i=0;i<n;i++){
                int pos=6+16*i, offset=BitConverter.ToInt32(ico,pos+12);
                byte[] bmp=new byte[BitConverter.ToInt32(ico,pos+8)];
                Array.Copy(ico,offset,bmp,0,bmp.Length);
                Set(h,3,501+i,bmp); Array.Copy(ico,pos,group,6+14*i,12);
                Array.Copy(BitConverter.GetBytes((ushort)(501+i)),0,group,18+14*i,2);
            }
            Set(h,14,101,group);
        }catch {EndUpdateResource(h,true);throw;}
        if(!EndUpdateResource(h,false))throw new Win32Exception();
    }
}
}
"@
}
$icon=Join-Path (Split-Path $PSScriptRoot) 'DRIV-Start\Modell\DRIV.ico'
[DrivPack.Resources]::Configure($exe,$relative,'/Engine/Maps/Entry -DrivHub -SaveToUserDir -preferNvidia -windowed -ResX=1440 -ResY=810 -NoScreenMessages -NoSplash -NoAnalytics -NoP4 -NoAssetRegistryCacheRead',$icon)
if((Get-FileHash (Join-Path $Output $relative)).Hash -ne (Get-FileHash $Hub).Hash){throw 'Hub mismatch'}
Get-ChildItem $assets -Recurse -File | Measure-Object -Property Length -Sum
Get-Item $exe | Select-Object FullName,Length
