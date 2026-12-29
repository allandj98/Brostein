#include "DrivGameMode.h"
#include "DrivManual.h"
#include "DrivWindow.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include <cmath>

void ADrivPawn::ResetRide(double Start)
{
    Traffic.Reset(*this);
    Session.BeginLeg();
    HeroEffort=FDrivEffort{};
    bPausedRide = true;
    bReturning = false;
    bFinished = false;
    if(Island) ResetIsland();
    if (!(Start >= 0. && Start <= CourseLength())) Start = 0.;
    Metres = Start;
    Ftp.Reset(RouteId==FtpHill::Id?Start:0.);
    if(RouteId==FtpHill::Id && !bLive && !bSensorOnly && DrivManualWatts()<0) DemoWatts=FtpHill::DemoPower(Start);
    ClimbTimer = FDrivSegment{};
    PhotoIndex = -1;
    if (!bLive) Rpm=0.;
    if (DrivManualWatts()>=0) DemoWatts=DrivManualWatts();
    if (!bLive) Power = bDropped || bSensorOnly ? 0. : DemoWatts;
    if (DrivManualWatts()>=0)
    {
        UE_LOG(LogTemp,Display,TEXT("DRIV INPUT manual %d W"),int32(Power));
    }
    Seconds = Distance = Work = Speed = Climbing = NPower = HeartSum = HeartSeconds = 0.;
    Phase = WindowSum = FourthSum = SampleTime = SampleJoules = 0.;
    Lap = 1;
    WindowCount = 0;
    SampleCount = 0;
    Samples.Init(0.,30);
    UpdateGrade();
    Pose();
}

void ADrivPawn::UpdateGrade()
{
    const double A = FMath::Max(0., Metres-9.);
    const double B = FMath::Min((Path.Num()-1)*2., Metres+9.);
    // Centimetres of rise per metre is the numerical grade in percent.
    Grade = (At(B).Z - At(A).Z) / (B-A) * (bReturning ? -1. : 1.);
    if(RouteId==FtpHill::Id) Grade=FtpHill::GradeAt(Metres,Grade);
}

void ADrivPawn::RecordPower(double Dt)
{
    Work += Power*Dt;
    if (Bpm>0.) { HeartSum += Bpm*Dt; HeartSeconds += Dt; }
    // Integrate exact one-second samples regardless of render rate.
    while (Dt>1.e-10)
    {
        const double Slice = FMath::Min(Dt, 1.-SampleTime);
        SampleTime += Slice;
        SampleJoules += Slice*Power;
        Dt -= Slice;
        if (SampleTime >= 1.-1.e-10)
        {
            double& Slot = Samples[SampleCount%30];
            WindowSum += SampleJoules-Slot;
            Slot = SampleJoules;
            SampleJoules = SampleTime = 0.;
            if (++SampleCount>=30)
            {
                const double Square = FMath::Square(WindowSum/30.);
                FourthSum += Square*Square;
                NPower = std::sqrt(std::sqrt(FourthSum/++WindowCount));
            }
        }
    }
}

