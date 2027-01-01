#include "DrivGameMode.h"
#include "DrivHeadlamp.inl"
#include "U2Coach.h"
#include "DrivManual.h"
#include "DrivWindow.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ProceduralMeshComponent.h"
#endif
#include <cmath>

void ADrivPawn::ResetRide(double Start)
{
    Traffic.Reset(*this);
    Session.BeginLeg();
    if (!(Start >= 0. && Start <= Circuit())) Start = 0.;
    // A jump is a discontinuity even if we are paused. Do not reproject
    // the last view from another part of the climb onto the new location.
    const bool bJump=bReturning || Metres!=Start;
    bPausedRide = true;
    bReturning = false;
    Metres = Start;
    ClimbTimer = FDrivSegment{};
    PhotoIndex = -1;
    if (!bLive) Rpm=0.;
    if (DrivManualWatts()>=0) DemoWatts=DrivManualWatts();
    if (!bLive) Power = bDropped ? 0. : DemoWatts;
    if (DrivManualWatts()>=0)
    {
        UE_LOG(LogTemp,Display,TEXT("DRIV INPUT manual %d W"),int32(Power));
    }
    Seconds = Distance = Work = Speed = Climbing = NPower = HeartSum = HeartSeconds = 0.;
    Drive=FDrivCadence{};
    GroupCycle.Reset(0.,0.);
    PackTravel.Reset();
    Effort=FDrivEffort{};
    Rise = LoadBlend = Support = 0.;
    Phase = WindowSum = FourthSum = SampleTime = SampleJoules = 0.;
    Lap = 1;
    WindowCount = 0;
    SampleCount = 0;
    Samples.Init(0.,30);
    UpdateGrade();
    Animate(false);
    Pose();
    if (bJump)
    {
        if (APlayerController* PC=Cast<APlayerController>(GetController()))
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
}

void ADrivPawn::UpdateGrade()
{
    const double A = FMath::Max(0., Metres-9.);
    const double B = FMath::Min((Path.Num()-1)*2., Metres+9.);
    // Centimetres of rise per metre is the numerical grade in percent.
    Grade = (At(B).Z - At(A).Z) / (B-A) * (bReturning ? -1. : 1.);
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
    auto& Workout2=U2::Coach();
    const bool Training2=!bShowcase && Session.IsOpen() && Session.bReady && !Session.bCheck && !Session.bStreetDemo;
    if(Training2){
        Workout2.Target();
        if(!bSensorOnly && !bDropped && !bLive && U2Trainer::Get().Erg)Power=DemoWatts=U2Trainer::Get().Target;
        if(Workout2.Active() && !Workout2.Begun){
            Workout2.Begun=true;U3TrainingCue(false);
        }
    }

    const double Slope = Grade*.01, M = Mass+Session.Bike.Kg;
    const double Relief=.605*.34*(1.-Session.Bike.AeroPct*.01)*Speed*Speed*GroupRide.Draft;
    const double Resistance = Session.Bike.Resistance(M,Slope,Speed,Session.bGravel)-Relief;
    // A fixed minimum speed in P/v can pin the bike on a steep slope.
    // At walking pace solve for the end speed implicitly instead:
    // vNext * (vNext - vFree) = dt * wheelPower / effectiveMass.
    // This stays finite at rest and still allows a complete stop at zero watts.
    double DriveSpeed=Speed;
    if (Power>0. && Speed<1.25 && Dt>0.)
    {
        const double FreeSpeed=Speed-Dt*Resistance/(M+1.6);
        const double Gain=Dt*.972*Power/(M+1.6);
        DriveSpeed=.5*(FreeSpeed+std::sqrt(FreeSpeed*FreeSpeed+4.*Gain));
    }
    const double Thrust=DriveSpeed>0. ? .972*Power/DriveSpeed : 0.;
    double Acceleration=(Thrust-Resistance)/(M+1.6);
    // Look down the actual riding lane before a bend. Brake progressively
    // rather than snapping the rider to a new speed at the apex.
    const double Dir = bReturning ? -1. : 1.;
    const double LaneScale = FMath::Clamp((LaneAt(Metres+1.)-LaneAt(Metres-1.)).Size()*.005,.70,1.30);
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
    GroupRide.Pace(*this,Dt);
    const double End = (Path.Num()-1)*2.;
    const double Old = Metres;
    Metres = FMath::Clamp(Metres + Dir*Speed*Dt/LaneScale, 0., End);
    Distance += FMath::Abs(Metres-Old)*LaneScale;
    Climbing += FMath::Max(0.,(At(Metres).Z-At(Old).Z)*.01);
    if (!bReturning && !bShowcase) ClimbTimer.Advance(Old, Metres, Dt, Power);
    Seconds += Dt;
    Session.Stream.Observe(bLive,Rpm,Bpm,Speed,At(Metres).Z*.01,Grade,Mass);
    bool NextStep2=false;
    if(Training2){
        NextStep2=Workout2.Tick(Dt,FMath::Abs(Metres-Old)*LaneScale,Old,Metres>=End?0.:Metres,bReturning,Metres>=End,
            Power,Session.Stream.Bpm,Session.Stream.Rpm);
        Workout2.Stamp(Session.Stream);
    }
    Session.Advance(Old,Metres,End,Dt,LaneScale,(At(Metres).Z-At(Old).Z)*.01,
        Power,bReturning,ClimbTimer.bFinished?ClimbTimer.Elapsed:0.);
    if(NextStep2){
        const bool Signal2=Workout2.Step().Kind==1;
        Workout2.Advance(Session.Stream,Metres,false);
        Session.Ghost.SaveNow=true;
        U3TrainingCue(Signal2 || !Workout2.Active());
        LastSent=-100.;
    }
    if (!bShowcase) RecordPower(Dt);
    if (!bLive && !bShowcase) Rpm = FDrivCadence::DemoCadence(Speed,Power,Grade);
    // Style 0 responds to the simulated or measured effort. Ease into a
    // loaded climb and settle back onto the saddle on a real freewheel.
    const bool Active=Power>35. && Rpm>20.;
    const bool WantsStand=Power>=520. || (Grade>=7. && Rpm<68. && Power>210.) ||
        (Grade>=9. && Power>=335.) ||
        (Rise>.5 && (Power>=480. || (Grade>=8. && Power>=295.)));
    Effort.Step(Dt,Active,Style,WantsStand);
    Rise=Effort.Stance(0);
    Phase=Drive.AdvanceBy(Dt,Rpm,Speed,Phase,Curvature(Metres+Dir*FMath::Clamp(.82*Speed,3.,11.)));
    GroupCycle.Step(Dt,Rpm,Speed);
    LoadBlend=FDrivEffort::Load(LoadBlend,Dt,Drive.Rpm,Power);
    Effort.Body.FitRide(Mass,Grade,HeroBuffers.Style.Bike);
    Effort.Body.Step(Dt,Speed,Drive.Rpm,Power,Curvature(Metres),
        Curvature(Metres+Dir*FMath::Clamp(.82*Speed,3.,11.)));
    if (Active) Support+=Dt;

    if (Metres>=End)
    {
        ++Lap;
        const double Carry=FMath::Max(0.,Old+Speed*Dt/LaneScale-End);
        Session.NextLap(Carry,LaneScale,(At(Carry).Z-At(0.).Z)*.01);
        Metres=Carry;
        Distance+=Carry*LaneScale;
        Climbing+=FMath::Max(0.,(At(Carry).Z-At(0.).Z)*.01);
        ClimbTimer=FDrivSegment{};
        UE_LOG(LogTemp,Display,TEXT("DRIV: New lap %d, travelled %.1f m, climbed %.1f m."),Lap,Distance,Climbing);
    }
    UpdateGrade();
}

void ADrivPawn::UpdatePhotos(float Delta, bool bToggle)
{
    // Demo only. Let exposure and temporal antialiasing settle after each cut.
    static constexpr double Marks[] = {38.,180.,580.,1100.,1690.,2050.,2670.,3250.,3960.,4800.,5500.,6500.,7400.};
    constexpr int32 Count = UE_ARRAY_COUNT(Marks);
    const int32 PreviousIndex=PhotoIndex;
    if (bLive || bDropped)
    {
        if (!IsPhotoTour()) return;
        bToggle=true;
    }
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
        // Negative time is a pending shot. Freeze it while the engine
        // owns the request, even when capture takes more than a second.
        const bool Pending=FScreenshotRequest::IsScreenshotRequested();
        if (!Pending || PhotoTimer>=0.) PhotoTimer+=FMath::Min(Delta,.1f);
        if (!bToggle && PhotoTimer>=2.4 && !Pending)
        {
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("DRIV-%dm-"),int32(Metres)),false,true);
            PhotoTimer = -1.;
        }
        if (PhotoTimer<0. && PhotoTimer>-.65 && !Pending)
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
    if (PhotoIndex!=PreviousIndex)
    {
        // Refresh the wheel, fork and gloves at each new curvature, and
        // restore the paused pose on exit. Keep the crank phase frozen.
        Animate(false);
        if (APlayerController* PC=Cast<APlayerController>(GetController()))
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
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
            if (Session.bCheck && Session.Frames==3 && FParse::Param(FCommandLine::Get(),TEXT("DrivCareerCheck")))
            {
                #include "DrivCareerCheck.inl"
            }
            Session.Frame(bPausedRide);
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("DrivLapTest")))
    {
        bPausedRide=false;
        Power=300.;
        for(int32 K=0;K<126000 && Lap==1;++K) MoveRide(1./60.);
        if (Lap!=2 || Distance<6000. || !FMath::IsFinite(Distance))
        {
            UE_LOG(LogTemp,Error,TEXT("DRIV: Lap check failed"));
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("DRIV: Lap check passed at 300 W in %.1f s"),Seconds);
        }
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bShowcase)
    {
        APlayerController* PC=Cast<APlayerController>(GetController());
        if (PC && PC->WasInputKeyJustPressed(EKeys::Escape))
        {
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (CaptureLimit>0 || bBench)
        {
#if WITH_EDITOR
            if (CaptureN==0 && !BenchFrames && FAssetCompilingManager::Get().GetNumRemainingAssets()>0) return;
#endif
            if (FScreenshotRequest::IsScreenshotRequested()) return;
            if (CaptureLimit>0 && CaptureN>=CaptureLimit)
            {
                UE_LOG(LogTemp,Display,TEXT("DRIV: Clip complete. %d frames at %d fps."),CaptureN,CaptureHz);
                FPlatformMisc::RequestExit(false);
                return;
            }
            if (bBench && CaptureWarm<=0)
            {
                const double Now=FPlatformTime::Seconds();
                if (!BenchFrames) BenchTime=Now;
                else BenchSamples.Add(DeltaTime);
                ++BenchFrames;
                if (Now-BenchTime>=22. && BenchSamples.Num())
                {
                    BenchSamples.Sort();
                    UE_LOG(LogTemp,Display,TEXT("DRIV: Benchmark %d frames, %.2f s, %.1f FPS, median %.2f ms, p95 %.2f ms"),BenchFrames-1,Now-BenchTime,(BenchFrames-1)/(Now-BenchTime),1000.*BenchSamples[BenchSamples.Num()/2],1000.*BenchSamples[BenchSamples.Num()*95/100]);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
            }
        }
        if (bQuickShots && CaptureWarm==12)
        {
            Showcase.Index=CaptureN%DrivShowcase::Count;
            Showcase.Starting=true;
            Showcase.Elapsed=0.;
        }
        if(!bQuickShots && CaptureWarm==0 && CaptureN%60==0 && FParse::Param(FCommandLine::Get(),TEXT("OsloReel")))
        {
            constexpr int32 Cuts[]={8,1,9,2,11,4,5,6,7,0};
            Showcase.Index=Cuts[(CaptureN/60)%10];
            Showcase.Starting=true;
            Showcase.Elapsed=0.;
        }
        Showcase.Advance(CaptureLimit>0 ? 1./CaptureHz : FMath::Clamp(double(DeltaTime),0.,.1),
            [this,PC](const DrivShowcase::Shot& Clip)
            {
                // Reset temporal history across hard cuts, including the loop.
                if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
                Metres=Clip.Station;
                Speed=Clip.Speed;
                bReturning=false;
                bSideShot=Clip.SideCamera;
                Seconds=23.;
                Distance=9.;
                Phase=.615;
                Drive=FDrivCadence{};
                Drive.Rpm=Clip.Rpm;
                GroupCycle.Reset(Phase,Clip.Rpm);
                PackTravel.Reset();
                Support=0.;
                Rpm=Clip.Rpm;
                Power=Clip.Watts;
                LoadBlend=1.;
                Effort=FDrivEffort{};
                Rise=0.;
                CameraMode=0;
                bSideShot=false;
                Style=CameraMode==3 ? 2 : 0;
                if (FParse::Param(FCommandLine::Get(),TEXT("DrivTrailer")))
                    bHideHUD=Showcase.Index!=0 && Showcase.Index!=4;
                UpdateGrade();
            },
            [this](double Dt,double Cadence,double Watts)
            {
                Rpm=Cadence;
                Power=Watts;
                MoveRide(Dt);
            });
        Animate(false);
        Pose();
        if (CaptureWarm>0)
        {
            --CaptureWarm;
            if (!CaptureWarm && CaptureLimit>0 && !bQuickShots) Showcase=DrivShowcase::Timeline{};
        }
        else if (CaptureLimit>0)
        {
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("DRIV-Clip-%04d.png"),CaptureN),false,false);
            ++CaptureN;
            if (bQuickShots) CaptureWarm=12;
        }
        UpdateForest();
        return;
    }
    if (bBatchPhotos)
    {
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
    GroupRide.Update(*this,DeltaTime,(Path.Num()-1)*2.);
    // Isolated loopback test never receives the standard trainer stream.
    if (bSensorCheck)
    {
        if (SensorPhase==0 && bPausedRide && bLive && Power==318. && Rpm==91. && Bpm==142.)
        {
            UE_LOG(LogTemp,Display,TEXT("DRIV: Test data received in pause, 318 W 91 rpm 142 bpm."));
            bPausedRide=false;
            SensorPhase=1;
        }
        else if (SensorPhase==1 && bLive && Distance>.45 && Speed>0.)
        {
            UE_LOG(LogTemp,Display,TEXT("DRIV: Test movement confirmed, %.2f m."),Distance);
            SensorPhase=2;
        }
        else if (SensorPhase==2 && bDropped && bPausedRide && !bLive && Speed==0. && Power==0.)
        {
            UE_LOG(LogTemp,Display,TEXT("DRIV: Test dropout paused."));
            SensorPhase=3;
        }
        else if (SensorPhase==3 && bLive && bPausedRide && Power==227. && Rpm==87.)
        {
            UE_LOG(LogTemp,Display,TEXT("DRIV: Sensor check PASS. Reconnected in pause."));
            FPlatformMisc::RequestExit(false);
        }
        if (FPlatformTime::Seconds()-SensorCheckStart>75.)
        {
            UE_LOG(LogTemp,Error,TEXT("DRIV: Sensor check timeout. Phase %d."),SensorPhase);
            FPlatformMisc::RequestExit(false);
        }
    }
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        const FString TestKey=DrivHub::CityKey();
        const auto Pressed=[PC,&TestKey](const FKey& Key){return PC->WasInputKeyJustPressed(Key) || (!TestKey.IsEmpty() && Key.ToString()==TestKey);};
        #include "U2Input.inl"
        using EDock=FDrivDock::EAction;
        if (Dock.bExiting) return;
        const bool Escape=Pressed(EKeys::Escape) || Back2;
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
        if(Confirm2 && Dock.Asking()){Action=Dock.Pending;Dock.Pending=EDock::None;}
        const bool SwitchRoute=Action==EDock::Switch;
        if(Escape && Action!=EDock::Cancel && Session.IsOpen()){
            bPausedRide=true;
            LastSent=-100.;
            if(Socket)ReadDevice();
            Dock.Pending=EDock::Finish;
            Dock.bShown=true;
            Dock.AskedAt=FPlatformTime::Seconds();
        }
        if(Pressed(EKeys::F6) && bPausedRide && bSensorOnly && Session.bReady && !Dock.Asking()){
            Session.ReconnectAt=FPlatformTime::Seconds();
            Session.ReconnectText=TEXT("Søker etter rulla …");
            Session.Write(TEXT(".reconnect"),TEXT("retry"));
        }
        if((Pressed(EKeys::F7) || Repeat2) && !Dock.Asking()){
            Session.Ghost.Mode=(Session.Ghost.Mode+1)%6;
            MakePacer();
            Session.Ghost.Compare(FMath::Max(0.,Metres-Session.Ghost.Start));
        }
        if (SwitchRoute || Action==EDock::Finish)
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
        if (IsPhotoTour() || (!GroupRide.Active() && bPausedRide && !bLive && !bDropped && Pressed(EKeys::B)))
        {
            UpdatePhotos(DeltaTime,Pressed(EKeys::B));
            UpdateForest();
            return;
        }
        const bool Toggle=Pause2 || DrivWindow::Click(PC,*this) || Pressed(EKeys::SpaceBar);
        // Require a positive server start, a loaded world and fresh power.
        // A rider who pauses or loses the trainer must still resume explicitly.
        const bool AutoStart=GroupRide.Waiting() && GroupRide.SecondsLeft==0 &&
            (!Session.IsOpen() || Session.bReady) && !Dock.Asking() && !Dock.bFailed;
        if ((AutoStart || (!GroupRide.Waiting() && Toggle)) && !bDropped && (!bSensorOnly || bLive))
        {
            Dock.Pending=EDock::None;
            Dock.bFailed=false;
            if (AutoStart)
            {
                if(!GroupRide.Place(*this,(Path.Num()-1)*2.)){
                    Dock.bFailed=Dock.bShown=true; return;
                }
                UpdateGrade();
                GroupRide.bStarted=true;
                UE_LOG(LogTemp,Display,TEXT("DRIV GROUP: Start at %.2f m with %d online."),Metres,GroupRide.Online);
            }
            bPausedRide = !bPausedRide;
            if (!bPausedRide && Session.IsOpen() && !Session.bCheck)
                Session.Progress.Start(Metres);
            LastSent = -100.;
            if (DrivManualWatts()<0) ReadDevice();
        }
        if (Pressed(EKeys::F12)) FScreenshotRequest::RequestScreenshot(false);
        if ((Pressed(EKeys::P) || Stop2) && !bPausedRide)
        {
            Traffic.ToggleStop(*this);
            LastSent=-100.;
        }
        if (Pressed(EKeys::C) || Cam2)
        {
            CameraMode=(CameraMode+1)%4;
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        if (Pressed(EKeys::S)) Style=(Style+1)%3;
        if (Pressed(EKeys::H)) bHideHUD=!bHideHUD;
#if __has_include("DrivHub.h")
        if(Pressed(EKeys::F8))DrivHub::AudioChange(true);
        if(Pressed(EKeys::M))DrivHub::AudioChange(false);
        bMuted=DrivHub::AllMuted();
#else
        if (Pressed(EKeys::M)) bMuted=!bMuted;
#endif
        if (Pressed(EKeys::V)){
            if(Session.Ghost.ShowResult())Session.Ghost.ResultUntil=0.;
            else PanelMode=(PanelMode+1)%3;
        }

        if(Pressed(EKeys::L)) bHeadlamp=!bHeadlamp;
        // The replay driver sends a chord as one key name.
        const bool ReplayZoom=TestKey==TEXT("Shift+Tab");
        if(Pressed(EKeys::Tab) || ReplayZoom){
            const bool ZoomMap=ReplayZoom || PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
            int32& MapMode=StreetMapMode;
            MapMode=ZoomMap?(MapMode==2?1:2):(MapMode?0:1);
        }
        if (bPausedRide)
        {
            if (Pressed(EKeys::Left)) Mass=FMath::Max(35.,Mass-1.);
            if (Pressed(EKeys::Right)) Mass=FMath::Min(200.,Mass+1.);
            if (Pressed(EKeys::D)) Difficulty = Difficulty>.99 ? .5 : (Difficulty<.6 ? .75 : 1.);
            if (!GroupRide.Active() && Pressed(EKeys::R)) ResetRide(0.);
        }
        // Use edge-triggered game input, not key repeats. The bridge owns
        // the gear, which may also be changed using handlebar buttons.
        const bool Harder2=Plus2 || Pressed(EKeys::Up);
        const bool Easier2=Minus2 || Pressed(EKeys::Down);
        if (Control2.Erg && !Dock.Asking()){
            const int32 Sign2=int32(Harder2 || Action==EDock::Harder)-int32(Easier2 || Action==EDock::Easier);
            if(Sign2 && !bDropped){Ride2.Shift(Sign2*Control2.Step);LastSent=-100.;Session.Ghost.SaveNow=true;}
        }
        if (!Control2.Erg && bSensorOnly && bLive && !bDropped && Session.ControlsGrade())
        {
            const bool bHarder=Harder2 || (Action==EDock::Harder && DrivWindow::CanShift(*this) && Session.TrainerGear<24);
            const bool bEasier=Easier2 || (Action==EDock::Easier && DrivWindow::CanShift(*this) && Session.TrainerGear>1);
            if (bHarder!=bEasier) ReadDevice(bHarder?1:-1);
        }
        if (!bLive && !bDropped && !bSensorOnly)
        {
            if(Control2.Erg)DemoWatts=Control2.Target;
            else if (Harder2 || Action==EDock::Harder) DemoWatts=FMath::Min(1800.,DemoWatts+10.);
            if (!Control2.Erg && (Easier2 || Action==EDock::Easier)) DemoWatts=FMath::Max(0.,DemoWatts-10.);
            if (!GroupRide.Active() && Pressed(EKeys::T)) ResetRide((Path.Num()-1)*2.-300.);
            if (!GroupRide.Active() && Pressed(EKeys::J)) ResetRide(FDrivSegment::StartGate-45.);
            if (!GroupRide.Active() && Pressed(EKeys::One)) ResetRide(24.);
            if (!GroupRide.Active() && Pressed(EKeys::Two)) ResetRide(780.);
            if (!GroupRide.Active() && Pressed(EKeys::Three)) ResetRide(2170.);
            if (!GroupRide.Active() && Pressed(EKeys::Four)) ResetRide(3070.);
            if (!GroupRide.Active() && Pressed(EKeys::Five)) ResetRide(4850.);
            if (!GroupRide.Active() && Pressed(EKeys::Six)) ResetRide(5970.);
            Power=DemoWatts;
        }
    }
    UpdateForest();
    Traffic.Tick(*this,DeltaTime);
    TrainingFrame();
    if (!bPausedRide && !Traffic.Stopped())
    {
        double Left = FMath::Clamp(double(DeltaTime),0.,2.);
        while (Left>1.e-8)
        {
            const double Dt = U2::Coach().Slice(FMath::Min(Left,1./60.));
            MoveRide(Dt);
            Left -= Dt;
        }
        Animate(false);
    }
    Pose();
#if WITH_EDITOR
    // For a test launcher only. No trainer, no preview or regular profile.
    if (GroupRide.Active() && Session.bReady && !bSensorOnly && DrivManualWatts()==347 &&
        FParse::Param(FCommandLine::Get(),TEXT("DrivGroupCheck")))
    {
        if (StreetElapsed==0.) StreetElapsed=FPlatformTime::Seconds();
        const double Since=FPlatformTime::Seconds()-StreetElapsed;
        if (Since>45. || (GroupRide.Waiting() && (!bPausedRide || Distance>0.)))
        {
            UE_LOG(LogTemp,Error,TEXT("DRIV GROUP: gate or timeout failure"));
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        else if (GroupRide.bStarted && Distance>3. && Pacers[0]->IsVisible() &&
            GroupRide.Peers[0].Present() && !Pacers[0]->GetComponentLocation().ContainsNaN())
        {
            if (!StreetFrame && FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
            {
                FScreenshotRequest::RequestScreenshot(Session.File+TEXT(".png"),true,false);
                ++StreetFrame;
            }
            else if (!FScreenshotRequest::IsScreenshotRequested())
            {
                UE_LOG(LogTemp,Display,TEXT("DRIV GROUP PASS: peer visible, %.2f m, %.2f s."),Distance,Seconds);
                FPlatformMisc::RequestExit(false);
            }
        }
    }
#endif
}
