#include "DrivGameMode.h"
#include "U2Coach.h"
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
#if __has_include("StreetAtlas.h")
#include "StreetAtlas.h"
#include "RidePanels.h"
#else
#include "../../../DRIV-Beta/Source/DrivOslo/StreetAtlas.h"
#include "../../../DRIV-Beta/Source/DrivOslo/RidePanels.h"
#endif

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

void ADrivHUD::DrawHUD()
{
    Super::DrawHUD();
    const ADrivPawn* Bike=Cast<ADrivPawn>(GetOwningPawn());
    if (!Canvas || !Bike || !GEngine) return;
    const float Scale=DrivWindow::ScaleFor(Canvas->ClipX,Canvas->ClipY);
    const float W=Canvas->ClipX/Scale, H=Canvas->ClipY/Scale;
    const bool RideGlass=Bike->bDataReady && !Bike->bPausedRide && !Bike->bShowcase;
    const FLinearColor Ink=RideGlass?DrivMarine::Ink.CopyWithNewOpacity(.56f):DrivMarine::Ink, Rose=DrivMarine::Pulse, Gold=DrivMarine::Accent,
        Ice=DrivMarine::White, Ash=RideGlass?DrivMarine::Tint(0xe0dfda):DrivMarine::Secondary, Green=DrivMarine::Positive;
    const DrivMarine::FPainter Paint{*this,Canvas,Numerals.Get(),GEngine->GetLargeFont(),Scale,RideGlass};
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
        Label(52,50,TEXT("BROSTEIN   /   Kontroller kongsveien.csv og rider.drv i Content/DrivData."),Rose,18.f);
        return;
    }
    if (Bike->IsPhotoTour()) return;
    const double ClipTime=Bike->bShowcase && Bike->CaptureLimit>0 ?
        double(FMath::Max(Bike->CaptureN-1,0))/FMath::Max(1,Bike->CaptureHz) : -1.;

#if __has_include("DrivHub.h")
    const bool English=DrivHub::English();
    const bool ShowingResult=Bike->Session.Ghost.ShowResult();
    const bool AudioPopup=DrivHub::AudioHint();
    DrivCelebration::Draw(Paint,*Bike,W,U2::Coach().Active()?193.f:150.f,ClipTime);
#else
    constexpr bool English=false,ShowingResult=false,AudioPopup=false;
    DrivCelebration::Draw(Paint,Bike->Session,W,26.f,ClipTime);
#endif
    const bool Simple=Bike->PanelMode==2 && !Bike->bPausedRide && !Bike->bShowcase;
    const RidePanels::FStyle Palette{Ink,Rose,Gold,Ice,Ash,Green,DrivMarine::Stroke,
        DrivMarine::Tint(0xc2a6ff),DrivMarine::Tint(0xffbb5e),English};
#if __has_include("DrivHub.h")
    // Safety notices remain visible in all layouts, even with the HUD hidden.
    if(Bike->Session.RecoveryFailed){
        Box(W*.5f-169,351,338,36,Ink,12);
        Label(W*.5f-163,360,English?TEXT("Autosave failed"):TEXT("Autolagring mislyktes"),Rose,17,326,true,true);
    }
    if(!Bike->Session.ReconnectText.IsEmpty()){
        Box(W*.5f-238,392,476,36,Ink,12);
        Label(W*.5f-230,401,Bike->Session.ReconnectText,Bike->bLive?Green:Gold,17,460,true,true);
    }
#endif
    if (Bike->bHideHUD && !Bike->bPausedRide) { DrivWindow::DrawDock(*Bike,W,H,Box,Label); return; }
    const auto Whole=[](double N) { return FString::FromInt(int32(FMath::RoundToInt(N))); };
    const auto Decimal=[](double N) { return FString::Printf(TEXT("%.1f"),N).Replace(TEXT("."),TEXT(",")); };
    const auto Pulse=[&](double N) { return N>0. ? Whole(N) : FString(TEXT("--")); };
    const int32 Time=int32(Bike->Seconds);
    const bool Down=Bike->Grade<-.4;
    const double Remain=Bike->Circuit()-Bike->Metres;
    const float Split=float(Bike->Metres/Bike->Circuit());
    const FLinearColor ModeColour=Bike->bLive?Green:Gold;
    const TCHAR* SensorMode=Bike->bDropped?TEXT("BRUDD"):Bike->bSensorOnly && Bike->bLive?
        (U2Trainer::Get().Erg && Bike->Session.ControlsGrade()?TEXT("ERG"):Bike->Session.TrainerLabel()):Bike->bLive?TEXT("LIVE"):Bike->bSensorOnly?TEXT("SØKER"):
        DrivManualWatts()>=0?TEXT("TESTMODUS"):TEXT("DEMO");
    RidePanels::Metrics(Paint,*Bike,Digits,Palette,W,Simple,TEXT("OSLO"),SensorMode,!Bike->bDropped && (!Bike->bSensorOnly || Bike->bLive));
    #include "U2RidePanel.inl"
