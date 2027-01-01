#include "DrivGameMode.h"
#include "DrivHeadlamp.inl"
#include "U2Coach.h"
#include "U3Settings.h"
#include "U3Scene.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "DrivManual.h"
#include "Gasbu.h"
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
    if(Journal.Enabled && (Start>0. || Distance>0.))Journal.Eligible=false;
    Traffic.Reset(*this);
    if(OnRates())Rates.Clock.Reset(Start!=0. || Distance>0.);
    Session.BeginLeg();
    if(InNetwork())Network->Reset();
    if (!(Start >= 0. && Start <= RouteLength())) Start = 0.;
    // A jump is a discontinuity even if we are paused. Do not reproject
    // the last view from another part of the climb onto the new location.
    const bool bJump=bReturning || Metres!=Start;
    bPausedRide = true;
    VistaMode=0;
    bReturning = false;
    Metres = Start;
    if(bHamar){
        bHamarAgain=bHamarFriend=false;
        HamarMeet=-100.; HamarNext=FMath::FRandRange(55.f,165.f);
    }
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
    const double A = IsOsloLoop() ? Metres-9. : FMath::Max(Tour.Active && bReturning?Tour.Stop():0., Metres-9.);
    const double B = IsOsloLoop() ? Metres+9. : FMath::Min((Path.Num()-1)*2., Metres+9.);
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
            if(Journal.Enabled)Journal.Second(*this,SampleJoules);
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

    // A stationary warm-up records effort, not distance, ascent, ghost or segment time.
    if(InNetwork() && Network->Warmup>0. && !bShowcase && !IsPhotoTour() && !bReturning && Metres==0.){
        const double T48=FMath::Min(Dt,Network->Warmup);
        const double NormalPower=Power;
        if(!bSensorOnly && !bLive && !bDropped && !U2Trainer::Get().Erg)Power=Network->WarmW;
        if(Power>0.){
            if(!bLive)Rpm=83.;
            Speed=0.;Seconds+=T48;Network->Warmup=FMath::Max(0.,Network->Warmup-T48);
            RecordPower(T48);
            if(Session.IsOpen() && Session.bReady && !Session.bCheck && !Session.bStreetDemo){
                Session.MovingTime+=T48;Session.Kilocalories+=Power*T48/(4184.*.24);
                Session.Stream.Observe(bLive,Rpm,Bpm,0.,At(0.).Z*.01,0.,Mass);
                Session.Stream.Step(Session.File,Session.MovingTime,0.,0.,Session.Kilocalories,Power,0,false);
            }
            Phase=Drive.AdvanceBy(T48,Rpm,0.,Phase,0.);
        }
        if(Network->Warmup<.000001){Network->Warmup=0.; Power=NormalPower; U3TrainingCue(false);}
        return;
    }
    const double Slope = Grade*.01, M = Mass+Session.Bike.Kg;
    const double Air=Speed+((Power>0. || Speed>.1)?Atmos.Headwind:FMath::Max(0.,Atmos.Headwind));
    const double ExtraDrag=.605*.34*(1.-Session.Bike.AeroPct*.01)*(Air*FMath::Abs(Air)*(1.-(Air>0.?GroupRide.Draft:0.))-Speed*Speed);
    const double Resistance = Session.Bike.Resistance(M,Slope,Speed,OnGravel())+ExtraDrag+(InNetwork()?M*9.80665*.00115*Network->At(Metres).Rock/std::sqrt(1.+Slope*Slope):0.);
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
    if(Training2 && bHamar && !bHamarLong && Workout2.Active() && Workout2.Step().Unit==4 && Workout2.Repeat()
        && Metres>=DrivGasbu::Gate && Metres<DrivGasbu::Decision)bHamarAgain=true;
    const bool RepeatClimb=bHamar && !bHamarLong && bHamarAgain;
    const double LaneScale = bTrack ? 1. : FMath::Clamp((LaneAt(Metres+1.)-LaneAt(Metres-1.)).Size()*.005,.70,Tower?1.55:1.30);
    if (!bTrack && Speed>4.)
    {
        double Limit=bFree?FMath::Sqrt(Roam.TurnSpeed*Roam.TurnSpeed+4.4*FMath::Max(0.,RouteLength()-Metres)):24.;
        for (double Ahead=0.; Ahead<=110.; Ahead+=2.)
        {
            double Approach=Metres+Dir*Ahead;
            if(RepeatClimb && Approach>=DrivGasbu::Decision)
                Approach=DrivGasbu::Repeat+(Approach-DrivGasbu::Decision);
            const double K=FMath::Abs(Curvature(Approach));
            if (K<.007) continue;
            Limit=FMath::Min(Limit,FMath::Sqrt(3.8/K + 2.*2.35*Ahead*.85));
        }
        Acceleration=FMath::Min(Acceleration,3.*(Limit-Speed));
    }
    Speed = FMath::Clamp(Speed+Dt*FMath::Clamp(Acceleration,-5.2,3.5),0.,24.);
    GroupRide.Pace(*this,Dt);
    const double End = (Path.Num()-1)*2.;
    const double Old = Metres;
    const double Stop=bReturning && InNetwork()?Network->Foot:bReturning && Tour.Active ? Tour.Stop() : bReturning && bValley ? Valley.Return : 0.;
    Metres = FMath::Clamp(Metres + Dir*Speed*Dt/LaneScale, Stop, End);
    const bool Cross=(bTrack || IsOsloLoop()) && Metres>=End;
    const double Carry=Cross ? FMath::Max(0.,Speed*Dt-(End-Old)*LaneScale) : 0.;
    const double Tail=Cross && Speed>0. ? FMath::Min(Dt,Carry/Speed) : 0.;
    const double PreviousDistance=Distance;
    const bool TurnUp=RepeatClimb && Old<DrivGasbu::Decision && Metres>=DrivGasbu::Decision;
    const double NextStation=TurnUp?DrivGasbu::Repeat+(Metres-DrivGasbu::Decision):Metres;
    const double NewHeight=At(NextStation).Z;
    const double HeightChange=(NewHeight-At(Old).Z)*.01;
    Distance += FMath::Abs(Metres-Old)*LaneScale+Carry;
    Climbing += FMath::Max(0.,HeightChange);
    if (!bReturning && !bShowcase && (IsTryvann() || bValley))
        ClimbTimer.Advance(Old-Valley.Climb,Metres-Valley.Climb,Dt,Power);
    if(bHamar && !bHamarLong && !bShowcase)
        DrivGasbu::TimeClimb(ClimbTimer,Old,Metres,Dt,Power);
    Seconds += Dt;
    Session.Stream.Observe(bLive,Rpm,Bpm,Speed,NewHeight*.01,Grade,Mass);
    bool NextStep2=false;
    if(Training2){
        NextStep2=Workout2.Tick(Dt,Distance-PreviousDistance,Old,Cross?0.:NextStation,bReturning,(!bReturning && Metres>=End) || (bReturning && Metres<=Stop),
            Power,Session.Stream.Bpm,Session.Stream.Rpm);
        Workout2.Stamp(Session.Stream);
    }
    if(Session.bTogether)Journal.Eligible=false;
    if(Journal.Enabled)Journal.Step(*this,Old,End,Dt,Cross);
    if(bFree) Session.Advance(PreviousDistance,Distance,1.e12,Dt,1.,HeightChange,Power,false,0.,false);
    else Session.Advance(Old,Metres,InNetwork() && Network->Extra ? End+1. : End,Dt-Tail,LaneScale,HeightChange,
        Power,bReturning,!bValley && !bHamar && ClimbTimer.bFinished?ClimbTimer.Elapsed:0.,!IsTryvann());
    if(IsTryvann() && !bReturning && Session.TryLive && !Session.bTogether){
        if(Old<=FDrivSegment::StartGate && Metres>FDrivSegment::StartGate)
            Session.TryValid=Session.Progress.bStarted && !Session.Resumed;
        if(!bLive || bDropped || bSensorCheck || !Session.Stream.bEnabled ||
           Session.Progress.Last!=Metres || Metres<Old || Metres-Old>35.*Dt+.00001)
            Session.TryValid=false;
        if(Old<FDrivSegment::FinishGate && Metres>=FDrivSegment::FinishGate && Session.TryValid &&
           ClimbTimer.bFinished && FMath::Abs(ClimbTimer.Elapsed-Session.Ghost.ResultTime)<.002){
            const double EndTime=Session.MovingTime-Dt*(Metres-FDrivSegment::FinishGate)/(Metres-Old);
            const int32 Ms=FMath::RoundToInt32(1000.*ClimbTimer.Elapsed);
            if(Ms>0 && (Session.TryBestMs==0 || Ms<Session.TryBestMs)){
                Session.TryBestMs=Ms; Session.TryEnd=EndTime;
                Session.TryStart=EndTime-ClimbTimer.Elapsed;
                Session.TryRoad=Session.Ghost.ResultMetres;
            }
            Session.TryValid=false;
        }
    }
    if(InNetwork() && !Session.bTogether && !bReturning && !bShowcase && !IsPhotoTour()){
        Network->Clock(Old,Metres,Seconds,Dt,Session.File,bSensorOnly && bLive,
            Session.Stream.bEnabled && Session.Progress.Last==Metres && (Session.Progress.bStarted || Session.bReturnValid) && !Session.Resumed && !Session.bCheck && !bDropped);
    }
    if(OnRates() && !bShowcase && !bBatchPhotos && !IsPhotoTour()){
        const bool Measured=!Session.bTogether && Rates.SignedSensor && bSensorOnly && bLive && !bDropped && !bSensorCheck &&
            Session.IsOpen() && Session.bReady && Session.bTrainer && Session.Stream.bEnabled &&
            !Session.bCheck && !Session.bStreetDemo && !Session.Resumed && !bReturning &&
            Session.Progress.bStarted && Session.Progress.Last==Metres;
        if(Rates.Clock.Advance(Old,Metres,Dt,Power,Session.MovingTime-Dt,Measured))
            Rates.Clock.Confirm(Session.Ghost.ResultTime,Session.Ghost.ResultMetres);
    }
    if(TurnUp){
        // The descent has already counted in full. Keep the fraction of the
        // step beyond the junction and only rebase uninterrupted progress.
        const bool Continuous=Session.Progress.bStarted && Session.Progress.Last==Metres;
        Metres=NextStation;
        if(Continuous)Session.Progress.Last=Metres;
        bHamarAgain=false;
        ClimbTimer=FDrivSegment{};
        if(!bShowcase && Metres>DrivGasbu::Foot){
            const double BeforeTurn=DrivGasbu::Decision-Old;
            DrivGasbu::TimeClimb(ClimbTimer,DrivGasbu::Repeat-BeforeTurn,Metres,Dt,Power);
        }
        PackTravel.Reset();
    }
    if (Cross)
    {
        // Split the frame at the timing line. Carry distance, energy and time
        // into the next split without touching velocity, camera or crank phase.
        LastLapTime=Seconds-Tail-LapStartTime;
        LapStartTime=Seconds-Tail;
        if (BestLapTime<=0. || LastLapTime<BestLapTime) BestLapTime=LastLapTime;
        ++Lap;
        if(CityEvent==1 && Lap==2){
            Journal.Coffee=true;bPausedRide=true;Speed=0.;Session.SaveTotals();LastSent=-100.;
        }
        if(OnRates())Rates.Clock.Reset(false);
        Session.NextLap();
        const double StartScale=IsOsloLoop()?FMath::Clamp((LaneAt(1.)-LaneAt(-1.)).Size()*.005,.70,1.30):1.;
        Metres=Carry/StartScale;
        if (Tail>0.) Session.Advance(0.,Metres,End,Tail,StartScale,(At(Metres).Z-At(0.).Z)*.01,Power,false,0.,true);
    }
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

    if(bFree && Metres>=End)Roam.Continue(*this);
    else if(InNetwork() && ((bReturning && Metres<=Stop) || (!bReturning && Metres>=End))){
        Speed=0.;
        if(bReturning){
            bReturning=false;Network->Reset();Network->Extra=true;
            Session.NextLap();Session.Progress.Last=Metres;
            PackTravel.Reset();++Lap;
        }else{
            // Re-enable the summit choices after a complete extra interval.
            // Retain the original receipt and never count a partial course as a finish.
            if(Network->CanRepeat() && Network->Extra && Session.Finishes>0 &&
               Session.Progress.bStarted && Session.Progress.Last==End){
                Session.Progress.Reset();Session.bReturnValid=true;Network->Extra=false;
            }
            bPausedRide=true;
            Session.SaveTotals();
        }
    }
    else if (((bValley || Tour.Active) && bReturning && Metres<=Stop) || ((bRing3 || bEnebakk || bHamar) && Metres>=End))
    {
        if(Training2 && Workout2.Active() && Session.bReturnValid){
            // A workout may outlast a point-to-point ride. Only a validated
            // finish may start another lap. No unearned distance is added.
            const bool ResumeClimb2=bReturning && (bValley || Tour.Active) && Workout2.Step().Unit==3;
            Session.NextLap();++Lap;
            Metres=ResumeClimb2?Workout2.Course.Foot:0.;
            Session.Progress.Last=Metres;
            bReturning=false;bHamarAgain=false;Speed=FMath::Min(2.,Speed);
            ClimbTimer=FDrivSegment{};PackTravel.Reset();UpdateGrade();return;
        }
        // Stop at the junction. Keep the earned finish and leave the
        // standard ride summary / save controls available to the rider.
        Speed=0.;
        bPausedRide=true;
        Session.SaveTotals();
    }
    else if (!bTrack && ((!bReturning && Metres>=End) || (bReturning && Metres<=0.)))
    {
        if (bLyse || bKopparen || bValley || Tour.Active) { LastLapTime=Seconds-LapStartTime; LapStartTime=Seconds; }
        if (bReturning) { ++Lap; Session.NextLap(); ClimbTimer=FDrivSegment{}; }
        bReturning = !bReturning;
        PackTravel.Reset();
        if (!Tower && !Tour.Active)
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
    const double North[]={21.,790.,1760.,3140.,4340.,5170.,7810.,8472.,11970.,12546.,14130.,17590.};
    const double Express[]={110.,2690.,4720.,5620.,6410.,6680.,7620.,9850.,10245.,10750.,11630.,14110.};
    const double RaceViews[]={0.,2100.,8330.,15400.,23800.,31600.,38100.,50200.,62050.,RouteLength()-10028.,RouteLength()-1030.,RouteLength()-44.};
    const double HFoot=bHamarLong?53371.:DrivGasbu::Foot;
    const double HViews[]={1.,52.,114.,386.,bHamarLong?10730.:925.,bHamarLong?23012.:3200.,HFoot-75.,HFoot+80.,HFoot+3420.,bHamarLong?61911.:DrivGasbu::Gate-33.,RouteLength()-403.,RouteLength()-65.};
    const double* Marks=InNetwork()?Network->Views:InFlanders()?RondeViews():InSpain()?SpainViews():bHamar?HViews:Tour.Active ? Tour.Views() : bEnebakk ? RaceViews : bDawn ? FDrivValley::DawnPhotos() : bMaridalen ? North : bRing3 ? Express : bValley ? ValleyMarks : bKopparen ? KopparenMarks : OsloMarks;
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
                    FFileHelper::SaveStringToFile(FString::Printf(TEXT("frames,seconds,fps,medianMs,p95Ms,p99Ms,peakWorkingSet,peakPrivate\n%d,%.6f,%.3f,%.4f,%.4f,%.4f,%llu,%llu\n"),BenchFrames-1,Now-BenchTime,(BenchFrames-1)/(Now-BenchTime),1000.*BenchSamples[BenchSamples.Num()/2],1000.*BenchSamples[BenchSamples.Num()*95/100],1000.*BenchSamples[BenchSamples.Num()*99/100],(uint64)FPlatformMemory::GetStats().PeakUsedPhysical,(uint64)FPlatformMemory::GetStats().PeakUsedVirtual),*(FPaths::ProjectSavedDir()/TEXT("Measured.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
                    UE_LOG(LogTemp,Display,TEXT("DRIV: Benchmark %d frames, %.2f s, %.1f FPS, median %.2f ms, p95 %.2f ms"),BenchFrames-1,Now-BenchTime,(BenchFrames-1)/(Now-BenchTime),1000.*BenchSamples[BenchSamples.Num()/2],1000.*BenchSamples[BenchSamples.Num()*95/100]);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
            }
        }
        // Isolated offscreen QA only. Normal survey captures retain the 12 frame framing.
        const bool Matrix=bQuickShots && FParse::Param(FCommandLine::Get(),TEXT("U3Matrix")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) && !Session.IsOpen();
        const int32 Settle=Matrix?30:12;
        if (bQuickShots && CaptureWarm==Settle)
        {
            if(Matrix){
                auto& Settings=U3::Get();
                auto Pick=[this](const TCHAR* Name,int32 Limit,int32 Fallback){
                    const FString Key=FString::Printf(TEXT("U3%s%d="),Name,CaptureN);
                    int32 V=Fallback;FParse::Value(FCommandLine::Get(),*Key,V);
                    return FMath::Clamp(V,0,Limit);
                };
                Settings.Weather=Pick(TEXT("Sky"),7,Settings.Weather);
                Settings.Hour=Pick(TEXT("Day"),8,Settings.Hour);
                Settings.Camera=Pick(TEXT("View"),8,Settings.Camera);
                const int32 Level=Pick(TEXT("Level"),4,Settings.Profile);
                if(Level!=Settings.Profile){Settings.Preset(Level);Settings.Apply();}
                if(Visuals)Visuals->First=true;
            }
            Showcase.Index=Matrix?0:CaptureN%DrivShowcase::Count;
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
                if (!bSurvey && bHamar){
                    const double Sites[]={1.,375.,bHamarLong?23008.:3200.,bHamarLong?53300.:DrivGasbu::Foot-50.,bHamarLong?61864.:DrivGasbu::Gate-80.};
                    Metres=Sites[Showcase.Index];
                }
                if (!bSurvey && InFlanders())Metres=RondeViews()[1+Showcase.Index*2];
                if (!bSurvey && InSpain())Metres=SpainViews()[1+Showcase.Index*2];
                if (!bSurvey && bDawn)Metres=FDrivValley::DawnPhotos()[1+Showcase.Index*2];
                if (!bSurvey && Tour.Active)Metres=Tour.Views()[1+Showcase.Index*2];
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
                if(bSurvey){
                    VistaMode=0;
                    const FString Scenic=FString::Printf(TEXT("DrivVista%d="),CaptureN);
                    FParse::Value(FCommandLine::Get(),*Scenic,VistaMode);
                    VistaMode=FMath::Clamp(VistaMode,0,3);
                    const FString ClockKey=FString::Printf(TEXT("DrivTime%d="),CaptureN);
                    FParse::Value(FCommandLine::Get(),*ClockKey,Seconds);
                    if(Tour.Active && Metres>=Tour.Stop() && FParse::Param(FCommandLine::Get(),TEXT("DrivReturnSurvey")))
                        bReturning=true;
                }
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
                CameraMode=U3::Get().Camera?U3::Get().Camera:!bSurvey && Showcase.Index==1?3:0;
                bSideShot=!bSurvey && !bHamar && !InSpain() && Showcase.Index==2;
                Style=CameraMode==3 ? 2 : 0;
                if (FParse::Param(FCommandLine::Get(),TEXT("DrivTrailer")))
                    bHideHUD=Showcase.Index!=0 && Showcase.Index!=4;
                UpdateGrade();
            },
            [this,Matrix](double Dt,double Cadence,double Watts)
            {
                Rpm=Cadence;
                Power=Watts;
                if(bQuickShots && DrivManualWatts()>=0 && FParse::Param(FCommandLine::Get(),TEXT("DrivHero"))) Power=DrivManualWatts();
                if(Matrix){
                    const FString Key=FString::Printf(TEXT("U3Watts%d="),CaptureN);
                    FParse::Value(FCommandLine::Get(),*Key,Power);
                    Rpm=FDrivCadence::DemoCadence(Speed,Power,Grade);
                }
                if(bQuickShots && Power==0.)Rpm=0.;
                MoveRide(Dt);
            });
        Animate(false);
        Pose();
        if(InOslo())Atmos.Tick(*this,DeltaTime);
        if (CaptureWarm>0)
        {
            --CaptureWarm;
            if (!CaptureWarm && CaptureLimit>0 && !bQuickShots) Showcase=DrivShowcase::Timeline{};
        }
        else if (CaptureLimit>0)
        {
            if(Matrix){
                const auto& V=U3::Get();
                FString Log=FString::Printf(TEXT("%d,%.2f,%.0f,%.1f,%.3f,%.3f,%.3f,%d,%d,%d,%d\n"),
                    CaptureN,Metres,Power,Rpm,Rise,Grade,Speed,CameraMode,V.Hour,V.Weather,V.Profile);
                FFileHelper::SaveStringToFile(Log,*(FPaths::ProjectSavedDir()/TEXT("QA.csv")),
                    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
            }
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("DRIV-Clip-%04d.png"),CaptureN),false,false);
            ++CaptureN;
            if (bQuickShots) CaptureWarm=Settle;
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
        FString TestKey;
#if __has_include("DrivHub.h")
        TestKey=DrivHub::CityKey();
        if(bEnebakk){
            // Include every source of a second rider in the desktop regression.
            const int32 Others=Pacers.Num()+int(Journal.ShowGhost)+int(Journal.Ghost.IsValid());
            DrivHub::ReportRace(Others);
        }
#endif
        const auto RawPressed = [PC,&TestKey](const FKey& Key) { return PC->WasInputKeyJustPressed(Key) || (!TestKey.IsEmpty() && Key.ToString()==TestKey); };
        auto& Opt=U3::Get();
        const bool WasOpen=Opt.Open;
        if(!Dock.Asking() && Journal.Reel<0. && !IsPhotoTour())Opt.Input(RawPressed);
        else Opt.Open=false;
        const bool ConsumeKeys=Opt.Open || WasOpen;
        auto Pressed=[&](const FKey& K){return (!ConsumeKeys || K==EKeys::SpaceBar || K==EKeys::F6 || K==EKeys::F12) && RawPressed(K);};
        CameraMode=Opt.Camera;
        #include "U2Input.inl"
        using EDock=FDrivDock::EAction;
        if (Dock.bExiting) return;
        const bool Escape=Pressed(EKeys::Escape) || Back2;
        EDock Action=ConsumeKeys?EDock::None:DrivWindow::PollDock(PC,*this,Escape);
        if(InNetwork() && !bShowcase && !IsPhotoTour() && !Dock.Asking()){
            if(Pressed(EKeys::Y))Network->Surprise=!Network->Surprise;
            if(!bReturning && bPausedRide && Metres>=RouteLength()-.1 && Session.bReturnValid){
                if(Network->CanRepeat() && Pressed(EKeys::E)){
                    bReturning=true;bPausedRide=false;Network->Repeat=true;Speed=0.;PackTravel.Reset();UpdateGrade();
                }
                if(Network->French && Pressed(EKeys::F) && !Network->Extension().IsEmpty())NetworkContinue(Network->Extension());
                if(Network->Classic() && Pressed(EKeys::F))NetworkContinue(TEXT("troll-fjord"));
                if(Network->Id==TEXT("troll-grand") && Pressed(EKeys::F)){Network->Ferry=true;Network->FerryTime=0.;}
                if(Network->Ferry){
                    Network->FerryTime+=DeltaTime;
                    if(Network->FerryTime>=8. || Pressed(EKeys::Enter))NetworkContinue(TEXT("custom-eidsdal"));
                }
            }
        }
        if(bHamar && !bHamarLong && !bPausedRide && !bShowcase && !IsPhotoTour() &&
           !Dock.Asking() && Action==EDock::None && !Escape && DrivGasbu::CanChoose(Metres)){
            bool Choose=Pressed(EKeys::E) || Repeat2;
            if(!bHideHUD && Pressed(EKeys::LeftMouseButton)){
                int32 W=0,H=0;
                float X=0.f,Y=0.f;
                PC->GetViewportSize(W,H);
                const float Scale=DrivWindow::ScaleFor(float(W),float(H));
                if(W>0 && H>0 && PC->GetMousePosition(X,Y))
                    Choose=Choose || DrivGasbu::Button(W/Scale,H/Scale).Contains(X/Scale,Y/Scale);
            }
            if(Choose)bHamarAgain=!bHamarAgain;
        }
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
        if(Pressed(EKeys::F7) && !Dock.Asking()){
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
            if(IsTryvann() && Session.TryBestMs>0 && Session.bTrainer && !Session.Resumed && !Session.bTogether){
                const FString Receipt=FString::Printf(TEXT("tryvann-1|%s|18|5558|%.6f|%d|%.6f|%.6f"),
                    *FPaths::GetCleanFilename(Session.File),Session.TryStart,Session.TryBestMs,Session.TryEnd,Session.TryRoad).Replace(TEXT(","),TEXT("."));
                Session.Write(TEXT(".tryvann"),*Receipt);
            }
            if(OnRates() && !Session.bTogether && Rates.SignedSensor && Rates.Clock.BestMs>0 && Session.bTrainer && !Session.Resumed){
                const FString NoteRates=FString::Printf(TEXT("calperates-1|%s|%d|%d|%.6f|%d|%.6f|%.6f"),
                    *FPaths::GetCleanFilename(Session.File),FCalpeRates::Start,FCalpeRates::Finish,
                    Rates.Clock.BestStart,Rates.Clock.BestMs,Rates.Clock.BestEnd,Rates.Clock.BestRoad).Replace(TEXT(","),TEXT("."));
                Session.Write(TEXT(".rates"),*NoteRates);
            }
            Dock.bExiting=true;
#if WITH_EDITOR
            if (VerifyDock && SwitchRoute) UE_LOG(LogTemp,Display,TEXT("DRIV DOCK PASS"));
            if (VerifyPause && Action==EDock::Finish) UE_LOG(LogTemp,Display,TEXT("DRIV PAUSE PASS"));
#endif
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (IsPhotoTour() || (!bFree && !bTrack && !GroupRide.Active() && bPausedRide && !bLive && !bDropped && Pressed(EKeys::B)))
        {
            UpdatePhotos(DeltaTime,Pressed(EKeys::B));
            UpdateForest();
            return;
        }
        const bool Toggle=Pause2 || ((Stop2 || Pressed(EKeys::P)) && !IsTryvann() && !bPausedRide) || (!ConsumeKeys && (DrivWindow::Click(PC,*this) || Pressed(EKeys::SpaceBar))) || (ConsumeKeys && RawPressed(EKeys::SpaceBar));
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
            if ((InNetwork() && !bReturning && Metres>=RouteLength()) || (Tour.Active && bReturning && Metres<=Tour.Stop()) || (bValley && bReturning && Metres<=Valley.Return) || ((bRing3 || bEnebakk || bHamar) && Metres>=RouteLength()))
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
        if(OnRates() && Pressed(EKeys::K))Rates.Pinned=!Rates.Pinned;
        if(Pressed(EKeys::L)) bHeadlamp=!bHeadlamp;
        // The replay driver sends a chord as one key name.
        const bool ReplayZoom=!ConsumeKeys && TestKey==TEXT("Shift+Tab");
        if(Pressed(EKeys::Tab) || ReplayZoom){
            const bool ZoomMap=ReplayZoom || PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
            int32& MapMode=Journal.Map;
            MapMode=ZoomMap?(MapMode==2?1:2):(MapMode?0:1);
        }
        if(InOslo()){
            if(!bPausedRide)Journal.Coffee=false;
            if(Pressed(EKeys::N))Journal.Drone=!Journal.Drone;
            if(Pressed(EKeys::K))Journal.Stats=!Journal.Stats;
            if(Pressed(EKeys::O))Gestures.Glasses();
            if(Pressed(EKeys::I))Gestures.Drink();
            if(bFree && !bPausedRide){
                if(Pressed(EKeys::Left)||Pressed(EKeys::Gamepad_DPad_Left))Roam.Select(*this,-1);
                if(Pressed(EKeys::Right)||Pressed(EKeys::Gamepad_DPad_Right))Roam.Select(*this,1);
            }
            if(Journal.Reel>=0. && (!bPausedRide || Pressed(EKeys::Y)))Journal.FinishReel(*this);
            else if(Pressed(EKeys::Y) && !GroupRide.Active() && Journal.Samples.Num()>=6){
                bPausedRide=true;LastSent=-100.;Journal.StartReel(*this);
            }
        }
        if (Pressed(EKeys::F12)) FScreenshotRequest::RequestScreenshot(false);
        if (IsTryvann() && (Pressed(EKeys::P) || Stop2) && !bPausedRide)
        {
            Traffic.ToggleStop(*this);
            LastSent=-100.;
        }
        if (Pressed(EKeys::U) && Lookout() && !IsPhotoTour()){
            VistaMode=(VistaMode+1)%4;
            if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        if (Pressed(EKeys::C) || Cam2)
        {
            VistaMode=0;
            CameraMode=Opt.Camera=(CameraMode+1)%9;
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
            if (!bFree && !bTrack && !GroupRide.Active())
            {
                if (Pressed(EKeys::T)) ResetRide(RouteLength()-300.);
                if (Pressed(EKeys::J)) ResetRide(InFlanders()?RondeViews()[1]:InSpain()?SpainViews()[4]:bHamar?(bHamarLong?53371.:DrivGasbu::Foot):Tour.Active?Tour.Climb():bEnebakk ? RouteLength()-10035. : bDawn ? FDrivValley::DawnPhotos()[7] : bRing3 ? 6400. : bMaridalen ? 8380. : bValley ? Valley.Climb-30. : bKopparen ? Kopparen::GravelStart-20. : bLyse ? RouteLength()*.5 : 2520.);
                const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
                const double Dal[]={1150.,Valley.Skanse-65.,Valley.Foot+20.,Valley.Top-105.,Valley.Climb-36.,Valley.Climb+2560.};
                const double North[]={990.,3020.,4370.,8400.,11940.,12528.};
                const double Express[]={4790.,5400.,6400.,9790.,10230.,10820.};
                const double HBase=bHamarLong?53371.:DrivGasbu::Foot;
                const double HStops[]={1.,386.,bHamarLong?23012.:925.,HBase-75.,HBase+3420.,bHamarLong?61741.:DrivGasbu::Gate-203.};
                const double Fosen[]={98.,193.,Kopparen::GravelStart-20.,6650.,8300.,9520.};
                const double Oslo[]={740.,1310.,2150.,2890.,4670.,5006.};
                const double Lyse[]={740.,1750.,4230.,7080.,RouteLength()*.60,RouteLength()*.85};
                for (int32 K=0;K<6;++K)
                    if (Pressed(Keys[K])) ResetRide(InNetwork()?Network->Views[K*2+1]:InFlanders()?RondeViews()[K*2+1]:InSpain()?SpainViews()[K*2+1]:bHamar?HStops[K]:Tour.Active ? Tour.Views()[K*2+1] : bEnebakk ? FDrivValley::RaceStation(K,RouteLength()) : bDawn ? FDrivValley::DawnPhotos()[K*2+1] : bMaridalen ? North[K] : bRing3 ? Express[K] : bValley ? Dal[K] : bKopparen ? Fosen[K] : !bLyse ? Oslo[K] : bReverse ? RouteLength()-Lyse[K] : Lyse[K]);
            }
            Power=DemoWatts;
#if defined(BROSTEIN_TRY50_QA)
            if(IsTryvann() && !bLive && !bSensorOnly && DrivHub::CoastTest())Power=0.;
#endif
        }
    }
    UpdateForest();
    if (IsTryvann() && !CityEvent) Traffic.Tick(*this,DeltaTime);
    if(bPausedRide || bDropped || !bLive || Traffic.Stopped()) Session.TryValid=false;
    if(OnRates() && (bPausedRide || bDropped || !bLive || Traffic.Stopped()))Rates.Clock.Stop();
    TrainingFrame();
    if (!bPausedRide && !Traffic.Stopped())
    {
        double Left = FMath::Clamp(double(DeltaTime),0.,2.);
        while (Left>1.e-8 && !bPausedRide)
        {
            const double Dt = U2::Coach().Slice(FMath::Min(Left,1./60.));
            MoveRide(Dt);
            Left -= Dt;
        }
        Animate(false);
    }
    if(Journal.Reel<0.)Pose();
    if(InOslo()){
        Atmos.Tick(*this,DeltaTime);
        Journal.Visual(*this,DeltaTime);
    }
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
