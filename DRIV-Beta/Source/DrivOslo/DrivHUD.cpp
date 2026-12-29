#include "DrivGameMode.h"
#include "DrivManual.h"
#include "DrivWindow.h"
#include "DrivCelebration.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void ADrivHUD::BeginPlay()
{
    Super::BeginPlay();
    DrivWindow::FreeCursor(GetOwningPlayerController());
    TArray<uint8> Pixels;
    const FString File = FPaths::ProjectContentDir()/TEXT("DrivData/numbers.bgra");
    if (!FFileHelper::LoadFileToArray(Pixels,*File) || Pixels.Num()!=2048*144*4) return;
    DrivMarine::Prepare(Pixels);
    Numerals=UTexture2D::CreateTransient(DrivMarine::SheetW,DrivMarine::SheetH,PF_B8G8R8A8);
    if (!Numerals || !Numerals->GetPlatformData()) { Numerals=nullptr; return; }
    FTexture2DMipMap& Level=Numerals->GetPlatformData()->Mips[0];
    void* Dest=Level.BulkData.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(Dest,Pixels.GetData(),Pixels.Num());
    Level.BulkData.Unlock();
    Numerals->Filter=TF_Bilinear;
    Numerals->UpdateResource();
}

#include "CanvasItem.h"
#include "RingSpray.inl"