void ADrivPawn::MoveRide(double Dt)
{
    // Split at every timing gate. A frame straddling the start or finish of the
    // effort contributes only the part actually ridden inside the 20 minutes.
    if(Island && Island->Open)ChooseIslandTurn();
    const bool bFtpRide=RouteId==FtpHill::Id && Lap==1;
    const double Gate=bFtpRide?FtpHill::NextGate(Metres):CourseLength();
    const double Frame=Dt, Old=Metres;
    const double LaneScale = FMath::Clamp((LaneAt(Metres+1.)-LaneAt(Metres-1.)).Size()*.005,.70,1.30);
    if(bFtpRide && (Gate==FtpHill::WarmEnd || Gate==FtpHill::Summit))
    {
        // A fixed virtual road speed here preserves the same route, summit
        // and 20:00 clock at every power, including a real zero watt sample.
        if(Gate==FtpHill::WarmEnd)
        {
            Dt=FMath::Min(Dt,FtpHill::WarmSeconds-Seconds);
            const double T=Seconds+Dt;
            Metres=T>=FtpHill::WarmSeconds-1.e-8?Gate:
                Gate*(T<10.?T*T/20.:T-5.)/(FtpHill::WarmSeconds-5.);
        }
        else
        {
            Dt=FMath::Min(Dt,FtpHill::TestSeconds-Ftp.Elapsed);
            Ftp.Accumulate(Dt,Power);
            Metres=Ftp.bComplete?Gate:FtpHill::HillStart+
                (Gate-FtpHill::HillStart)*Ftp.Elapsed/FtpHill::TestSeconds;
            if(Ftp.bComplete && Ftp.bValid && bLive)
            {
                Ftp.bFromTrainer=true;
                SaveFtpResult();
            }
        }
        Speed=(Metres-Old)*LaneScale/FMath::Max(Dt,1.e-10);
    }
    else
    {
        const double Slope = Grade*.01, M = Mass+Session.Bike.Kg;
        const double Resistance = Session.Bike.Resistance(M,Slope,Speed,Session.bGravel);
        double Acceleration = (.972*Power/FMath::Max(1.25,Speed)-Resistance)/(M+1.6);
        // Look down the actual riding lane before a bend. Brake progressively
        // rather than snapping the rider to a new speed at the apex.
        const double Dir = bReturning ? -1. : 1.;
        if (Speed>4.)
        {
            double Limit=24.;
            for (double Ahead=0.; Ahead<=110.; Ahead+=2.)
            {
                const double K=FMath::Abs(Curvature(Metres+Dir*Ahead));
                if (K<.007) continue;
                Limit=FMath::Min(Limit,FMath::Sqrt(3.8/K + 2.*2.35*Ahead*.85));
            }
            Acceleration=FMath::Min(Acceleration,3.*(Limit-Speed));
        }
        Speed = FMath::Clamp(Speed+Dt*FMath::Clamp(Acceleration,-5.2,3.5),0.,24.);
        if(bFtpRide && Speed>0. && Speed*Dt>=(Gate-Metres)*LaneScale)
        {
            Dt=(Gate-Metres)*LaneScale/Speed;
            Metres=Gate;
        }
        else Metres = FMath::Clamp(Metres + Dir*Speed*Dt/LaneScale, 0., Gate);
    }
    const double End = CourseLength();
    Distance += FMath::Abs(Metres-Old)*LaneScale;
    Climbing += FMath::Max(0.,(At(Metres).Z-At(Old).Z)*.01);
    if (!RouteId && !bReturning) ClimbTimer.Advance(Old, Metres, Dt, Power);
    Seconds += Dt;
    Session.Stream.Observe(bLive,Rpm,Bpm,Speed,At(Metres).Z*.01,Grade,Mass);
    Session.Advance(Old,Metres,Island&&Island->Open?1.e12:End,Dt,LaneScale,(At(Metres).Z-At(Old).Z)*.01,
        Power,bReturning,ClimbTimer.bFinished?ClimbTimer.Elapsed:0.,RouteId>0);
    RecordPower(Dt);
    if (!bLive) Rpm = Power>0. ? FMath::Clamp(74.+Power*.044-Grade*.52,56.,110.) : 0.;
    Phase = FMath::Fmod(Phase+Dt*Rpm/60.,1.);
    // Drive the launcher's DRV2 posture from the elapsed part of this ride
    // step. The garage rig and all speed, cadence and FTP clocks stay separate.
    if(Hero.Style.Enabled)
    {
        const bool WantsStand=Power>=520. || (Grade>=7. && Rpm<68. && Power>210.) ||
            (Grade>=9. && Power>=335.) ||
            (HeroEffort.Stance(0)>.5 && (Power>=480. || (Grade>=8. && Power>=295.)));
        HeroEffort.Step(Dt,Power>35. && Rpm>20.,0,WantsStand);
        const double Ahead=(bReturning ? -1. : 1.)*FMath::Clamp(.82*Speed,3.,11.);
        HeroEffort.Body.Step(Dt,Speed,Rpm,Power,Curvature(Metres),Curvature(Metres+Ahead));
    }
    if ((!bReturning && Metres>=End) || (bReturning && Metres<=0.))
    {
        if(Island)
        {
            // A timed tour earns one finish. Roll straight into open riding.
            // On entry keep the last portion of the course for the camera.
            Island->Open=true;
            const bool Valid=Session.bReturnValid;
            Session.BeginLeg();
            if(Valid){Session.Progress.Start(0.);Session.Progress.Last=Metres;}
            ChooseIslandTurn();
            UpdateGrade();
            return;
        }
        // Standalone route checks and demos still stop at their timing gate.
        if(RouteId && (!Session.IsOpen() || Session.bCheck))
        {
            bPausedRide=bFinished=true;
            Speed=0.; LastSent=-100.;
            if (DrivManualWatts()<0) ReadDevice();
            UpdateGrade();
            return;
        }
        if(RouteId==FtpHill::Id || bReturning)
        {
            // A closed loop or completed return actually crosses station zero.
            // A skipped leg earns nothing, but the next full leg starts clean.
            ++Lap;
            Metres=0.;
            Session.BeginLeg();
            Session.Progress.Start(Metres);
        }
        if(RouteId==FtpHill::Id)
        {
            // This route is closed. Keep the completed FTP estimate while the
            // rider rolls directly into free riding at normal road speed.
            LastSent=-100.;
            UpdateGrade();
            if(Frame-Dt>1.e-10) MoveRide(Frame-Dt);
            return;
        }
        // The other nine Solara routes are point-to-point. The return leg
        // counts towards the ride, but only a full outbound leg earns a chest.
        if (bReturning) ClimbTimer=FDrivSegment{};
        bReturning = !bReturning;
        LastSent=-100.;
        if (APlayerController* PC=Cast<APlayerController>(GetController()))
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        Speed = FMath::Min(Speed, 2.5);
    }
    UpdateGrade();
    if(bFtpRide && Metres==Gate)
    {
        if(!bLive && !bSensorOnly && DrivManualWatts()<0) Power=DemoWatts=FtpHill::DemoPower(Metres);
        LastSent=-100.;
        if(Frame-Dt>1.e-10 && !bPausedRide) MoveRide(Frame-Dt);
    }
}