#if __has_include("DrivHub.h")
    if(!Bike->bShowcase && !ShowingResult && !AudioPopup)
        RidePanels::Rival(Paint,Bike->Session.Ghost,Palette,W,Simple?150.f:U2::Coach().Active()?191.f:74.f);
#endif

    if(!Simple)
    {
    const float X=W-332;
    Box(X,26,304,147,Ink);
    Label(X+18,41,Bike->Metres<Oslo::Circle?TEXT("BJØRVIKA"):Bike->Metres<Oslo::Top?TEXT("KONGSVEIEN"):Bike->Metres<Oslo::Home?TEXT("EKEBERG"):TEXT("OPERAEN"),Ice,16.f);
    Label(X+220,42,FString::Printf(TEXT("RUNDE  %d"),Bike->Lap),Ash,12.f);
    Digits(X+14,67,Decimal(Bike->Grade)+TEXT("%"),Down?Green:Gold,44.f);
    Label(X+183,66,TEXT("TIL OPERAEN"),Ash,12.f);
    Label(X+183,83,Whole(Remain)+TEXT(" m"),Ice,18.f);
    // The profile and simulation use the same height function.
    for (int32 I=0; I<90; ++I)
    {
        const float U=float(I)/89.f;
        const double Start=Bike->ElevationAt(0.);
        const float Rise=2.f+float((Bike->ElevationAt(U*Bike->Circuit())-Start)/145.)*35.f;
        Box(X+18+3*I,157-Rise,2,Rise+1,(U<=Split)?Gold:Ash);
    }
    Box(X+17+267*Split,117,3,45,Ice);

    const FDrivSegment& Clock = Bike->ClimbTimer;
    if (Bike->PanelMode!=2 && (Clock.bRunning || Clock.bFinished || (Bike->Metres<=Clock.StartGate)))
    {
        const FLinearColor Accent = Clock.bFinished ? Green : Gold;
        Box(X,177,304,53,Ink);
        Box(X+8,190,3,27,Accent,1.5f);
        if (!Clock.bRunning && !Clock.bFinished)
        {
            Label(X+17,185,TEXT("KONGSVEIEN    /    1,94 KM"),Ice,14.f);
            Label(X+17,206,Whole(Clock.StartGate-Bike->Metres)+TEXT(" m til tidtaking"),Gold,15.f);
        }
        else
        {
            Label(X+17,185,Clock.bFinished ? TEXT("SEGMENTTID") : TEXT("KONGSVEIEN"),Accent,13.f);
            Label(X+17,205,Clock.bFinished ? Whole(Clock.Joules/Clock.Elapsed)+TEXT(" W i snitt") :
                Whole(Clock.Remaining(Bike->Metres))+TEXT(" m til mål"),Ice,15.f);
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
        Label(46,Y+31,Decimal(Bike->Metres*.001)+TEXT(" km"),Ice,25.f);
        Label(180,Y+31,Whole(Bike->ElevationAt(Bike->Metres))+TEXT(" m"),Gold,25.f);
    }
    else if (Bike->PanelMode==0 && Bike->Session.IsOpen() && !Bike->bPausedRide){
        const auto& Stats2=U2::Coach().Live;
        const float XStats2=28.f,YStats2=Stats2.View==1?H-89.f:H-137.f;
        #include "U2Stats.inl"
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
    if(!Bike->bShowcase && !Bike->bPausedRide)
    {
        const double Span=Bike->Circuit();
        const auto HeightAt=[&](double D){return Bike->ElevationAt(FMath::Fmod(Bike->Metres+D,Span));};
        RidePanels::Terrain(Paint,RideAhead::Sample(Span,HeightAt),Palette,H-(Bike->PanelMode==0 && U2::Coach().Live.View>1?248.f:225.f),
            [&](float U,float Y,float A,float B,FLinearColor Colour,float Thickness){
                DrawLine(U*Scale,Y*Scale,A*Scale,B*Scale,Colour,Thickness*Scale);
            });
    }
    }
    const auto& Group=Bike->GroupRide;
    if(!Bike->bPausedRide){
        #include "KongsveienMap.inl"
    }
    if (!Simple && Group.Active())
    {
        const FLinearColor Lime=DrivMarine::Accent;
        int32 Rows=0;
        for (const auto& Peer:Group.Peers) if (Peer.Present()) ++Rows;
        Box(28,260,334,43+29*Rows+(Group.Draft>.005?24:0)+((Group.bHold || Bike->Session.bTogether)?24:0),Ink);
        Box(36,271,3,21+29*Rows,Group.Connected()?Lime:Rose,1.5f);
        Label(48,273,English?TEXT("GROUP RIDE"):TEXT("FELLESTUR"),Ice,15.f);
        Label(165,274,Group.Connected()? (English?FString::Printf(TEXT("%d ONLINE"),Group.Online):FString::Printf(TEXT("%d PÅ NETT"),Group.Online)):
            (Group.bStarted?(English?TEXT("OFFLINE"):TEXT("FRAKOBLET")):(English?TEXT("CONNECTING"):TEXT("KOBLER TIL"))),Group.Connected()?Lime:Rose,13.f);
        float Y=301;
        for (const auto& Peer:Group.Peers)
        {
            if (!Peer.Present()) continue;
            const bool Opposing=Peer.Sign!=(Bike->bReturning?-1:1);
            const FString Apart=Opposing?TEXT("Møtes"):FString::Printf(TEXT("%+.0f m"),Peer.Gap);
            Label(48,Y,Peer.Name.Len()>14?Peer.Name.Left(13)+TEXT("…"):Peer.Name,Peer.bFriend?Lime:Ice,14.f,110.f);
            Label(161,Y,Peer.Country,Ash,13.f,26.f);
            Label(192,Y,Apart,Green,14.f,70.f);
            Label(264,Y,Peer.WattsPerKg<0.?Whole(Peer.Watts)+TEXT(" W"):
                FString::Printf(TEXT("%.2f W/kg"),Peer.WattsPerKg),Ash,14.f,89.f);
            Y+=29;
        }
        if(Group.bHold || Bike->Session.bTogether){
            const FString State=Group.bAdjusting ?
                (English?TEXT("Together · Assisted distance"):TEXT("Hold sammen · Assistert distanse")) :
                Bike->Session.bTogether ? (English?TEXT("Assisted distance · Unranked"):TEXT("Assistert distanse · Uten rangering")) :
                (English?TEXT("Together · Waiting for partner"):TEXT("Hold sammen · Venter på partner"));
            Label(48,Y,State,Group.bAdjusting?Lime:Ash,14.f,302.f);Y+=24;
        }
        if(Group.Draft>.005) Label(48,Y,(English?FString::Printf(TEXT("Draft   −%.0f %% air drag"),Group.Draft*100.):FString::Printf(TEXT("Dragsug   −%.0f %% luftmotstand"),Group.Draft*100.)),Lime,14.f,258.f);
        if (Group.Waiting() && Group.SecondsLeft>0)
        {
            const int32 N=Group.SecondsLeft;
            Box(W*.5f-141,79,282,90,Ink);
            Label(W*.5f-104,90,N>=990?(English?TEXT("GROUP START"):TEXT("FELLES START")):(English?TEXT("STARTING IN"):TEXT("FELLES START OM")),Lime,15.f);
            if(N>=990)Label(W*.5f-122,120,English?TEXT("Waiting for riders"):TEXT("Venter på ryttere"),Ice,23.f,244.f,true,true);
            else Digits(W*.5f-105,111,FString::Printf(TEXT("%02d:%02d:%02d"),N/3600,N/60%60,N%60),Ice,42);
        }
    }
    if (Bike->bPausedRide && DrivWindow::InRide(*Bike))
    {
        const bool InGroup=Group.Active(), WaitingForGroup=Group.Waiting(), LinkPending=WaitingForGroup && !Group.Connected();
        const bool Finished=DrivWindow::AtEnd(*Bike), OnTest=false;
        const FString Pedalling=Bike->Style==0 ? TEXT("auto") : (Bike->Style==1 ? TEXT("sittende") : TEXT("stående"));
        #include "DrivPausePanel.inl"
        Label(30,H-23,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),Ash,12.f);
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
            TEXT("1–6    Svinger       J    Bakken       T    Siste 300 m       R    Til start       B    Fototur"),Gold,15.f);
        Label(Left+22,Top+108,FString::Printf(TEXT("S   Tråkk   %s      P   Pissestopp"),
            Bike->Style==0 ? TEXT("Auto") : (Bike->Style==1 ? TEXT("Sittende") : TEXT("Stående"))),Ice,15.f);
        }
        if (Bike->Session.IsOpen())
        {
            Label(Left+517,Top+108,TEXT("ESC    Hovedmeny"),Gold,15.f);
            if (Bike->Session.bCompleted) Label(Left+517,Top+22,TEXT("RUTE FULLFØRT"),Green,15.f);
        }
        Label(30,H-23,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),Ash,12.f);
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
#if __has_include("DrivHub.h")
    if(AudioPopup && !Simple){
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


