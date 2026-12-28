#include "DrivGameMode.h"
#include "DrivManual.h"
#include "DrivWindow.h"
#include "DrivCelebration.h"
#include "FtpHUD.h"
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

void ADrivHUD::DrawHUD()
{
    Super::DrawHUD();
    const ADrivPawn* Bike=Cast<ADrivPawn>(GetOwningPawn());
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
        Label(52,50,TEXT("DRIV   /   Kontroller rutefiler og rider.drv i Content/DrivData."),Rose,18.f);
        return;
    }
    const bool TestRide=Bike->RouteId==FtpHill::Id;
    // Weather stays in the photograph and in clean-camera mode (H).
    if (TestRide && !Bike->bAtlas && !Bike->bGarage)
    {
        FtpHUD::Snowfall(*Bike,W,H,[&](float X,float Y,float DX,float DY,float Size,float Alpha)
        {
            // Canvas lines discard alpha. Translucent tiles let snow fade in
            // over the treeline and stay soft as flakes pass the lens.
            const float Width=FMath::Max(1.f,Size*Scale);
            const float Span=FMath::Sqrt(DX*DX+DY*DY)*Scale;
            const FVector2D Mid((X+DX*.5f)*Scale,(Y+DY*.5f)*Scale);
            const FVector2D Extent(FMath::Max(Width,Span),Width);
            FCanvasTileItem Tile(Mid-Extent*.5,Extent,FLinearColor(.88f,.96f,1.f,Alpha));
            Tile.BlendMode=SE_BLEND_Translucent;
            if(Span>Width*1.3f)
            {
                Tile.PivotPoint=FVector2D(.5,.5);
                Tile.Rotation=FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(DY,DX)),0.);
            }
            Canvas->DrawItem(Tile);
        });
    }
    if ((Bike->IsPhotoTour() && !Bike->Island && !Bike->bShowcase && !Bike->bFtpPreview)) return;
    if (!Bike->bAtlas && !Bike->bGarage)
        DrivCelebration::Draw(Paint,Bike->Session,W,TestRide?144.f:26.f);
    if (Bike->bHideHUD && !Bike->bPausedRide) { DrivWindow::DrawDock(*Bike,W,H,Box,Label); return; }
    const auto Whole=[](double N) { return FString::FromInt(int32(FMath::RoundToInt(N))); };
    const auto Decimal=[](double N) { return FString::Printf(TEXT("%.1f"),N).Replace(TEXT("."),TEXT(",")); };
    const auto Pulse=[&](double N) { return N>0. ? Whole(N) : FString(TEXT("--")); };
    const int32 Time=int32(Bike->Seconds);
    const bool Solar=Bike->RouteId!=0;
    const auto& Tour=Bike->Tours[Bike->RouteId];
    const FLinearColor Sea=DrivMarine::Accent, Sand=DrivMarine::Positive, Snow=DrivMarine::Pulse;
    const FLinearColor Night=DrivMarine::Card, Muted=DrivMarine::Secondary;
    #include "SolernaHUD.inl"
    if(Bike->bAtlas)
    {
        const float X0=(W-1016.f)*.5f,Y0=(H-596.f)*.5f;
        Box(0,0,W,H,FLinearColor(.008f,.022f,.032f,.32f),0.f);
        Box(X0,Y0,1016,596,Night);
        Label(X0+30,Y0+20,TEXT("S O L A R A"),Ice,37.f);
        Label(X0+32,Y0+70,TEXT("Velg 1–9 for en tur eller F for FTP-test. Nytt valg nullstiller turen."),Muted,16);
        Label(X0+699,Y0+34,TEXT("1–9   /   220 W   /   90 KG"),Sea,17);
        const TCHAR* Bands[]={TEXT("KYST"),TEXT("VINÅSER"),TEXT("HØYFJELL")};
        const double RoadKM[]={5.59,68.2,102.3,136.4,61.2,88.7,114.9,38.9,41.3,33.0};
        const FLinearColor Accents[]={Sea,Sand,Snow};
        for(int32 Col=0;Col<3;++Col)
        {
            const float A=X0+32+Col*321;
            const FLinearColor Accent=Accents[Col];
            Label(A,Y0+113,Bands[Col],Accent,18.f);
            Box(A,Y0+140,307,2.f,Accent);
            for(int32 Row=0;Row<3;++Row)
            {
                const int32 Id=1+3*Col+Row;
                const auto& Item=Bike->Tours[Id];
                const float B=Y0+149+Row*91;
                const bool Current=Id==Bike->RouteId;
                Box(A,B,307,84,Current?DrivMarine::Hot:DrivMarine::Soft);
                if(Current) Box(A+7,B+16,4,52,Accent,2.f);
                Digits(A+14,B+22,FString::FromInt(Id),Accent,37);
                Label(A+52,B+13,Item.Title,Ice,20.f);
                Label(A+52,B+48,FString::Printf(TEXT("%d t   /   %s km   /   %.0f hm"),Item.Hours,
                    *Decimal(RoadKM[Id]),Item.Ascent),Muted,15.f);
            }
        }
        FtpHUD::Choice(X0+32,Y0+429,TestRide,Box,Label);
        Label(X0+32,Y0+520,TEXT("0   Tryvann          I   Solerna Island          K   Rytter og sykkel          G   Lukk menyen"),Ice,17.f);
        Label(X0+32,Y0+555,Bike->TourError.IsEmpty()?TEXT("Mellomrom starter turen etter rutevalg."):Bike->TourError,Muted,15.f);
        return;
    }
    if(Bike->bGarage)
    {
        const float A=32.f,B=H*.5f-244.f;
        Box(A,B,389,488,Night);
        Box(A+21,B+8,346,3,Sea,1.5f);
        Label(A+22,B+23,TEXT("R Y T T E R"),Ice,27.f);
        Label(A+23,B+68,TEXT("Trykk på tallet for å bytte"),Muted,16.f);
        const TCHAR* Jersey[]={TEXT("Oslo  /  Hvit"),TEXT("Oslo  /  Svart"),TEXT("Oslo  /  Korall"),TEXT("Laguna  /  Turkis"),TEXT("Racing  /  Blå"),TEXT("Sierra  /  Sand")};
        const TCHAR* Lid[]={TEXT("Hvit"),TEXT("Grafitt"),TEXT("Kongeblå"),TEXT("Oransje")};
        const TCHAR* Model[]={TEXT("Lidl-Trek Madone   /   RED AXS"),TEXT("DRIV   /   Karbon"),TEXT("DRIV   /   Perlehvit")};
        const TCHAR* Skin[]={TEXT("02"),TEXT("01"),TEXT("03"),TEXT("04"),TEXT("05")};
        const TCHAR* Titles[]={TEXT("TRØYE"),TEXT("HJELM"),TEXT("SYKKEL"),TEXT("HUDTONE")};
        const TCHAR* Picks[]={Jersey[Bike->Kit],Lid[Bike->Helmet],Model[Bike->BikePaint],Skin[Bike->Complexion]};
        for(int32 I=0;I<4;++I)
        {
            const float Y=B+110+74*I;
            Box(A+22,Y,343,1,FLinearColor(.07f,.15f,.18f));
            Digits(A+23,Y+19,Whole(I+1),Sea,32.f);
            Label(A+60,Y+10,Titles[I],Muted,13.f);
            Label(A+60,Y+32,Picks[I],Ice,17.f);
        }
        Label(A+22,B+416,TEXT("C   Vinkel        K   Tilbake        G   Ruter"),Sea,16.f);
        Label(A+22,B+451,TEXT("Valgene lagres på denne PC-en."),Muted,14.f);
        return;
    }
    if(Bike->bShowcase && Bike->bPausedRide) return;
    const bool Down=Bike->bReturning;
    const bool IslandFree=Bike->Island && Bike->Island->Open;
    const double Remain=IslandFree&&Bike->Island->LastGate>Bike->Metres?Bike->Island->LastGate-Bike->Metres:Down ? Bike->Metres : Bike->CourseLength()-Bike->Metres;
    const float Split=float(Bike->Metres/Bike->CourseLength());
    const FLinearColor ModeColour=Bike->bLive?Green:Gold;
    const FLinearColor Panel=TestRide?FtpHUD::Panel:Ink;
    Box(28,26,292,181,Panel);
    Box(46,44,6,12,Gold,3.f);
    Label(59,41,Bike->Island?TEXT("SOLERNA ISLAND"):TestRide?TEXT("SOLARA  ·  FTP HILL"):Solar?TEXT("DRIV  ·  SOLARA"):TEXT("DRIV  ·  OSLO"),Ice,15.f,138.f);
    if (Bike->bSensorOnly && Bike->bLive && !Bike->bDropped)
        Label(201,41,Bike->Session.TrainerLabel(),Bike->Session.ControlsGrade()?Green:Gold,13.f,108.f,true,true);
    else Label(226,41,Bike->bDropped?TEXT("BRUDD"):(Bike->bLive?TEXT("RULLE"):(Bike->bSensorOnly?TEXT("SØKER"):(DrivManualWatts()>=0 ? TEXT("MANUELL") : TEXT("DEMO")))),ModeColour);
    Digits(44,67,Whole(Bike->Power),Ice,Bike->Power>=999.5 ? 61.f : 76.f);
    Label(202,77,TEXT("WATT"),Gold,18.f);
    Label(202,104,Whole(Bike->Rpm)+TEXT("  RPM"),Ash,16.f);
    if (Bike->bLive && Bike->Session.ControlsGrade() && Bike->Session.TrainerGear>0)
        Label(202,124,FString::Printf(TEXT("G  %d"),Bike->Session.TrainerGear),Gold,15.f);
    Box(47,145,253,1,DrivMarine::Stroke);
    Digits(47,156,Pulse(Bike->Bpm),Rose,29.f);
    Digits(127,156,Decimal(Bike->Speed*3.6),Ice,29.f);
    Digits(227,156,Whole(Bike->Work/(4184.*.24)),Ice,29.f);
    Label(49,186,TEXT("PULS"),Ash,12.f);
    Label(129,186,TestRide?TEXT("VIRT. KM/T"):TEXT("KM/T"),Ash,12.f);
    Label(229,186,TEXT("KCAL"),Ash,12.f);

    const float X=W-332;
    Box(X,26,304,147,Panel);
    Label(X+18,41,IslandFree?TEXT("Free Ride"):TestRide?TEXT("LØYPEPROFIL"):Solar?Tour.Title:Down?TEXT("GRESSBANEN"):TEXT("TRYVANN"),Ice,16.f,184.f);
    Label(X+211,42,(Bike->Island||TestRide)?Whole(Bike->ElevationAt(Bike->Metres))+TEXT(" moh."):
        Solar?FString::Printf(TEXT("RUTE  %02d"),Bike->RouteId):FString::Printf(TEXT("RUNDE  %d"),Bike->Lap),Ash,13.f);
    Digits(X+14,67,Decimal(Bike->Grade)+TEXT("%"),Down || Bike->Grade<0.?Green:Gold,44.f);
    Label(X+183,66,IslandFree?TEXT("TIL KRYSS"):Down?TEXT("TIL START"):Solar?TEXT("TIL MÅL"):TEXT("TIL VENDING"),Ash,12.f);
    Label(X+183,83,Remain>=1000.?Decimal(Remain*.001)+TEXT(" km"):Whole(Remain)+TEXT(" m"),Ice,18.f);
    if (TestRide)
    {
        FtpHUD::Ride(*Bike,W,H,Box,Label,Digits,Whole,Decimal);
    }
    else
    {
        // The profile and simulation use the same height function.
        for (int32 I=0; I<90; ++I)
        {
            const float U=float(I)/89.f;
            const float Rise=float((Bike->ElevationAt(U*Bike->CourseLength())-Bike->MinHeight)/(Bike->MaxHeight-Bike->MinHeight))*33.f;
            Box(X+18+3*I,157-Rise,2,Rise+1,(Down ? U>=Split : U<=Split)?Gold:Ash);
        }
        Box(X+17+267*Split,117,3,45,Ice);
    }

    #include "SolernaNav.inl"
    const FDrivSegment& Clock = Bike->ClimbTimer;
    if (!Solar && Bike->PanelMode!=2 && (Clock.bRunning || Clock.bFinished || (!Down && Bike->Metres<=Clock.StartGate)))
    {
        const FLinearColor Accent = Clock.bFinished ? Green : Gold;
        Box(X,177,304,53,Ink);
        Box(X+8,190,3,27,Accent,1.5f);
        if (!Clock.bRunning && !Clock.bFinished)
        {
            Label(X+17,185,TEXT("TRYVANN    /    5,56 KM"),Ice,14.f);
            Label(X+17,206,Whole(Clock.StartGate-Bike->Metres)+TEXT(" m til tidtaking"),Gold,15.f);
        }
        else
        {
            Label(X+17,185,Clock.bFinished ? TEXT("SEGMENTTID") : TEXT("TRYVANN"),Accent,13.f);
            Label(X+17,205,Clock.bFinished ? Whole(Clock.Joules/Clock.Elapsed)+TEXT(" W i snitt") :
                Whole(Clock.Remaining(Bike->Metres))+TEXT(" m til mål"),Ice,15.f);
            const int32 Tenths = FMath::FloorToInt32(Clock.Elapsed*10.);
            Digits(X+160,188,FString::Printf(TEXT("%02d:%02d,%d"),Tenths/600,Tenths/10%60,Tenths%10),Ice,29.f);
        }
    }

    if (Bike->PanelMode!=2)
    {
        const float Y=H-120.f;
        Box(28,Y,422,93,Panel);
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
    if (Bike->bPausedRide && DrivWindow::InRide(*Bike))
    {
        const bool WaitingForGroup=false, LinkPending=false;
        const bool Finished=Bike->bFinished, OnTest=TestRide;
        #include "DrivPausePanel.inl"
        if (!Solar) Label(30,H-23,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),Ash,12.f);
    }
    else if (Bike->bPausedRide && !TestRide)
    {
        const float Left=FDrivDock::Left(W,true), Top=H-FDrivDock::PauseOffset+38.f;
        Box(Left,Top-38,712,36,Night);
        Label(Left+22,Top-29,Bike->Session.IsOpen()?TEXT("ESC   Hovedmeny       R   Start på nytt       P   Pissestopp       H   Skjul målinger"):TEXT("G   Rutevalg       K   Rytter og sykkel       R   Start på nytt       V   Datafelt"),Sea,15.f);
        Box(Left,Top,712,114,Ink);
        Box(Left+17,Top,678,3,ModeColour,1.5f);
        Label(Left+22,Top+17,Bike->bDropped?TEXT("Signal mistet. Koble til rulla på nytt."):
            Bike->bSensorOnly && !Bike->bLive?TEXT("Venter på watt fra rulla"):
            Bike->bFinished?(Bike->Session.IsOpen()?
                (Bike->Session.bCompleted?TEXT("RUTE FULLFØRT"):TEXT("I MÅL   /   Ingen medalje etter hopp")):
                TEXT("I MÅL     /     G   Velg ny rute")):(Bike->Seconds>0.?TEXT("MELLOMROM    /    Fortsett turen"):TEXT("MELLOMROM    /    Start turen")),Ice,23.f);
        if (Bike->bSensorOnly && Bike->Session.ControlsGrade())
            Label(Left+22,Top+53,FString::Printf(TEXT("%.1f kg [venstre / høyre]    Løypestyring    Gir [opp / ned]    Kamera [C]    Lyd [M]"),Bike->Mass),Ash,15.f);
        else if (Bike->bSensorOnly)
            Label(Left+22,Top+53,FString::Printf(TEXT("Vekt  %.1f kg   [venstre / høyre]      Kun målinger      Kamera  [C]      Lyd  [M]"),Bike->Mass),Ash,15.f);
        else if (DrivManualWatts()>=0) Label(Left+22,Top+53,FString::Printf(TEXT("Manuelt  %.0f W     Pil opp / ned   ±10 W     Kamera  [C]     Lyd  [M]"),Bike->Power),Ash,15.f);
        else Label(Left+22,Top+53,FString::Printf(TEXT("Vekt  %.1f kg  [venstre / høyre]      Rullemotstand  %.0f %%  [D]      Kamera  [C]      Lyd  [M]"),
            Bike->Mass,Bike->Difficulty*100.),Ash,15.f);
        Label(Left+22,Top+81,IslandFree?TEXT("1–4   Velg vei       U   Snu i neste kryss       R   Til start       H   Skjul målinger"):Bike->bSensorOnly||Bike->bLive||Bike->bDropped ?
            TEXT("R    Start på nytt         V    Bytt datafelt         H    Skjul målinger"):
            TEXT("1–6    Svinger       J    Bakken       T    Siste 300 m       R    Til start       B    Fototur"),Gold,15.f);
        if(!Solar) Label(30,H-23,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),Ash,12.f);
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
    DrivWindow::Draw(GetOwningPlayerController(),*Bike,W,Box,Label);
    DrivWindow::DrawDock(*Bike,W,H,Box,Label);
    if (!Bike->bMaterialReady)
    {
        const float Top=TestRide?151.f:27.f;
        Box(W*.5f-245,Top,490,42,Ink);
        Label(W*.5f-230,Top+12,TEXT("Mangler farger. Kjør Content/Python/init_unreal.py i editoren."),Rose,15.f);
    }
}
