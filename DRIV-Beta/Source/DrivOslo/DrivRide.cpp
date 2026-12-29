#include "DrivGameMode.h"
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
    if (!(Start >= 0. && Start <= RouteLength())) Start = 0.;
    // A jump is a discontinuity even if we are paused. Do not reproject
    // the last view from another part of the climb onto the new location.
    const bool bJump=bReturning || Metres!=Start;
    bPausedRide = true;
    bReturning = false;
    Metres = Start;
    LastLapTime=BestLapTime=LapStartTime=0.;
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
    if (bTrack) { Grade=0.; return; }
    const double A = FMath::Max(0., Metres-9.);
    const double B = FMath::Min((Path.Num()-1)*2., Metres+9.);
    // Centimetres of rise per metre is the numerical grade in percent.
    double Run=B-A;
    if(bReturning && (IsTryvann() || bValley))
        Run+=(FDrivValley::DescentScale-1.)*FMath::Max(0.,B-FMath::Max(A,RouteLength()-FDrivValley::SummitLength));
    Grade = (At(B).Z - At(A).Z) / Run * (bReturning ? -1. : 1.);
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
    const double Slope = Grade*.01, M = Mass+Session.Bike.Kg;
    const double Resistance = Session.Bike.Resistance(M,Slope,Speed,OnGravel());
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
    const bool Tower=(IsTryvann() || bValley) && Metres>=RouteLength()-FDrivValley::SummitLength;
    const double LaneScale = bTrack ? 1. : FMath::Clamp((LaneAt(Metres+1.)-LaneAt(Metres-1.)).Size()*.005,.70,Tower?1.55:1.30);
    if (!bTrack && Speed>4.)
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
    const double End = (Path.Num()-1)*2.;
    const double Old = Metres;
    const double Stop=bReturning && bValley ? Valley.Return : 0.;
    Metres = FMath::Clamp(Metres + Dir*Speed*Dt/LaneScale, Stop, End);
    const bool Cross=bTrack && Metres>=End;
    const double Carry=Cross ? FMath::Max(0.,Speed*Dt-(End-Old)) : 0.;
    const double Tail=Cross && Speed>0. ? FMath::Min(Dt,Carry/Speed) : 0.;
    Distance += FMath::Abs(Metres-Old)*LaneScale+Carry;
    Climbing += FMath::Max(0.,(At(Metres).Z-At(Old).Z)*.01);
    if (!bReturning && !bShowcase && (IsTryvann() || bValley))
        ClimbTimer.Advance(Old-Valley.Climb,Metres-Valley.Climb,Dt,Power);
    Seconds += Dt;
    Session.Stream.Observe(bLive,Rpm,Bpm,Speed,At(Metres).Z*.01,Grade,Mass);
    Session.Advance(Old,Metres,End,Dt-Tail,LaneScale,(At(Metres).Z-At(Old).Z)*.01,
        Power,bReturning,!bValley && ClimbTimer.bFinished?ClimbTimer.Elapsed:0.,!IsTryvann());
    if (Cross)
    {
        // Split the frame at the timing line. Carry distance, energy and time
        // into the next split without touching velocity, camera or crank phase.
        LastLapTime=Seconds-Tail-LapStartTime;
        LapStartTime=Seconds-Tail;
        if (BestLapTime<=0. || LastLapTime<BestLapTime) BestLapTime=LastLapTime;
        ++Lap;
        Session.NextLap();
        Metres=Carry;
        if (Tail>0.) Session.Advance(0.,Metres,End,Tail,1.,0.,Power,false,0.,true);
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
    Phase=Drive.AdvanceBy(Dt,Rpm,Speed,Phase);
    GroupCycle.Step(Dt,Rpm,Speed);
    LoadBlend=FDrivEffort::Load(LoadBlend,Dt,Drive.Rpm,Power);
    Effort.Body.Step(Dt,Speed,Drive.Rpm,Power,Curvature(Metres),
        Curvature(Metres+Dir*FMath::Clamp(.82*Speed,3.,11.)));
    if (Active) Support+=Dt;

    if (bValley && bReturning && Metres<=Stop)
    {
        // Stop at the junction. Keep the earned finish and leave the
        // standard ride summary / save controls available to the rider.
        Speed=0.;
        bPausedRide=true;
        Session.SaveTotals();
    }
    else if (!bTrack && ((!bReturning && Metres>=End) || (bReturning && Metres<=0.)))
    {
        if (bLyse || bKopparen || bValley) { LastLapTime=Seconds-LapStartTime; LapStartTime=Seconds; }
        if (bReturning) { ++Lap; Session.NextLap(); ClimbTimer=FDrivSegment{}; }
        bReturning = !bReturning;
        PackTravel.Reset();
        if (!Tower)
        {
            if (APlayerController* PC=Cast<APlayerController>(GetController()))
                if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
            Speed = FMath::Min(Speed, 2.5);
        }
    }
    UpdateGrade();
}

