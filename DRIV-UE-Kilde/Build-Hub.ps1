param([string]$Work='C:\workspace\DrivUEHub',[string]$Engine='C:\workspace\DrivUEworlds\UE\Engine',
      [ValidateRange(1,16)][int]$Jobs=3,[string]$BuildCache='',[switch]$GenerateOnly)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\SourceChecks.ps1"
if(!$GenerateOnly -and !(Test-Path -LiteralPath "$Engine\Build\BatchFiles\Build.bat")){
    throw "Unreal build tools missing in $Engine. Run .\DRIV-UE-Kilde\Worlds\Prepare-Engine.ps1 to recreate the local build copy, or supply -Engine."
}
$Project="$Work\Project"
$Module="$Project\Source\DrivOslo"
$Original=Join-Path (Split-Path $PSScriptRoot) 'DRIV-Beta'
foreach($dir in 'Project\Source\DrivOslo','Project\Config','Temp','Logs'){ $null=New-Item -Type Directory -Path "$Work\$dir" -Force }
# Include outputs from Merge-Worlds too. Never infer ownership from an extension.
$expectedFiles=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
function Set-ChangedSource($name,$data) {
    $null=$expectedFiles.Add([IO.Path]::GetFullPath($name))
    if(!(Test-Path -LiteralPath $name) -or [IO.File]::ReadAllText($name) -cne $data){[IO.File]::WriteAllText($name,$data,[Text.UTF8Encoding]::new($false))}
}
function Patch-Source($text,$needle,$insert,[int]$expected=1){
    Assert-SourceCount $file.FullName $text $needle $expected
    return $text.Replace($needle,$insert)
}
# All Norwegian routes run in this process. Only game code reads the current
# ride parameters; engine startup, HWND, monitor and display settings stay put.
function Update-RideSource([string]$Name,[string]$s,[string]$World){
    $isIsland=$World -eq 'Solara'
    $exitCount=@{'DRIV-Beta'=9; 'DRIV-Kongsveien'=10; Solara=3}
    $motionCount=if($isIsland){1}else{2}
    $argsByWorld=@{
        'DRIV-Beta'=@{ 'DrivRide.cpp'=23; 'DrivGameMode.cpp'=18 }
        'DRIV-Kongsveien'=@{ 'DrivRide.cpp'=12; 'DrivGameMode.cpp'=11 }
        Solara=@{ 'DrivRide.cpp'=9; 'DrivGameMode.cpp'=10 }
    }
    if($argsByWorld[$World].ContainsKey($Name)){
        Assert-SourceCount $file.FullName $s 'FCommandLine::Get()' $argsByWorld[$World][$Name]
    }
    $s=$s.Replace('FCommandLine::Get()','DrivHub::Args()')
    switch($Name){
        'DrivCelebration.h' {
            # Use the original fireworks in each world, with no reward code or file polling.
            foreach($marker in '    // Read an already committed receipt.','    inline float Rise(','    inline void Chest('){
                Assert-SourceCount $file.FullName $s $marker
            }
            $begin=$s.IndexOf('    // Read an already committed receipt.')
            $art=$s.IndexOf('    inline float Rise(')
            $end=$s.IndexOf('    inline void Chest(')
            if($begin -lt 0 -or $art -le $begin -or $end -le $art){throw "$($file.FullName) - celebration markers out of order"}
            $s=$s.Substring(0,$begin)+$s.Substring($art,$end-$art)+[IO.File]::ReadAllText("$PSScriptRoot\RouteFinish.inl")
        }
        'DrivMarine.h' {
            # Translate before Canvas measures the caption. Peer names bypass the table.
            $wrapper=@'
            if(DrivHub::English())RawCaption(X,Y,DrivHub::Translate(S),Colour,Size,Width,Centre,Bold);
            else RawCaption(X,Y,S,Colour,Size,Width,Centre,Bold);
        }
        void RawCaption(float X,float Y,const FString& S,FLinearColor Colour,float Size=14.f,
            float Width=0.f,bool Centre=false,bool Bold=false) const
        {
            if(!Typeface || S.IsEmpty()) return;
'@
            $s=Patch-Source $s '            if(!Typeface || S.IsEmpty()) return;' $wrapper
        }
        'DrivHUD.cpp' {
            $labels=if($isIsland){0}else{1}
            Assert-SourceCount $file.FullName $s 'Label(48,Y,Peer.Name.Len()' $labels
            $s=$s.Replace('Label(48,Y,Peer.Name.Len()', 'Paint.RawCaption(48,Y,Peer.Name.Len()')
        }
        'DrivManual.h' {
            if($World -eq 'DRIV-Beta'){$s="#include `"DrivHub.h`"`n#define BROSTEIN_TRY50_QA 1`n"+$s}
            $s=Patch-Source $s 'static const int32 Initial=' 'const int32 Initial='
        }
        'DrivSession.h' {
            $s=Patch-Source $s 'bool bReady=false, bCompleted=false, bCheck=false;' @'
bool bReady=false, bCompleted=false, bCheck=false;
    int32 PlaybackRate=1, PendingRate=0;
    double PlaybackUntil=0.;
    bool bAssisted=false;
'@
            $s=Patch-Source $s 'if (!IsOpen() || !bReady || bCheck || bStreetDemo' 'if (bAssisted || !IsOpen() || !bReady || bCheck || bStreetDemo' 2
            $s=Patch-Source $s 'if (!bReturnValid) return;' 'if (bAssisted || !bReturnValid) return;'
            $s=Patch-Source $s 'if (!IsOpen()) return;' 'if (DrivHub::InRide()) DrivHub::Leave(true); if (!IsOpen()) return;'
            $s=Patch-Source $s 'FPlatformMisc::RequestExitWithStatus(false,1);' 'if(!DrivHub::InRide()) FPlatformMisc::RequestExitWithStatus(false,1);'
        }
        'DrivWindow.h' {
            # Insert before the world-specific C++ symbol rewrite. Each world
            # retains its own rider, HUD coordinates and session state.
            $controls=[IO.File]::ReadAllText("$PSScriptRoot\ManualPlayback.inl")
            Assert-SourceCount $file.FullName $s 'P.GroupRide.Waiting()' ([int](!$isIsland))
            Assert-SourceCount "$PSScriptRoot\ManualPlayback.inl" $controls '!P.GroupRide.Active()'
            if($isIsland){$controls=$controls.Replace('!P.GroupRide.Active()','!P.bFinished')}
            $s=Patch-Source $s '#include "DrivGameMode.h"' ('#include "DrivGameMode.h"'+[Environment]::NewLine+'#include "DrivManual.h"')
            $s=Patch-Source $s '    inline EButton Hit(' ($controls+[Environment]::NewLine+'    inline EButton Hit(')
            $s=Patch-Source $s 'Label(A+139,Top+15,TEXT("F11"),Dim,13.f);' ('Label(A+139,Top+15,TEXT("F11"),Dim,13.f);'+[Environment]::NewLine+'        DrawPlayback(PC,P,X,Box,Label);')
        }
        'DrivDockUI.inl' {
            $s=Patch-Source $s 'const bool HasRide=P.Session.MetresEarned>0.;' 'const bool HasRide=!FParse::Param(DrivHub::Args(),TEXT("DrivGuest")) && !P.Session.bAssisted && P.Session.MetresEarned>0.;'
            $s=Patch-Source $s 'FString(TEXT("Ingen distanse"))' 'FString(FParse::Param(DrivHub::Args(),TEXT("DrivGuest")) ? TEXT("Gjestetur") : P.Session.bAssisted ? TEXT("Testtur") : TEXT("Ingen distanse"))'
        }
        'DrivPausePanel.inl' {
            $s=Patch-Source $s 'const double Metres=Bike->Session.MetresEarned;' 'const double Metres=Bike->Session.bAssisted ? Bike->Distance : Bike->Session.MetresEarned;'
            $s=Patch-Source $s 'Label(Left+22,Top+93,Details,Ash' 'Label(Left+22,Top+93,Bike->Session.bAssisted ? FString(TEXT("Testtur med spoling. Turen lagres ikke.")) : Details,Ash'
        }
        'DrivGameMode.cpp' {
            $s=Patch-Source $s 'FFileHelper::LoadFileToArray(' 'DrivHub::LoadMotion(' $motionCount
        }
        'DrivRide.cpp' {
            $s=Patch-Source $s 'if (Pressed(EKeys::F12))' ('DrivWindow::PlaybackInput(PC,*this);'+[Environment]::NewLine+'        if (Pressed(EKeys::F12))')
            $s=Patch-Source $s 'Traffic.Reset(*this);' ('Traffic.Reset(*this);'+[Environment]::NewLine+'    Session.PlaybackRate=1; Session.PendingRate=0;')
            $s=Patch-Source $s 'double Left = FMath::Clamp(double(DeltaTime),0.,2.);' 'double Left = DrivWindow::PlaybackSeconds(*this,DeltaTime);'
            $s=Patch-Source $s 'FPlatformMisc::RequestExit(false);' 'DrivHub::Leave();' $exitCount[$World]
            $s=Patch-Source $s 'Super::Tick(DeltaTime);' ('Super::Tick(DeltaTime);'+[Environment]::NewLine+'    if (DrivHub::InRide()) DrivHub::RideFrame(bDataReady && (Session.bReady || bShowcase),bPausedRide,Metres,Power);')
            $logic='DrivWindow::Click(PC,*this) || Pressed(EKeys::SpaceBar)'
            $s=Patch-Source $s $logic ($logic+' || DrivHub::StartOnce(bPausedRide,Session.bReady && !bDropped && (!bSensorOnly || bLive) && !Dock.Asking() && !Dock.bFailed,Escape || Action!=EDock::None)')
        }
    }
    return $s
}
$inputs=Get-ChildItem "$Original\Source\DrivOslo","$PSScriptRoot\Hub" -File
foreach($file in $inputs){
    $s=[IO.File]::ReadAllText($file.FullName)
    if($file.Directory.Name -ne 'Hub') {
      $s=Update-RideSource $file.Name $s 'DRIV-Beta'
      switch($file.Name){
        'DrivOslo.Build.cs' {
          $s=Patch-Source $s '"Networking"' '"Networking","Json","Slate","SlateCore","ApplicationCore"'
          $s=Patch-Source $s 'PCHUsage =' 'bUseUnity = false; PrivateIncludePaths.Add(ModuleDirectory); PCHUsage ='
        }
        'DrivOutfit.h' {
          $s=Patch-Source $s 'const TCHAR* Args=DrivHub::Args();' 'const TCHAR* Args=DrivHub::Appearance();'
          $s=Patch-Source $s '    void SetPower(double Watts' ('    int32 WorkshopHead() const { return Portrait.empty()?0:PortraitStart; }'+[Environment]::NewLine+'    void WorkshopTrim(TArray<FVector>* P,TArray<FVector>* N) const { if(Persona==1) PoseTrim(P,N); }'+[Environment]::NewLine+'    void SetPower(double Watts')
        }
        'DrivHUD.cpp' {
          $s=Patch-Source $s 'DrivWindow::FreeCursor(GetOwningPlayerController());' 'if(DrivHub::Lobby()){DrivHub::Attach(GetOwningPlayerController());return;} DrivWindow::FreeCursor(GetOwningPlayerController());'
          $s=Patch-Source $s 'Super::DrawHUD();' 'Super::DrawHUD(); if(DrivHub::Lobby())return;'
        }
        'DrivGameMode.cpp' {
          $s=Patch-Source $s 'bShowcase=IsRunningGame() && !bBatchPhotos && FParse::Param(DrivHub::Args(), TEXT("DrivPreview"));' 'bShowcase=DrivHub::Lobby() || (IsRunningGame() && !bBatchPhotos && FParse::Param(DrivHub::Args(), TEXT("DrivPreview")));'
          $s=Patch-Source $s 'StartForest();' 'if(!DrivHub::Lobby())StartForest();'
          $s=Patch-Source $s 'Cam->SetWorldLocationAndRotation' 'if(DrivHub::Lobby())DrivHub::View(Base,Tangent,Rig,Aim,Field); Cam->SetWorldLocationAndRotation'
        }
        'DrivRide.cpp' {
          $s=Patch-Source $s 'Super::Tick(DeltaTime);' ('Super::Tick(DeltaTime);'+[Environment]::NewLine+'    #include "DrivLobby.inl"')
          $s=Patch-Source $s '#include "DrivWindow.h"' ('#include "DrivWindow.h"'+[Environment]::NewLine+'#include "ProceduralMeshComponent.h"'+[Environment]::NewLine+'#include "Materials/MaterialInterface.h"')
        }
      }
      if($s.Contains('DrivHub::') -and $file.Extension -ne '.inl'){
          $first=[regex]::Match($s,'(?m)^#include[ \t]+["<][^\n]*\n')
          $s=$s.Insert($first.Index+$first.Length,'#include "DrivHub.h"'+[Environment]::NewLine)
      }
    }
    Set-ChangedSource "$Module\$($file.Name)" $s
}
& "$PSScriptRoot\Merge-Worlds.ps1" -Module $Module -Original $Original
if(!$GenerateOnly){
    foreach($file in (Get-ChildItem "$Original\Source" -File)){Set-ChangedSource "$Project\Source\$($file.Name)" ([IO.File]::ReadAllText($file.FullName))}
}
$sourceDir=if($GenerateOnly){$Module}else{"$Project\Source"}
$unexpected=@(Get-ChildItem -LiteralPath $sourceDir -Recurse -File -Force |
    Where-Object { !$expectedFiles.Contains($_.FullName) } |
    Sort-Object FullName)
if($unexpected.Count){
    $paths=$unexpected.FullName -join [Environment]::NewLine
    throw "Unexpected files in generated source tree. Check for stale files or use a clean -Work directory. No files deleted.`n$paths"
}
# Unreal embeds this resource in the running game as well as the launcher.
$icon=Join-Path (Split-Path $PSScriptRoot) 'DRIV-Start\Modell\DRIV.ico'
$null=New-Item -ItemType Directory -Force -Path "$Project\Build\Windows"
Copy-Item -LiteralPath $icon -Destination "$Project\Build\Windows\Application.ico" -Force
if($GenerateOnly){return}
foreach($file in (Get-ChildItem "$Original\Config" -Filter *.ini)){ Set-ChangedSource "$Project\Config\$($file.Name)" ([IO.File]::ReadAllText($file.FullName)) }
Set-ChangedSource "$Project\DrivOslo.uproject" ([IO.File]::ReadAllText("$Original\DrivOslo.uproject"))
$env:UBA_ROOT="$Work\Temp\Uba"; $env:TEMP=$env:TMP="$Work\Temp"; $env:DOTNET_CLI_HOME="$Work\Temp";$env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
if($BuildCache){$env:UBA_ROOT=$BuildCache}
& "$Engine\Build\BatchFiles\Build.bat" DrivOslo Win64 Shipping -BuildVersion=0.5.2.0 "-Project=$Project\DrivOslo.uproject" -NoUBA "-MaxParallelActions=$Jobs" -WaitMutex -NoXGE "-Log=$Work\Logs\UE.log"
if($LASTEXITCODE){throw "UnrealBuildTool stopped ($LASTEXITCODE)"}
$exe="$Project\Binaries\Win64\DrivOslo-Win64-Shipping.exe"
if(!(Test-Path -LiteralPath $exe)){throw 'Missing game executable'}
Get-Item $exe | Select-Object FullName,Length,LastWriteTime