void ADrivPawn::UpdatePhotos(float Delta, bool bToggle)
{
    if(Island && bBatchPhotos && FParse::Param(FCommandLine::Get(),TEXT("SolernaShots")))
    #include "SolernaShots.inl"
    if(bFtpPreview) { UpdateFtpPreview(Delta,bToggle); return; }
    if(bShowcase)
    {
        // Reproducible frame review of actual menus, equipped rider, motion
        // and the three landscape families. Never writes player settings.
        struct FView {int32 Route; double S; int32 Jersey,Lid;};
        static constexpr FView Views[]={
            {1,272,0,0}, {1,236,0,0}, {1,236,0,0}, {1,272,0,0},
            {1,0,0,0}, {1,8722,0,0}, {1,32061,0,0}, {1,144,0,0},
            {5,16,3,1}, {5,34,3,1}, {5,3222,3,1}, {5,2100,2,0},
            {7,35548,3,1}, {8,30110,3,1}, {8,27380,4,2}, {8,30554,4,2},
            {9,32766,0,0}, {9,30896,4,2}, {9,32724,0,0}, {9,32200,0,0}
        };
        if(!bToggle)
        {
            if(!bPausedRide)
            {
                double Left=FMath::Clamp(double(Delta),0.,.1);
                while(Left>1.e-8){ const double Dt=FMath::Min(Left,1./60.); MoveRide(Dt); Left-=Dt; }
                Animate(false); Pose();
            }
            PhotoTimer+=FMath::Min(Delta,.1f);
            if(PhotoTimer>=2.1 && !FScreenshotRequest::IsScreenshotRequested())
            {
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Solara-%02d-R%d-"),PhotoIndex,RouteId),false,true);
                PhotoTimer=-.75;
            }
            if(PhotoTimer>=0. || PhotoTimer<-.45 || FScreenshotRequest::IsScreenshotRequested()) return;
        }
        const int32 Next=bToggle?0:PhotoIndex+1;
        if(Next>=int32(UE_ARRAY_COUNT(Views))) {PhotoIndex=-1;return;}
        const FView View=Views[Next];
        if(View.Route!=RouteId && !SetRoute(View.Route)){PhotoIndex=-1;return;}
        ResetRide(View.S);
        PhotoIndex=Next; PhotoTimer=0.;
        bAtlas=Next==0; bGarage=Next==1;
        Kit=View.Jersey; Helmet=View.Lid; BikePaint=0; Complexion=0;
        Phase=(Next%4==2 ? 13. : 9.)/32.;
        if(Next==4)
        {
            bPausedRide=false;
            while(Metres<226.) MoveRide(1./60.);
        }
        Dress(false); UpdateGrade(); Pose();
        return;
    }
    // Demo only. Let exposure and temporal antialiasing settle after each cut.
    double Marks[] = {755.,1334.,2196.,2310.,2590.,2910.,3070.,4730.,4862.,5060.,5340.,5540.};
    constexpr int32 Count = UE_ARRAY_COUNT(Marks);
    if(RouteId)
    {
        constexpr double Stops[]={.0,.004,.055,.128,.232,.365,.47,.62,.775,.874,.94,.998};
        for(int32 I=0;I<Count;++I) Marks[I]=FMath::Min(CourseLength()-15.,Stops[I]*CourseLength());
        if(RouteId==FtpHill::Id)
        {
            const double Scenic[]={0.,340.,FtpHill::WarmEnd-30.,FtpHill::RiseEnd+275.,FtpHill::HillStart-28.,
                FtpHill::HillStart+850.,FtpHill::Summit-1200.,FtpHill::Summit-340.,FtpHill::Summit-28.,
                FtpHill::Summit+500.,FtpHill::Coast+460.,FtpHill::Finish-45.};
            for(int32 I=0;I<Count;++I) Marks[I]=Scenic[I];
        }
    }
    if (bLive || bDropped) { PhotoIndex = -1; return; }
    if (bToggle && PhotoIndex<0)
    {
        PreviousCamera = CameraMode;
        PreviousMetres = Metres;
        bPreviousReturn = bReturning;
        bReturning = false;
        CameraMode = 0;
        PhotoTimer = 0.;
        PhotoIndex = 0;
        Metres = Marks[0];
    }
    else if (PhotoIndex>=0)
    {
        PhotoTimer += FMath::Min(Delta,.1f);
        if (PhotoTimer>=2.4 && !FScreenshotRequest::IsScreenshotRequested())
        {
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("DRIV-R%d-%dm-"),RouteId,int32(Metres)),false,true);
            PhotoTimer = -1.;
        }
        if (PhotoTimer<0. && PhotoTimer>-.65 && !FScreenshotRequest::IsScreenshotRequested())
        {
            PhotoTimer = 0.;
            ++PhotoIndex;
            if (PhotoIndex<Count) Metres = Marks[PhotoIndex];
        }
        if (bToggle || PhotoIndex>=Count)
        {
            CameraMode = PreviousCamera;
            Metres = PreviousMetres;
            bReturning = bPreviousReturn;
            PhotoIndex = -1;
        }
    }
    UpdateGrade();
    Pose();
}

void ADrivPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!bDataReady) return;
    if (Session.IsOpen() && !Session.bReady)
    {
#if WITH_EDITOR
        if (FAssetCompilingManager::Get().GetNumRemainingAssets()==0)
#endif
        {
            // The off-screen launcher test may also capture the first playable
            // view. This never adds a frame to an ordinary startup.
            if (Session.bCheck && FParse::Param(FCommandLine::Get(),TEXT("DrivSessionShot")))
            {
                static int32 WarmFrames=24;
                if (WarmFrames>0)
                {
                    if (--WarmFrames==0)
                        FScreenshotRequest::RequestScreenshot(Session.File+TEXT(".png"),false,false);
                    return;
                }
                if (FScreenshotRequest::IsScreenshotRequested()) return;
            }
            if (Session.bCheck && Session.Frames==3 && FParse::Param(FCommandLine::Get(),TEXT("DrivCareerCheck")))
            {
                #include "DrivCareerCheck.inl"
            }
            Session.Frame(bPausedRide);
        }
    }
    if (bBatchPhotos)
    {
#if WITH_EDITOR
        if(PhotoIndex==0 && FAssetCompilingManager::Get().GetNumRemainingAssets()>0) return;
#endif
        UpdatePhotos(DeltaTime, false);
        if (!IsPhotoTour())
        {
            UE_LOG(LogTemp, Display, TEXT("DRIV: Photo tour complete."));
            bBatchPhotos = false;
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    // Off-screen scene QA is manual, isolated from launch sessions and hardware.
    if (Session.bStreetDemo && !Session.IsOpen() && DrivManualWatts()>=0)
    {
        if (FScreenshotRequest::IsScreenshotRequested()) return;
        bPausedRide=false;
        if (FParse::Param(FCommandLine::Get(),TEXT("DrivStreetShots")))
        {
            static constexpr double Marks[]={2.55,3.15,4.,8.8,9.3,9.7,10.2,10.8,19.,26.};
            if (StreetFrame<UE_ARRAY_COUNT(Marks) && StreetElapsed>=Marks[StreetFrame])
            {
                FScreenshotRequest::RequestScreenshot(
                    FString::Printf(TEXT("DRIV-Street-%02d.png"),StreetFrame),true,false);
                ++StreetFrame;
            }
            if (StreetElapsed>27.)
            {
                UE_LOG(LogTemp,Display,TEXT("DRIV STREET end active=%.2f s, distance=%.1f m"),Seconds,Distance);
                FPlatformMisc::RequestExit(false);
                return;
            }
            DeltaTime=1.f/30.f;
            StreetElapsed+=DeltaTime;
        }
    }
    if (DrivManualWatts()<0) ReadDevice();
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        const auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
        using EDock=FDrivDock::EAction;
        if (Dock.bExiting) return;
        const bool Escape=Pressed(EKeys::Escape);
        EDock Action=DrivWindow::PollDock(PC,*this,Escape);
#if WITH_EDITOR
        // Isolated regression: no trainer, no regular app launch or live control.
        const bool Offline=Session.bReady && !bSensorOnly && !bLive && !Session.bCheck &&
            !Session.bStreetDemo && DrivManualWatts()==347;
        const bool Headless=Offline && FParse::Param(FCommandLine::Get(),TEXT("nullrhi"));
        const bool PauseShots=Offline && FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
            FParse::Param(FCommandLine::Get(),TEXT("DrivPauseShots"));
        const bool VerifyPause=(Headless || PauseShots) && FParse::Param(FCommandLine::Get(),TEXT("DrivPauseCheck"));
        const bool VerifyDock=Headless && !VerifyPause && FParse::Param(FCommandLine::Get(),TEXT("DrivDockCheck"));
        if (VerifyPause)
        {
            #include "DrivPauseCheck.inl"
        }
        if (VerifyDock)
        {
            #include "DrivDockCheck.inl"
        }
#endif
        const bool SwitchRoute=Action==EDock::Switch;
        if (SwitchRoute || Action==EDock::Finish ||
            (Session.IsOpen() && bPausedRide && Escape && Action!=EDock::Cancel))
        {
            // Stop the trainer before any disk I/O, even during a running climb.
            bPausedRide=true;
            LastSent=-100.;
            if (Socket) ReadDevice();
            UpdateForest();
            const bool Saved=Session.SaveTotals(true);
            if (!Saved || (SwitchRoute && !Session.Write(TEXT(".switch"),TEXT("routes\n"))))
            {
                Dock.bFailed=true;
                Dock.bShown=true;
                UE_LOG(LogTemp,Warning,TEXT("DRIV: Could not finish session, keeping ride paused."));
                return;
            }
            Dock.bExiting=true;
#if WITH_EDITOR
            if (VerifyDock && SwitchRoute) UE_LOG(LogTemp,Display,TEXT("DRIV DOCK PASS"));
            if (VerifyPause && Action==EDock::Finish) UE_LOG(LogTemp,Display,TEXT("DRIV PAUSE PASS"));
#endif
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(!Session.IsOpen() && !IsPhotoTour() && bPausedRide && HandleMenus(PC)) { Pose(); UpdateForest(); return; }
        if (IsPhotoTour() || ((!Island || !Island->Open) && bPausedRide && !bLive && !bDropped && Pressed(EKeys::B)))
        {
            UpdatePhotos(DeltaTime,Pressed(EKeys::B));
            UpdateForest();
            return;
        }
        if ((DrivWindow::Click(PC,*this) || Pressed(EKeys::SpaceBar)) && !bDropped && !bFinished && (!bSensorOnly || bLive))
        {
            Dock.Pending=EDock::None;
            Dock.bFailed=false;
            bPausedRide = !bPausedRide;
            if (!bPausedRide && Session.IsOpen() && !Session.bCheck)
                Session.Progress.Start(Metres);
            if(RouteId==FtpHill::Id && bPausedRide && Ftp.Elapsed>0. && !Ftp.bComplete) Ftp.bValid=false;
            LastSent = -100.;
            if (DrivManualWatts()<0) ReadDevice();
        }
        if (Pressed(EKeys::F12)) FScreenshotRequest::RequestScreenshot(false);
        if (Pressed(EKeys::P) && !bPausedRide)
        {
            Traffic.ToggleStop(*this);
            LastSent=-100.;
            if(RouteId==FtpHill::Id && Ftp.Elapsed>0. && !Ftp.bComplete) Ftp.bValid=false;
        }
        if (Island)IslandInput(PC);
        if (Pressed(EKeys::C)) CameraMode=(CameraMode+1)%3;
        if (Pressed(EKeys::H)) bHideHUD=!bHideHUD;
#if __has_include("DrivHub.h")
        if(Pressed(EKeys::F8))DrivHub::AudioChange(true);
        if(Pressed(EKeys::M))DrivHub::AudioChange(false);
        bMuted=DrivHub::AllMuted();
#else
        if (Pressed(EKeys::M)) bMuted=!bMuted;
#endif
        if (Pressed(EKeys::V)) PanelMode=(PanelMode+1)%3;
        if (bPausedRide)
        {
            if (Pressed(EKeys::Left)) Mass=FMath::Max(35.,Mass-1.);
            if (Pressed(EKeys::Right)) Mass=FMath::Min(200.,Mass+1.);
            if (Pressed(EKeys::D) && RouteId!=FtpHill::Id) Difficulty = Difficulty>.99 ? .5 : (Difficulty<.6 ? .75 : 1.);
            if (Pressed(EKeys::R)) ResetRide(0.);
        }
        // Use edge-triggered game input, not key repeats. The bridge owns
        // the gear, which may also be changed using handlebar buttons.
        if (bSensorOnly && bLive && !bDropped && Session.ControlsGrade())
        {
            const bool bHarder=Pressed(EKeys::Up) || (Action==EDock::Harder && DrivWindow::CanShift(*this) && Session.TrainerGear<24);
            const bool bEasier=Pressed(EKeys::Down) || (Action==EDock::Easier && DrivWindow::CanShift(*this) && Session.TrainerGear>1);
            if (bHarder!=bEasier) ReadDevice(bHarder?1:-1);
        }
        if (!bLive && !bDropped && !bSensorOnly)
        {
            if (Pressed(EKeys::Up) || Action==EDock::Harder) DemoWatts=FMath::Min(1800.,DemoWatts+10.);
            if (Pressed(EKeys::Down) || Action==EDock::Easier) DemoWatts=FMath::Max(0.,DemoWatts-10.);
            if(!Island || !Island->Open)
            {
            if (Pressed(EKeys::T)) ResetRide((Path.Num()-1)*2.-300.);
            if(RouteId)
            {
                if(Pressed(EKeys::J)) ResetRide(CourseLength()*.80);
                const FKey Stops[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
                for(int32 I=0;I<6;++I) if(Pressed(Stops[I]))
                    ResetRide(RouteId==FtpHill::Id?FtpHill::DemoStops[I]:CourseLength()*(I+1)/7.);
            }
            else
            {
            if (Pressed(EKeys::J)) ResetRide(2520.);
            if (Pressed(EKeys::One)) ResetRide(740.);
            if (Pressed(EKeys::Two)) ResetRide(1310.);
            if (Pressed(EKeys::Three)) ResetRide(2150.);
            if (Pressed(EKeys::Four)) ResetRide(2890.);
            if (Pressed(EKeys::Five)) ResetRide(4670.);
            if (Pressed(EKeys::Six)) ResetRide(5006.);
            }
            }
            Power=DemoWatts;
        }
    }
    UpdateForest();
    Traffic.Tick(*this,DeltaTime);
    if (!bPausedRide && !Traffic.Stopped())
    {
        double Left = FMath::Clamp(double(DeltaTime),0.,2.);
        while (!bPausedRide && Left>1.e-8)
        {
            const double Dt = FMath::Min(Left,1./60.);
            MoveRide(Dt);
            Left -= Dt;
        }
        Animate(false);
    }
    Pose();
}