void ADrivPawn::UpdatePhotos(float Delta, bool bToggle)
{
    // Demo only. Let exposure and temporal antialiasing settle after each cut.
    static constexpr double OsloMarks[] = {755.,1334.,2196.,2310.,2590.,2910.,3070.,4730.,4862.,5060.,5590.,5940.};
    static constexpr double KopparenMarks[]={16.,126.,200.,486.,1460.,4360.,4660.,5950.,6650.,7550.,8320.,9548.};
    static_assert(UE_ARRAY_COUNT(OsloMarks)==UE_ARRAY_COUNT(KopparenMarks));
    const double ValleyMarks[]={24.,1020.,Valley.Skanse*.53,Valley.Skanse-26.,Valley.Camp-96.,
        Valley.Foot+110.,Valley.Top-38.,Valley.Return+220.,Valley.Climb+18.,Valley.Climb+2600.,
        Valley.Climb+5080.,Valley.Climb+5940.};
    const double* Marks=bValley ? ValleyMarks : bKopparen ? KopparenMarks : OsloMarks;
    constexpr int32 Count = UE_ARRAY_COUNT(OsloMarks);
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
            // The off-screen launcher test may also capture the first playable
            // view. This never adds a frame to an ordinary startup.
            if (Session.bCheck && FParse::Param(FCommandLine::Get(),TEXT("DrivSessionShot")))
            {
                if (CaptureWarm>0)
                {
                    if (--CaptureWarm==0)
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
#if !UE_BUILD_SHIPPING
        // Film the real turnaround after crossing the full route finish. This preview
        // has no session, sensor input or reward writes. Use actual road physics.
        if(CaptureLimit>0 && !bQuickShots && !Session.IsOpen() &&
           FParse::Param(FCommandLine::Get(),TEXT("DrivCelebrationPreview")))
        {
            if(Showcase.Starting && CaptureWarm>0)
            {
                Showcase.Starting=false;
                CameraMode=0;
                bGroup=false;
                Speed=3.36;
                Metres=(Path.Num()-1)*2.-Speed*CaptureWarm/CaptureHz+.2;
                UpdateGrade();
            }
            Rpm=87.;
            Power=DrivManualWatts()>=0?DrivManualWatts():350.;
            const double Dt=.5/CaptureHz;
            MoveRide(Dt);
            MoveRide(Dt);
            if(!CaptureWarm && !CaptureN)
                UE_LOG(LogTemp,Display,TEXT("DRIV: Offline finish capture %.2f m."),Metres);
        }
        else
#endif
        Showcase.Advance(CaptureLimit>0 ? 1./CaptureHz : FMath::Clamp(double(DeltaTime),0.,.1),
            [this,PC](const DrivShowcase::Shot& Clip)
            {
                // Reset temporal history across hard cuts, including the loop.
                if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
                Metres=Clip.Station;
                // Station-by-station art checks use the playable chase camera.
                const bool bSurvey=bQuickShots && FParse::Param(FCommandLine::Get(),TEXT("DrivSurvey"));
                if (bSurvey)
                {
                    const FString Key=FString::Printf(TEXT("DrivPoint%d="),CaptureN);
                    double Selected=Metres;
                    if(FParse::Value(FCommandLine::Get(),*Key,Selected))
                        Metres=FMath::Clamp(Selected,0.,(Path.Num()-1)*2.-1.);
                    UE_LOG(LogTemp,Display,TEXT("DRIV SURVEY frame=%d station=%.1f"),CaptureN,Metres);
                }
                if (!bSurvey && bTrack)
                {
                    static constexpr double Starts[]={0.,62.,111.,164.,224.};
                    Metres=Starts[Showcase.Index];
                }
                if (!bSurvey && bLyse)
                {
                    const double Stations[]={65.,2550.,4810.,7100.,RouteLength()*.74};
                    Metres=bReverse ? RouteLength()-Stations[Showcase.Index] : Stations[Showcase.Index];
                }
                if (!bSurvey && bValley)
                {
                    const double Stations[]={600.,Valley.Skanse*.6,Valley.Foot+210.,Valley.Climb+2580.,Valley.Climb+5450.};
                    Metres=Stations[Showcase.Index];
                }
                if (!bSurvey && bKopparen)
                {
                    const double Stations[]={24.,198.,Kopparen::GravelStart-6.,7560.,9520.};
                    Metres=Stations[Showcase.Index];
                }
                Speed=bTrack ? 13.5 : Clip.Speed;
                bReturning=!bSurvey && IsTryvann() && Clip.Downhill;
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
                CameraMode=!bSurvey && Showcase.Index==1?3:0;
                bSideShot=!bSurvey && Showcase.Index==2;
                Style=CameraMode==3 ? 2 : 0;
                bGroup=!bSurvey && IsTryvann() && (Showcase.Index==0 || Showcase.Index==3);
                if (FParse::Param(FCommandLine::Get(),TEXT("DrivTrailer")))
                    bHideHUD=Showcase.Index!=0 && Showcase.Index!=4;
                UpdateGrade();
            },
            [this](double Dt,double Cadence,double Watts)
            {
                Rpm=Cadence;
                Power=Watts;
                if(bQuickShots && DrivManualWatts()>=0 && FParse::Param(FCommandLine::Get(),TEXT("DrivHero"))) Power=DrivManualWatts();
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
        // Optional visual regression check in the same game as the socket
        // test. Capture one real HUD frame before changing each ride state.
        const bool bCheckHUD=FParse::Param(FCommandLine::Get(),TEXT("DrivCheckHUD"));
        if (bCheckHUD) { Dock.bShown=true; Dock.LastMove=FPlatformTime::Seconds(); }
        if (bCheckHUD && SensorPhase==0 && bLive && CaptureWarm>0)
        {
            if (--CaptureWarm==0)
                FScreenshotRequest::RequestScreenshot(TEXT("DRIV-Check-Paused.png"),false,false);
            return;
        }
        if (SensorPhase==0 && bPausedRide && bLive && Power==318. && Rpm==91. && Bpm==142.)
        {
            UE_LOG(LogTemp,Display,TEXT("DRIV: Test data received in pause, 318 W 91 rpm 142 bpm."));
            bPausedRide=false;
            SensorPhase=1;
        }
        else if (SensorPhase==1 && bLive && Distance>.45 && Speed>0.)
        {
            if (bCheckHUD) FScreenshotRequest::RequestScreenshot(TEXT("DRIV-Check-Moving.png"),false,false);
            UE_LOG(LogTemp,Display,TEXT("DRIV: Test movement confirmed, %.2f m."),Distance);
            SensorPhase=2;
        }
        else if (SensorPhase==2 && bDropped && bPausedRide && !bLive && Speed==0. && Power==0.)
        {
            if (bCheckHUD) FScreenshotRequest::RequestScreenshot(TEXT("DRIV-Check-Dropped.png"),false,false);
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
        if (IsPhotoTour() || (!bTrack && !GroupRide.Active() && bPausedRide && !bLive && !bDropped && Pressed(EKeys::B)))
        {
            UpdatePhotos(DeltaTime,Pressed(EKeys::B));
            UpdateForest();
            return;
        }
        const bool Toggle=DrivWindow::Click(PC,*this) || Pressed(EKeys::SpaceBar);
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
                GroupRide.bStarted=true;
                UE_LOG(LogTemp,Display,TEXT("DRIV GROUP: Start at %.2f m with %d online."),Metres,GroupRide.Online);
            }
            if (bValley && bReturning && Metres<=Valley.Return)
            {
                // The end of the cool-down is a stop, never an automatic second climb.
                bPausedRide=true;
            }
            else bPausedRide = !bPausedRide;
            if (!bPausedRide && Session.IsOpen() && !Session.bCheck)
                Session.Progress.Start(Metres);
            LastSent = -100.;
            if (DrivManualWatts()<0) ReadDevice();
        }
        if (Pressed(EKeys::F12)) FScreenshotRequest::RequestScreenshot(false);
        if (IsTryvann() && Pressed(EKeys::P) && !bPausedRide)
        {
            Traffic.ToggleStop(*this);
            LastSent=-100.;
        }
        if (Pressed(EKeys::C))
        {
            CameraMode=(CameraMode+1)%4;
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        if (!bTrack && !GroupRide.Active() && Pressed(EKeys::G)) { bGroup=!bGroup; if (bGroup) Animate(false); }
        if (!bTrack && !GroupRide.Active() && Pressed(EKeys::F)) { bFullPack=!bFullPack; bGroup=true; Animate(false); }
        if (Pressed(EKeys::S)) Style=(Style+1)%3;
        if (Pressed(EKeys::H)) bHideHUD=!bHideHUD;
        if (Pressed(EKeys::M)) bMuted=!bMuted;
        if (Pressed(EKeys::V)) PanelMode=(PanelMode+1)%3;
        if (bPausedRide)
        {
            if (Pressed(EKeys::Left)) Mass=FMath::Max(35.,Mass-1.);
            if (Pressed(EKeys::Right)) Mass=FMath::Min(200.,Mass+1.);
            if (Pressed(EKeys::D)) Difficulty = Difficulty>.99 ? .5 : (Difficulty<.6 ? .75 : 1.);
            if (!GroupRide.Active() && Pressed(EKeys::R)) ResetRide(0.);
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
            if (!bTrack && !GroupRide.Active())
            {
                if (Pressed(EKeys::T)) ResetRide(RouteLength()-300.);
                if (Pressed(EKeys::J)) ResetRide(bValley ? Valley.Climb-30. : bKopparen ? Kopparen::GravelStart-20. : bLyse ? RouteLength()*.5 : 2520.);
                const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
                const double Dal[]={1150.,Valley.Skanse-65.,Valley.Foot+20.,Valley.Top-105.,Valley.Climb-36.,Valley.Climb+2560.};
                const double Fosen[]={98.,193.,Kopparen::GravelStart-20.,6650.,8300.,9520.};
                const double Oslo[]={740.,1310.,2150.,2890.,4670.,5006.};
                const double Lyse[]={740.,1750.,4230.,7080.,RouteLength()*.60,RouteLength()*.85};
                for (int32 K=0;K<6;++K)
                    if (Pressed(Keys[K])) ResetRide(bValley ? Dal[K] : bKopparen ? Fosen[K] : !bLyse ? Oslo[K] : bReverse ? RouteLength()-Lyse[K] : Lyse[K]);
            }
            Power=DemoWatts;
        }
    }
    UpdateForest();
    if (IsTryvann()) Traffic.Tick(*this,DeltaTime);
    if (!bPausedRide && !Traffic.Stopped())
    {
        double Left = FMath::Clamp(double(DeltaTime),0.,2.);
        while (Left>1.e-8 && !bPausedRide)
        {
            const double Dt = FMath::Min(Left,1./60.);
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
