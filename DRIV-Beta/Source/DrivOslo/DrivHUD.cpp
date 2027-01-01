#include "DrivGameMode.h"
#include "U2Coach.h"
#include "U3Settings.h"
#include "DrivManual.h"
#include "Gasbu.h"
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
#include "StreetAtlas.h"
#include "RidePanels.h"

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
#include "FlandersDust.inl"

void ADrivHUD::DrawHUD()
{
    Super::DrawHUD();
    ADrivPawn* Bike=Cast<ADrivPawn>(GetOwningPawn());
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
        Label(52,50,TEXT("BROSTEIN   /   Kontroller rutefil og rytterdata."),Rose,18.f);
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
    Bike->Atmos.Overlay(*Bike,Canvas);
    if((Bike->InFlanders() || (Bike->InNetwork() && U3::Get().Wet<.1f && U3::Get().Rain<.05f)) && !Bike->IsPhotoTour() && Bike->OnCobbles())
        DrawFlandersDust(Canvas,Bike->Distance,Bike->Seconds,Bike->CobblesMotion());
    #include "U3Panel.inl"
    if (Bike->IsPhotoTour()) return;
    if(Bike->Journal.Reel>=0.){
        Box(0,0,W,40,Ink,0);Box(0,H-62,W,62,Ink,0);
        Label(28,H-43,TEXT("BROSTEIN   /   HØYDEPUNKTER"),Ice,20,420,false,true);
        const TCHAR* Cut[]={TEXT("SPURT"),TEXT("HØYESTE PUNKT"),TEXT("INNSPURT")};
        Label(W*.5f-210,H-43,FString::Printf(TEXT("%s    ·    %.0f W    ·    %.1f km/t"),Cut[FMath::Clamp(Bike->Journal.ClipIndex,0,2)],Bike->Journal.ClipWatts,3.6*Bike->Journal.ClipVelocity),Gold,17,420,true);
        Label(W-210,H-43,TEXT("Y   Tilbake"),Ash,16);
        return;
    }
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
    const bool ShowRates=Bike->OnRates() && !Bike->bShowcase && Bike->Rates.Show(Bike->Metres,Bike->bPausedRide);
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
    if(Bike->Lookout() && !Bike->bPausedRide && !Bike->bShowcase && !Simple && !AudioPopup){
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
    const bool Scenic=Bike->InNetwork() || Bike->InFlanders() || Bike->bHamar || Bike->InSpain();
    const bool Gasbu=Bike->bHamar && !Bike->bHamarLong;
#if __has_include("DrivHub.h")
    const bool EnglishGasbu=Gasbu && DrivHub::English();
#else
    constexpr bool EnglishGasbu=false;
#endif
    const auto Waypoint=Bike->ScenicTarget();
    const double Remain=Scenic?FMath::Abs(Waypoint.Station-Bike->Metres):Tour?FMath::Abs(TourMark.Station-Bike->Metres):Down ? Bike->Metres-Bike->Valley.Return + Extra*(FDrivValley::DescentScale-1.) :
        (!Bike->bFree && (Bike->bValley || Bike->IsOsloNorth()) ? Bike->Valley.Next(Bike->Metres) : End)-Bike->Metres;
    const double BaseS=Tour && Down?Bike->Tour.Stop():0.;
    const float Split=float((Bike->Metres-BaseS)/(End-BaseS));
    const FLinearColor ModeColour=Bike->bLive?Green:Gold;
    const TCHAR* SensorMode=Bike->bDropped?TEXT("BRUDD"):Bike->bSensorOnly && Bike->bLive?
        (U2Trainer::Get().Erg && Bike->Session.ControlsGrade()?TEXT("ERG"):Bike->Session.TrainerLabel()):Bike->bLive?TEXT("LIVE"):Bike->bSensorOnly?TEXT("SØKER"):
        DrivManualWatts()>=0?TEXT("TESTMODUS"):TEXT("DEMO");
    RidePanels::Metrics(Paint,*Bike,Digits,Palette,W,Simple,(Bike->InNetwork() && Bike->Network->French)?TEXT("FRANKRIKE"):Bike->InFlanders()?TEXT("BELGIA"):Bike->InSpain()?TEXT("SPANIA"):Bike->bHamar?TEXT("HAMAR"):TEXT("NORGE"),SensorMode,!Bike->bDropped && (!Bike->bSensorOnly || Bike->bLive));
    #include "U2RidePanel.inl"
#if __has_include("DrivHub.h")
    if(!Bike->bShowcase && !ShowingResult && !AudioPopup)
        RidePanels::Rival(Paint,Bike->Session.Ghost,Palette,W,Simple?150.f:U2::Coach().Active()?191.f:74.f);
#endif

    if(!Simple)
    {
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
    const TCHAR* Destination=Scenic?Waypoint.Caption:Bike->bFree?*Bike->Roam.Target:Tour?TourMark.Caption:Bike->IsOsloNorth() ? Bike->Valley.Name(Bike->Metres) : ViaParking ? (Extra>120.?TEXT("VIA PARKERING"):TEXT("TRYVANNSVEIEN")) :
        (TowerRide && !Down && ClimbPosition>5100.) ? TEXT("TRYVANNSTÅRNET") : Bike->bValley ? (Down ? TEXT("OLAF BULLS VEI") : Bike->Valley.Name(Bike->Metres)) :
        Bike->bKopparen ? (Down?TEXT("FOSENHALLEN"):TEXT("KOPPAREN")) :
        Bike->bLyse ?
        (Bike->bReverse!=Down ? TEXT("LYSEBOTN") : Bike->bLyseOpp ? TEXT("ØYGARDSTØL") : TEXT("SIRDAL")) :
        (Down?TEXT("GRESSBANEN"):TEXT("TRYVANN"));
    const bool Roundabout=Gasbu && Bike->bHamarAgain && Waypoint.Station==DrivGasbu::Decision;
    Label(X+18,41,Roundabout && EnglishGasbu?TEXT("ROUNDABOUT"):Destination,Ice,16.f,194.f);
    if (Bike->bKopparen)
    {
        const bool Gravel=Kopparen::IsGravel(Bike->Metres);
        Label(X+220,42,Gravel?TEXT("GRUS"):TEXT("ASFALT"),Gravel?Gold:Ice,13.f,70.f,true,true);
    }
    else if(Bike->InNetwork()){
        const auto& Surface=Bike->Network->At(Bike->Metres);
        Label(X+209,42,Surface.Rock?TEXT("BROSTEIN"):Surface.Gravel?TEXT("GRUS"):TEXT("ASFALT"),Surface.Rock?Gold:Ash,12.f,88.f,true,true);
    }
    else if (Bike->InFlanders()){
        const bool Stones=Bike->OnCobbles();
        Label(X+209,42,Stones?TEXT("BROSTEIN"):TEXT("ASFALT"),Stones?Gold:Ash,12.f,88.f,true,true);
    }
    else if (Scenic || Tour || Bike->bValley || Bike->bRing3 || Bike->bEnebakk) Label(X+220,42,Down?TEXT("RETUR"):TEXT("ASFALT"),Ash,12.f);
    else Label(X+220,42,FString::Printf(TEXT("RUNDE  %d"),Bike->Lap),Ash,12.f);
    Digits(X+14,67,Decimal(Bike->Grade)+TEXT("%"),Bike->Grade<0.?Green:Gold,44.f);
    Label(X+183,66,Scenic?(Waypoint.Station>=End?TEXT("TIL MÅL"):TEXT("TIL DELMÅL")):Bike->bFree?TEXT("TIL KRYSS"):Tour?(Down?TEXT("TILBAKE"):TourMark.Station>=End?TEXT("TIL MÅL"):TEXT("TIL DELMÅL")):Bike->IsOsloNorth() ? (Bike->Valley.Next(Bike->Metres)>=End ? TEXT("TIL MÅL") : TEXT("TIL DELMÅL")) : TowerRide ? (Down?TEXT("TILBAKE"):ClimbPosition>=0.?TEXT("TIL MÅL"):TEXT("TIL DELMÅL")) : TEXT("TIL VENDING"),Ash,12.f);
    Label(X+183,83,Remain>=10000.?Decimal(Remain*.001)+TEXT(" km"):Whole(Remain)+TEXT(" m"),Ice,18.f);
    // The profile and simulation use the same height function.
    for (int32 I=0; I<90; ++I)
    {
        const float U=float(I)/89.f;
        const float Rise=2.f+float((Bike->ElevationAt(BaseS+U*(End-BaseS))-Bike->AltMin)/FMath::Max(1.,Bike->AltMax-Bike->AltMin))*35.f;
        Box(X+18+3*I,157-Rise,2,Rise+1,(Down ? U>=Split : U<=Split)?Gold:Ash);
    }
    Box(X+17+267*Split,117,3,45,Ice);

    if ((Scenic || Bike->bLyse || Bike->bKopparen || Bike->IsOsloNorth()) && Bike->PanelMode!=2)
    {
        Box(X,177,304,55,Ink);
        Label(X+18,184,Down?TEXT("RETUR"):TEXT("RUTETID"),Gold,12.f);
        Label(X+18,202,SplitTime(Bike->Seconds-Bike->LapStartTime),Ice,18.f,142.f,false,true);
        Label(X+186,184,TEXT("HØYDE"),Ash,12.f);
        Label(X+186,202,Whole(Bike->ElevationAt(Bike->Metres))+TEXT(" moh."),Ice,17.f);
    }
    }
    #include "NetworkHUD.inl"
    const FDrivSegment& Clock = Bike->ClimbTimer;
    const bool NearGasbuStart=Bike->Metres>=DrivGasbu::Foot-250. && Bike->Metres<=DrivGasbu::Foot;
    if(Gasbu && Bike->PanelMode!=2 && !Bike->GroupRide.Active() && !Bike->bShowcase &&
       (NearGasbuStart || ((Clock.bRunning || (Clock.bFinished && Bike->Metres<DrivGasbu::Decision)) && Clock.Elapsed>0.))){
        Box(28,260,292,65,Ink,14);
        const FLinearColor Tone=Clock.bFinished?Green:Gold;
        if(NearGasbuStart){
            Label(46,270,TEXT("GÅSBUBAKKEN"),Tone,13,133,false,true);
            Label(46,291,EnglishGasbu?TEXT("5.84 km  ·  4.8%"):TEXT("5,84 km  ·  4,8 %"),Ice,16,135);
            Label(187,270,EnglishGasbu?TEXT("TO START"):TEXT("TIL START"),Tone,13,114,true,true);
            Label(187,290,Whole(DrivGasbu::Foot-Bike->Metres)+TEXT(" m"),Ice,18,114,true,true);
        }else{
            Label(46,270,Clock.bFinished?(EnglishGasbu?TEXT("CLIMB TIME"):TEXT("DRAGTID")):TEXT("GÅSBUBAKKEN"),Tone,13,133,false,true);
            Label(46,291,Whole(Clock.Joules/Clock.Elapsed)+(EnglishGasbu?TEXT(" W avg."):TEXT(" W i snitt")),Ice,16,123);
            Label(165,280,SplitTime(Clock.Elapsed),Ice,23,138,true,true);
        }
    }
    if(Bike->StreamCount>0 && !ShowRates && !Simple && !Bike->bShowcase && !Bike->GroupRide.Active() && !Bike->bPausedRide){
        const bool TimerPanel=Gasbu && (NearGasbuStart || Clock.bRunning || (Clock.bFinished && Bike->Metres<DrivGasbu::Decision));
        const float TopStream=TimerPanel?333.f:260.f;
        const FLinearColor Signal=Bike->bStreamLite?Gold:Palette.Blue;
        Box(28,TopStream,292,45,Ink,13);
        Box(44,TopStream+13,5,18,Signal,2);
        Label(59,TopStream+8,Bike->bStreamLite?(English?TEXT("BASIC SCENERY"):TEXT("ENKEL GRAFIKK")):
            (English?TEXT("STREAMING"):TEXT("STRØMMING")),Signal,13,121,false,true);
        Label(178,TopStream+8,FString::Printf(TEXT("%d / %d %s"),
            Bike->StreamReady,Bike->StreamCount,English?TEXT("loaded"):TEXT("lastet")),Ice,13,129,true,true);
        Box(59,TopStream+29,242,4,DrivMarine::Stroke,2);
        if(Bike->StreamReady)Box(59,TopStream+29,242.f*Bike->StreamReady/Bike->StreamCount,4,Signal,2);
    }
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
            const auto& PB=Bike->Session.Ghost.Personal;
            if(Bike->IsTryvann() && PB.Points.Num()>=2 && !Bike->Session.bTogether){
                const double Delta=Clock.Elapsed-PB.Sample(ClimbPosition-Clock.StartGate,true);
                Label(X+17,185,FString::Printf(TEXT("PB   %+.1f s"),Delta),Delta<=0.?Green:Gold,14.f);
            }else Label(X+17,185,Clock.bFinished ? TEXT("SEGMENTTID") : TEXT("TRYVANN  /  SEGMENT"),Accent,13.f);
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
    if(!Bike->bShowcase && !Bike->bPausedRide && !Bike->bTrack)
    {
        const double BackStop=Tour?Bike->Tour.Stop():Bike->bValley?Bike->Valley.Return:0.;
        const bool Repeat=Gasbu && Bike->bHamarAgain;
        const double Span=Bike->IsOsloLoop()?End:Down?Bike->Metres-BackStop:End-Bike->Metres;
        const auto HeightAt=[&](double D){
            double Station=Bike->Metres+(Down?-D:D);
            if(Repeat && Station>=DrivGasbu::Decision)
                Station=DrivGasbu::Repeat+(Station-DrivGasbu::Decision);
            return Bike->ElevationAt(Station);
        };
        RidePanels::Terrain(Paint,RideAhead::Sample(Span,HeightAt),Palette,H-(Bike->PanelMode==0 && U2::Coach().Live.View>1?248.f:225.f),
            [&](float U,float Y,float A,float B,FLinearColor Colour,float Thickness){
                DrawLine(U*Scale,Y*Scale,A*Scale,B*Scale,Colour,Thickness*Scale);
            });
    }
    }
    const auto& Group=Bike->GroupRide;
    #include "CalpeRatesPanel.inl"
    if (!Simple && !ShowRates && Group.Active())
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
        if (Bike->InNetwork()) Label(30,H-23,TEXT("NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if (Bike->IsOsloNorth()) Label(30,H-23,TEXT("© Kartverket   ·   © OpenStreetMap-bidragsytere / ODbL   ·   Spilltrasé"),Ash,12.f);
        else if (Bike->bValley) Label(30,H-23,TEXT("Statens vegvesen / NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if (Bike->bKopparen) Label(30,H-23,TEXT("Statens vegvesen / NVDB    ·    © Kartverket / DTM1 + DOM1    ·    Bearbeidet"),Ash,12.f);
        else if(Bike->InFlanders()) Label(30,H-23,TEXT("Routen  ·  © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if(Bike->InSpain()) Label(30,H-23,Bike->InCalpe()?TEXT("Calpe   ·   Kart © OpenStreetMap-bidragsytere / ODbL"):TEXT("Axarquía   ·   Kart © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if(Gasbu) Label(30,H-23,TEXT("© Kartverket   ·   © OpenStreetMap-bidragsytere / ODbL   ·   Gåsbubakken 2246840"),Ash,12.f);
        else if(Bike->bHamar) Label(30,H-23,TEXT("Hamar   ·   Modellert spilltrasé"),Ash,12.f);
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
        Label(Left+22,Top+81,Gasbu?(EnglishGasbu?TEXT("E    One more climb    ·    Choose before the roundabout on the descent"):TEXT("E    Ta ett drag til    ·    Velg før rundkjøringa på vei ned")):Bike->bSensorOnly||Bike->bLive||Bike->bDropped ?
            TEXT("R    Start på nytt         V    Bytt datafelt         H    Skjul målinger"):
            (Scenic || Bike->IsOsloNorth()) ? TEXT("1–6    Delmål       T    Siste 300 m       R    Til start       B    Fototur") :
            Bike->bValley ? TEXT("1–6    Delmål       J    Gressbanen       T    Siste 300 m       R    Til start") :
            Bike->bKopparen ? TEXT("J    Før grus       T    Siste 300 m       R    Til start       B    Fototur") :
            TEXT("1–6    Svinger       J    Bakken       T    Siste 300 m       R    Til start       B    Fototur"),Gold,15.f);
        if(Bike->bEnebakk)Label(Left+22,Top+108,TEXT("S   Tråkk     Tab   Kart     K   Rekorder"),Ice,15.f);
        else Label(Left+22,Top+108,FString::Printf(TEXT("S   Tråkk   %s%s"),
            Bike->Style==0 ? TEXT("Auto") : (Bike->Style==1 ? TEXT("Sittende") : TEXT("Stående")),
             Bike->IsTryvann()?TEXT("      P   Pissestopp"):TEXT("")),Ice,15.f);
        }
        if (Bike->Session.IsOpen())
        {
            Label(Left+517,Top+108,TEXT("ESC    Hovedmeny"),Gold,15.f);
            if (Bike->Session.bCompleted) Label(Left+517,Top+22,TEXT("RUTE FULLFØRT"),Green,15.f);
        }
        if (Bike->InNetwork()) Label(30,H-23,TEXT("NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if (Bike->IsOsloNorth()) Label(30,H-23,TEXT("© Kartverket   ·   © OpenStreetMap-bidragsytere / ODbL   ·   Spilltrasé"),Ash,12.f);
        else if (Bike->bValley) Label(30,H-23,TEXT("Statens vegvesen / NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if (Bike->bKopparen) Label(30,H-23,TEXT("Statens vegvesen / NVDB    ·    © Kartverket / DTM1 + DOM1    ·    Bearbeidet"),Ash,12.f);
        else if(Bike->InFlanders()) Label(30,H-23,TEXT("Routen  ·  © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if(Bike->InSpain()) Label(30,H-23,Bike->InCalpe()?TEXT("Calpe   ·   Kart © OpenStreetMap-bidragsytere / ODbL"):TEXT("Axarquía   ·   Kart © OpenStreetMap-bidragsytere / ODbL"),Ash,12.f);
        else if(Gasbu) Label(30,H-23,TEXT("© Kartverket   ·   © OpenStreetMap-bidragsytere / ODbL   ·   Gåsbubakken 2246840"),Ash,12.f);
        else if(Bike->bHamar) Label(30,H-23,TEXT("Hamar   ·   Modellert spilltrasé"),Ash,12.f);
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
    if(Bike->bHamar && !Bike->bPausedRide){
        if(Gasbu && !Bike->bShowcase && !Bike->Dock.Asking() && DrivGasbu::CanChoose(Bike->Metres)){
            const auto Button=DrivGasbu::Button(W,H);
            auto* PC=GetOwningPlayerController();
            float MX=0.f,MY=0.f;
            const bool Hover=PC && PC->GetMousePosition(MX,MY) && Button.Contains(MX/Scale,MY/Scale);
            const bool Selected=Bike->bHamarAgain;
            const FLinearColor Tone=Selected?Green:Gold;
            const TCHAR* Title=Selected?(EnglishGasbu?TEXT("Another climb selected"):TEXT("Nytt drag valgt")):
                (EnglishGasbu?TEXT("One more climb"):TEXT("Ta ett drag til"));
            const TCHAR* Hint=Selected?(EnglishGasbu?TEXT("Cancel and return to Vikingskipet"):TEXT("Avbryt og fortsett til Vikingskipet")):
                (EnglishGasbu?TEXT("Turn at the roundabout and climb again"):TEXT("Snu i rundkjøringa og sykle opp igjen"));
            Box(Button.X,Button.Y,Button.W,Button.H,Hover?Ice:Tone,16);
            Box(Button.X+2,Button.Y+2,Button.W-4,Button.H-4,Hover?DrivMarine::Hot:Ink,14);
            Box(Button.X+13,Button.Y+12,40,40,Tone,10);
            Label(Button.X+13,Button.Y+20,TEXT("E"),DrivMarine::Card,20,40,true,true);
            Label(Button.X+67,Button.Y+9,Title,Ice,19,Button.W-80,false,true);
            Label(Button.X+67,Button.Y+36,Hint,Hover?Ice:Tone,14,Button.W-80);
        }else if(Bike->bHamarFriend){
            const FVector Anchor=Project(Bike->HamarTag);
            if(Anchor.Z>0. && W>324.f){
                const float PX=FMath::Clamp(float(Anchor.X)/Scale-154.f,6.f,W-314.f);
                const float PY=FMath::Max(76.f,float(Anchor.Y)/Scale-65.f);
                Box(PX,PY,308,57,Ink,13);
                Label(PX+6,PY+6,TEXT("Sander"),Gold,15,296,true,true);
                Label(PX+6,PY+27,TEXT("god tur, hilsen Team Eitrem"),Ice,16,296,true,true);
            }
        }
    }
    if(!Bike->bPausedRide){
        #include "OsloMap.inl"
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