void ADrivHUD::DrawHUD()
{
    Super::DrawHUD();
    ADrivPawn* Bike=Cast<ADrivPawn>(GetOwningPawn());
    if (!Canvas || !Bike || !GEngine) return;
    const float Scale=DrivWindow::ScaleFor(Canvas->ClipX,Canvas->ClipY);
    const float W=Canvas->ClipX/Scale, H=Canvas->ClipY/Scale;
    const FLinearColor Ink=DrivMarine::Ink, Rose=DrivMarine::Pulse, Gold=DrivMarine::Accent,
        Ice=DrivMarine::White, Ash=DrivMarine::Secondary, Green=DrivMarine::Positive;
    const DrivMarine::FPainter Paint{*this,Canvas,Numerals.Get(),GEngine->GetLargeFont(),Scale};
    const auto Box = [&](float X,float Y,float Width,float Height,FLinearColor C,float Radius=-1.f)
    { Paint.Rect(X,Y,Width,Height,C,Radius); };
    const auto Label = [&](float X,float Y,const FString& Text,FLinearColor C,float Size=14.f,
        float Width=0.f,bool Centre=false,bool Bold=false)
    { Paint.Caption(X,Y,Text,C,Size,Width,Centre,Bold); };
    const auto Digits = [&](float X,float Y,const FString& Text,FLinearColor C,float Size)
    {
        if (!Numerals) { Label(X,Y,Text,C,Size); return; }
        static const FString Set(TEXT("0123456789-,+.:%"));
        static const int32 Widths[]={91,76,89,90,95,90,91,85,92,91,75,42,91,42,42,120};
        for (TCHAR Ch: Text)
        {
            int32 I;
            if (!Set.FindChar(Ch,I)) { X+=Size*.24f; continue; }
            const float Width=Widths[I]*Size/144.f;
            DrawTexture(Numerals.Get(),X*Scale,Y*Scale,Width*Scale,Size*Scale,
                I/16.f,0.f,Widths[I]/2048.f,float(DrivMarine::DigitsH)/DrivMarine::SheetH,C,BLEND_Translucent);
            X+=Width-Size*.039f;
        }
    };
    if (!Bike->bDataReady)
    {
        Box(30,30,650,62,Ink);
        Label(52,50,TEXT("DRIV   /   Kontroller rutefil og rytterdata."),Rose,18.f);
        return;
    }
    if (Bike->bRing3 || Bike->Tour.Active){
        const auto& Traffic=Bike->Tour.Active?Bike->Tour.East:Bike->Valley;
        const double Age=Bike->Seconds-Traffic.SprayTime;
        if(Age>=0. && Age<3.5 && Traffic.SprayVehicle>=0){
            FVector2D Nozzle(-1.,-1.);
            auto* Controller=GetOwningPlayerController();
            if(!Controller || !Controller->ProjectWorldLocationToScreen(Traffic.SprayOrigin,Nozzle,true))
                Nozzle=FVector2D(-1.,-1.);
            DrawRingSpray(Canvas,Age,Traffic.SpraySeed,Nozzle);
        }
    }
    if(Bike->InOslo())Bike->Atmos.Overlay(*Bike,Canvas);
    if (Bike->IsPhotoTour()) return;
    if(Bike->Journal.Reel>=0.){
        Box(0,0,W,40,Ink,0);Box(0,H-62,W,62,Ink,0);
        Label(28,H-43,TEXT("DRIV   /   HØYDEPUNKTER"),Ice,20,420,false,true);
        const TCHAR* Cut[]={TEXT("SPURT"),TEXT("HØYESTE PUNKT"),TEXT("INNSPURT")};
        Label(W*.5f-210,H-43,FString::Printf(TEXT("%s    ·    %.0f W    ·    %.1f km/t"),Cut[FMath::Clamp(Bike->Journal.ClipIndex,0,2)],Bike->Journal.ClipWatts,3.6*Bike->Journal.ClipVelocity),Gold,17,420,true);
        Label(W-210,H-43,TEXT("Y   Tilbake"),Ash,16);
        return;
    }
    const double ClipTime=Bike->bShowcase && Bike->CaptureLimit>0 ?
        double(FMath::Max(Bike->CaptureN-1,0))/FMath::Max(1,Bike->CaptureHz) : -1.;
    DrivCelebration::Draw(Paint,Bike->Session,W,26.f,ClipTime);
    if (Bike->bHideHUD && !Bike->bPausedRide) { DrivWindow::DrawDock(*Bike,W,H,Box,Label); return; }
    if(Bike->Lookout() && !Bike->bPausedRide && !Bike->bShowcase){
        const TCHAR* Title=Bike->VistaMode==1?TEXT("OSLOFJORDEN"):Bike->VistaMode==2?TEXT("BJØRVIKA"):
            Bike->VistaMode==3?(Bike->Lookout()==2?TEXT("TRYVANN"):TEXT("GREFSENKOLLEN")):TEXT("UTSIKT");
        Box(W*.5f-114,24,228,33,Ink);
        Label(W*.5f-101,34,TEXT("U"),Gold,14.f);
        Label(W*.5f-65,34,Title,Ice,14.f,163.f,true,true);
    }
    const auto Whole=[](double N) { return FString::FromInt(int32(FMath::RoundToInt(N))); };
    const auto Decimal=[](double N) { return FString::Printf(TEXT("%.1f"),N).Replace(TEXT("."),TEXT(",")); };
    const auto Pulse=[&](double N) { return N>0. ? Whole(N) : FString(TEXT("--")); };
    const int32 Time=int32(Bike->Seconds);
    const bool Down=Bike->bReturning;
    const double End=Bike->RouteLength();
    const double ClimbPosition=Bike->Metres-Bike->Valley.Climb;
    const bool TowerRide=Bike->IsTryvann() || Bike->bValley;
    const double Extra=TowerRide?FMath::Max(0.,ClimbPosition-FDrivValley::Access):0.;
    const bool ViaParking=Down && Extra>0.;
    const auto TourMark=Bike->Tour.Target(Bike->Metres,Down);
    const bool Tour=Bike->Tour.Active;
    const double Remain=Tour?FMath::Abs(TourMark.Station-Bike->Metres):Down ? Bike->Metres-Bike->Valley.Return + Extra*(FDrivValley::DescentScale-1.) :
        (!Bike->bFree && (Bike->bValley || Bike->IsOsloNorth()) ? Bike->Valley.Next(Bike->Metres) : End)-Bike->Metres;
    const double BaseS=Tour && Down?Bike->Tour.Stop():0.;
    const float Split=float((Bike->Metres-BaseS)/(End-BaseS));
    const FLinearColor ModeColour=Bike->bLive?Green:Gold;
    Box(28,26,292,181,Ink);
    Box(46,44,6,12,Gold,3.f);
    Label(59,41,TEXT("DRIV  ·  NORGE"),Ice,15.f);
    if (Bike->bSensorOnly && Bike->bLive && !Bike->bDropped)
        Label(201,41,Bike->Session.TrainerLabel(),Bike->Session.ControlsGrade()?Green:Gold,13.f,108.f,true,true);
    else Label(226,41,Bike->bDropped?TEXT("BRUDD"):(Bike->bLive?TEXT("LIVE"):(Bike->bSensorOnly?TEXT("SØKER"):(DrivManualWatts()>=0 ? TEXT("MANUELL") : TEXT("DEMO")))),ModeColour);
    Digits(44,67,Whole(Bike->Power),Ice,Bike->Power>=1000 ? 61.f : 76.f);
    Label(202,77,TEXT("WATT"),Gold,18.f);
    Label(202,104,Whole(Bike->Rpm)+TEXT("  RPM"),Ash,16.f);
    if (Bike->bLive && Bike->Session.ControlsGrade() && Bike->Session.TrainerGear>0)
        Label(202,124,FString::Printf(TEXT("G  %d"),Bike->Session.TrainerGear),Gold,15.f);
    Box(47,145,253,1,DrivMarine::Stroke);
    Digits(47,156,Pulse(Bike->Bpm),Rose,29.f);
    Digits(127,156,Decimal(Bike->Speed*3.6),Ice,29.f);
    Digits(227,156,Whole(Bike->Work/(4184.*.24)),Ice,29.f);
    Label(49,186,TEXT("PULS"),Ash,12.f);
    Label(129,186,TEXT("KM/T"),Ash,12.f);
    Label(229,186,TEXT("KCAL"),Ash,12.f);

    const float X=W-332;
    auto SplitTime=[](double T)
    {
        int32 N=FMath::RoundToInt32(T*100.);
        return FString::Printf(TEXT("%02d:%02d,%02d"),N/6000,(N/100)%60,N%100);
    };
    if (Bike->bTrack)
    {
        Box(X,26,304,162,Ink);
        Label(X+18,40,TEXT("GHETTODROMEN"),Ice,16.f,176.f,false,true);
        Label(X+208,43,FString::Printf(TEXT("RUNDE %d"),Bike->Lap),Gold,13.f,84.f);
        Digits(X+16,63,SplitTime(Bike->Seconds-Bike->LapStartTime),Ice,40.f);
        Label(X+205,67,TEXT("TIL MÅL"),Ash,12.f);
        Label(X+205,83,FString::FromInt(FMath::CeilToInt32(Remain))+TEXT(" m"),Ice,17.f);
        Box(X+18,114,268,5,DrivMarine::Stroke,2.f);
        if(Split>.001f)Box(X+18,114,268*Split,5,Gold,2.f);
        for(int32 Tick=1;Tick<4;++Tick) Box(X+17+Tick*67,112,2,9,Ice);
        Label(X+18,127,TEXT("FORRIGE"),Ash,12.f);
        Label(X+159,127,TEXT("BESTE"),Green,12.f);
        if (Bike->LastLapTime>0.)
        {
            Digits(X+15,146,SplitTime(Bike->LastLapTime),Ice,24.f);
            Digits(X+156,146,SplitTime(Bike->BestLapTime),Green,24.f);
        }
        else
        {
            Label(X+18,146,TEXT("–"),Ice,18.f);
            Label(X+159,146,TEXT("–"),Green,18.f);
        }
        if(Bike->PanelMode!=2)
        {
            Box(X,192,304,38,Ink);
            Label(X+18,203,TEXT("VALLE HOVIN"),Ash,13.f);
            Label(X+157,200,FString::Printf(TEXT("%.2f km"),Bike->Distance*.001).Replace(TEXT("."),TEXT(",")),Ice,18.f,131.f,true,true);
        }
    }
    else
    {
    Box(X,26,304,147,Ink);
    const TCHAR* Destination=Bike->bFree?*Bike->Roam.Target:Tour?TourMark.Caption:Bike->IsOsloNorth() ? Bike->Valley.Name(Bike->Metres) : ViaParking ? (Extra>120.?TEXT("VIA PARKERING"):TEXT("TRYVANNSVEIEN")) :
        (TowerRide && !Down && ClimbPosition>5100.) ? TEXT("TRYVANNSTÅRNET") : Bike->bValley ? (Down ? TEXT("OLAF BULLS VEI") : Bike->Valley.Name(Bike->Metres)) :
        Bike->bKopparen ? (Down?TEXT("FOSENHALLEN"):TEXT("KOPPAREN")) :
        Bike->bLyse ?
        (Bike->bReverse!=Down ? TEXT("LYSEBOTN") : Bike->bLyseOpp ? TEXT("ØYGARDSTØL") : TEXT("SIRDAL")) :
        (Down?TEXT("GRESSBANEN"):TEXT("TRYVANN"));
    Label(X+18,41,Destination,Ice,16.f);
    if (Bike->bKopparen)
    {
        const bool Gravel=Kopparen::IsGravel(Bike->Metres);
        Label(X+220,42,Gravel?TEXT("GRUS"):TEXT("ASFALT"),Gravel?Gold:Ice,13.f,70.f,true,true);
    }
    else if (Tour || Bike->bValley || Bike->bRing3 || Bike->bEnebakk) Label(X+220,42,Down?TEXT("RETUR"):TEXT("ASFALT"),Ash,12.f);
    else Label(X+220,42,FString::Printf(TEXT("RUNDE  %d"),Bike->Lap),Ash,12.f);
    Digits(X+14,67,Decimal(Bike->Grade)+TEXT("%"),Bike->Grade<0.?Green:Gold,44.f);
    Label(X+183,66,Bike->bFree?TEXT("TIL KRYSS"):Tour?(Down?TEXT("TILBAKE"):TourMark.Station>=End?TEXT("TIL MÅL"):TEXT("TIL DELMÅL")):Bike->IsOsloNorth() ? (Bike->Valley.Next(Bike->Metres)>=End ? TEXT("TIL MÅL") : TEXT("TIL DELMÅL")) : TowerRide ? (Down?TEXT("TILBAKE"):ClimbPosition>=0.?TEXT("TIL MÅL"):TEXT("TIL DELMÅL")) : TEXT("TIL VENDING"),Ash,12.f);
    Label(X+183,83,Remain>=10000.?Decimal(Remain*.001)+TEXT(" km"):Whole(Remain)+TEXT(" m"),Ice,18.f);
    // The profile and simulation use the same height function.
    for (int32 I=0; I<90; ++I)
    {
        const float U=float(I)/89.f;
        const float Rise=2.f+float((Bike->ElevationAt(BaseS+U*(End-BaseS))-Bike->AltMin)/FMath::Max(1.,Bike->AltMax-Bike->AltMin))*35.f;
        Box(X+18+3*I,157-Rise,2,Rise+1,(Down ? U>=Split : U<=Split)?Gold:Ash);
    }
    Box(X+17+267*Split,117,3,45,Ice);

    if ((Bike->bLyse || Bike->bKopparen || Bike->IsOsloNorth()) && Bike->PanelMode!=2)
    {
        Box(X,177,304,55,Ink);
        Label(X+18,184,Down?TEXT("RETUR"):TEXT("RUTETID"),Gold,12.f);
        Label(X+18,202,SplitTime(Bike->Seconds-Bike->LapStartTime),Ice,18.f,142.f,false,true);
        Label(X+186,184,TEXT("HØYDE"),Ash,12.f);
        Label(X+186,202,Whole(Bike->ElevationAt(Bike->Metres))+TEXT(" moh."),Ice,17.f);
    }
    }
    const FDrivSegment& Clock = Bike->ClimbTimer;
    if ((Bike->IsTryvann() || (Bike->bValley && ClimbPosition>=-100.)) && Bike->PanelMode!=2 && (Clock.bRunning || Clock.bFinished || (!Down && ClimbPosition<=Clock.StartGate)))
    {
        const FLinearColor Accent = Clock.bFinished ? Green : Gold;
        Box(X,177,304,53,Ink);
        Box(X+8,190,3,27,Accent,1.5f);
        if (!Clock.bRunning && !Clock.bFinished)
        {
            Label(X+17,185,TEXT("TRYVANN    /    5,56 KM"),Ice,14.f);
            Label(X+17,206,Whole(Clock.StartGate-ClimbPosition)+TEXT(" m til tidtaking"),Gold,15.f);
        }
        else
        {
            Label(X+17,185,Clock.bFinished ? TEXT("SEGMENTTID") : TEXT("TRYVANN  /  SEGMENT"),Accent,13.f);
            Label(X+17,205,Clock.bFinished ? Whole(Clock.Joules/Clock.Elapsed)+TEXT(" W i snitt") :
                Whole(Clock.Remaining(ClimbPosition))+TEXT(" m igjen"),Ice,15.f);
            const int32 Tenths = FMath::FloorToInt32(Clock.Elapsed*10.);
            Digits(X+160,188,FString::Printf(TEXT("%02d:%02d,%d"),Tenths/600,Tenths/10%60,Tenths%10),Ice,29.f);
        }
    }

    if (Bike->bShowcase)
    {
        const float Y=H-104.f;
        Box(28,Y,281,77,Ink);
        Label(46,Y+11,TEXT("VEIPOSISJON"),Ash,13.f);
        Label(180,Y+11,TEXT("HØYDE"),Ash,13.f);
        Label(46,Y+31,Decimal((Bike->bFree?Bike->Distance:Bike->Metres)*.001)+TEXT(" km"),Ice,25.f);
        Label(180,Y+31,Whole(Bike->ElevationAt(Bike->Metres))+TEXT(" m"),Gold,25.f);
    }
    else if (Bike->PanelMode!=2)
    {
        const float Y=H-120.f;
        Box(28,Y,422,93,Ink);
        Label(47,Y+14,Bike->PanelMode==0 ? TEXT("SNITT W") : TEXT("DISTANSE KM"),Ash,13.f);
        Label(175,Y+14,Bike->PanelMode==0 ? TEXT("NP") : TEXT("STIGNING M"),Ash,13.f);
        Label(305,Y+14,Bike->PanelMode==0 ? TEXT("SNITTPULS") : TEXT("TID"),Ash,13.f);
        if (Bike->PanelMode==0)
        {
            Digits(43,Y+38,Bike->Seconds>0.?Whole(Bike->Work/Bike->Seconds):FString(TEXT("--")),Ice,36);
            Digits(171,Y+38,Bike->Seconds>=30.?Whole(Bike->NPower):FString(TEXT("--")),Gold,36);
            Digits(301,Y+38,Bike->HeartSeconds>0.?Pulse(Bike->HeartSum/Bike->HeartSeconds):FString(TEXT("--")),Rose,36);
        }
        else
        {
            Digits(43,Y+38,Decimal(Bike->Distance*.001),Ice,32);
            Digits(171,Y+38,Whole(Bike->Climbing),Gold,32);
            Digits(301,Y+41,FString::Printf(TEXT("%02d:%02d:%02d"),Time/3600,(Time/60)%60,Time%60),Ice,23);
        }
    }
    const auto& Group=Bike->GroupRide;
    if (Group.Active())
    {
        const FLinearColor Lime=DrivMarine::Accent;
        int32 Rows=0;
        for (const auto& Peer:Group.Peers) if (Peer.Present()) ++Rows;
        Box(28,214,292,43+29*Rows,Ink);
        Box(36,225,3,21+29*Rows,Group.Connected()?Lime:Rose,1.5f);
        Label(48,227,TEXT("FELLESTUR"),Ice,15.f);
        Label(165,228,Group.Connected()? FString::Printf(TEXT("%d PÅ NETT"),Group.Online):
            (Group.bStarted?TEXT("FRAKOBLET"):TEXT("KOBLER TIL")),Group.Connected()?Lime:Rose,13.f);
        float Y=255;
        for (const auto& Peer:Group.Peers)
        {
            if (!Peer.Present()) continue;
            const bool Opposing=Peer.Sign!=(Bike->bReturning?-1:1);
            const FString Apart=Opposing?TEXT("Møtes"):FString::Printf(TEXT("%+.0f m"),Peer.Gap);
            Label(48,Y,Peer.Name.Len()>14?Peer.Name.Left(13)+TEXT("…"):Peer.Name,Ice,14.f,128.f);
            Label(180,Y,Apart,Green,14.f,67.f);
            Label(251,Y,Whole(Peer.Watts)+TEXT(" W"),Ash,14.f);
            Y+=29;
        }
        if (Group.Waiting() && Group.SecondsLeft>0)
        {
            const int32 N=Group.SecondsLeft;
            Box(W*.5f-141,79,282,90,Ink);
            Label(W*.5f-104,90,TEXT("FELLES START OM"),Lime,15.f);
            Digits(W*.5f-105,111,FString::Printf(TEXT("%02d:%02d:%02d"),N/3600,N/60%60,N%60),Ice,42);
        }
    }
    if (Bike->bPausedRide && DrivWindow::InRide(*Bike))
    {
        const bool InGroup=Group.Active(), WaitingForGroup=Group.Waiting(), LinkPending=WaitingForGroup && !Group.Connected();
        const bool Finished=false, OnTest=false;
        const FString Pedalling=Bike->Style==0 ? TEXT("auto") : (Bike->Style==1 ? TEXT("sittende") : TEXT("stående"));
        const FString Pack=Bike->bGroup ? (Bike->bFullPack ? TEXT("11") : TEXT("4")) : TEXT("av");
        #include "DrivPausePanel.inl"
        if (Bike->IsOsloNorth()) Label(30,H-23,TEXT("© Kartverket   ·   © OpenStreetMap-bidragsytere / ODbL   ·   Spilltrasé"),Ash,12.f);
        else if (Bike->bValley) Label(30,H-23,TEXT("Statens vegvesen / NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if (Bike->bKopparen) Label(30,H-23,TEXT("Statens vegvesen / NVDB    ·    © Kartverket / DTM1 + DOM1    ·    Bearbeidet"),Ash,12.f);
        else if (!Bike->bTrack) Label(30,H-23,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),Ash,12.f);
    }
    else if (Bike->bPausedRide)
    {
        const float Left=FDrivDock::Left(W,true), Top=H-FDrivDock::PauseOffset;
        Box(Left,Top,680,137,Ink);
        Box(Left+18,Top,644,3,ModeColour,1.5f);
        Label(Left+22,Top+17,Group.Waiting() && !Group.Connected() ? TEXT("Venter på kontakt med fellesturen") :
            Group.Waiting() && (!Bike->bSensorOnly || Bike->bLive) ? TEXT("Turen starter automatisk") : Bike->bDropped?TEXT("Signal mistet. Sjekk Bluetooth i menyen."):
            (Bike->bSensorOnly && !Bike->bLive ? TEXT("Venter på watt fra rulla") : Bike->Seconds>0.?TEXT("MELLOMROM    /    Fortsett turen"):TEXT("MELLOMROM    /    Start turen")),Ice,23.f);
        if (Bike->bSensorOnly && Bike->Session.ControlsGrade())
            Label(Left+22,Top+53,FString::Printf(TEXT("%.1f kg [venstre / høyre]    Løypestyring    Gir [opp / ned]    Kamera [C]    Lyd [M]"),Bike->Mass),Ash,15.f);
        else if (Bike->bSensorOnly)
            Label(Left+22,Top+53,FString::Printf(TEXT("Vekt  %.1f kg   [venstre / høyre]      Kun målinger      Kamera  [C]      Lyd  [M]"),Bike->Mass),Ash,15.f);
        else if (DrivManualWatts()>=0) Label(Left+22,Top+53,FString::Printf(TEXT("Manuelt  %.0f W     Pil opp / ned   ±10 W     Kamera  [C]     Lyd  [M]"),Bike->Power),Ash,15.f);
        else Label(Left+22,Top+53,FString::Printf(TEXT("Vekt  %.1f kg  [venstre / høyre]      Rullemotstand  %.0f %%  [D]      Kamera  [C]      Lyd  [M]"),
            Bike->Mass,Bike->Difficulty*100.),Ash,15.f);
        if (Group.Active())
        {
            Label(Left+22,Top+81,TEXT("V    Bytt datafelt        H    Skjul målinger        P    Stopp ved veikanten"),Gold,15.f);
            Label(Left+22,Top+108,TEXT("Pause stopper bare din egen rytter."),Ice,15.f);
        }
        else
        {
        Label(Left+22,Top+81,Bike->bSensorOnly||Bike->bLive||Bike->bDropped ?
            TEXT("R    Start på nytt         V    Bytt datafelt         H    Skjul målinger"):
            Bike->IsOsloNorth() ? TEXT("1–6    Delmål       T    Siste 300 m       R    Til start       B    Fototur") :
            Bike->bValley ? TEXT("1–6    Delmål       J    Gressbanen       T    Siste 300 m       R    Til start") :
            Bike->bKopparen ? TEXT("J    Før grus       T    Siste 300 m       R    Til start       B    Fototur") :
            TEXT("1–6    Svinger       J    Bakken       T    Siste 300 m       R    Til start       B    Fototur"),Gold,15.f);
        if(Bike->bEnebakk)Label(Left+22,Top+108,TEXT("S   Tråkk     Tab   Kart     K   Rekorder"),Ice,15.f);
        else Label(Left+22,Top+108,FString::Printf(TEXT("S   Tråkk   %s      G   Felt   %s%s"),
            Bike->Style==0 ? TEXT("Auto") : (Bike->Style==1 ? TEXT("Sittende") : TEXT("Stående")),
            Bike->bGroup ? (Bike->bFullPack ? TEXT("11") : TEXT("4")) : TEXT("Av"), Bike->IsTryvann()?TEXT("      P   Pissestopp"):TEXT("")),Ice,15.f);
        }
        if (Bike->Session.IsOpen())
        {
            Label(Left+517,Top+108,TEXT("ESC    Hovedmeny"),Gold,15.f);
            if (Bike->Session.bCompleted) Label(Left+517,Top+22,TEXT("RUTE FULLFØRT"),Green,15.f);
        }
        if (Bike->IsOsloNorth()) Label(30,H-23,TEXT("© Kartverket   ·   © OpenStreetMap-bidragsytere / ODbL   ·   Spilltrasé"),Ash,12.f);
        else if (Bike->bValley) Label(30,H-23,TEXT("Statens vegvesen / NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if (Bike->bKopparen) Label(30,H-23,TEXT("Statens vegvesen / NVDB    ·    © Kartverket / DTM1 + DOM1    ·    Bearbeidet"),Ash,12.f);
        else if (!Bike->bTrack) Label(30,H-23,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),Ash,12.f);
    }
    if (!Bike->bPausedRide)
    {
        const FString Note=Bike->Traffic.Message();
        if (!Note.IsEmpty())
        {
            const float Base=H-(Bike->Dock.bShown ? 157.f : 102.f), Left=W*.5f-244.f;
            Box(Left,Base,488,52,Ink);
            Box(Left+8,Base+11,3,30,Green,1.5f);
            Label(Left+19,Base+15,Note,Ice,18.f);
        }
    }
    if(!Bike->bPausedRide){
        #include "OsloMap.inl"
    }
#if __has_include("DrivHub.h")
    if(DrivHub::AudioHint()){
        Box(W*.5f-102,42,204,46,Ink,14);
        Label(W*.5f-98,55,DrivHub::AllMuted()?TEXT("M    All lyd av"):DrivHub::MusicEnabled()?TEXT("F8    Musikk på"):TEXT("F8    Musikk av"),Ice,17.f,196,true,true);
    }
#endif
    DrivWindow::Draw(GetOwningPlayerController(),*Bike,W,Box,Label);
    DrivWindow::DrawDock(*Bike,W,H,Box,Label);
    if (!Bike->bMaterialReady)
    {
        Box(W*.5f-245,27,490,42,Ink);
        Label(W*.5f-230,39,TEXT("Materialer mangler. Kjør Content/Python/init_unreal.py."),Rose,15.f);
    }
}
