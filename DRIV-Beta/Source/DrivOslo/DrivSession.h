#pragma once
#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "DrivRideStream.h"
#include "DrivDock.h"
#include "DrivGhost.h"
#include "DrivBikePhysics.h"

// Course stations, not wheel distance. Inside and outside lanes have different
// lengths. Only uninterrupted physics steps beginning at station 0 count.
struct FDrivRouteProgress
{
    double Last=0.;
    bool bStarted=false;

    constexpr void Reset() { Last=0.; bStarted=false; }
    constexpr void Start(double Station) { if (Station==0.) bStarted=true; }
    constexpr bool Step(double From,double To,double Finish,double Dt)
    {
        if (!bStarted) return false;
        // The simulation caps road speed at 24 m/s and lane scale at 0.70.
        if (From!=Last || To<From || To>Finish || Dt<=0. || To-From>35.*Dt+.00001)
        {
            bStarted=false;
            return false;
        }
        Last=To;
        if (To<Finish || Finish<=0.) return false;
        bStarted=false;
        return true;
    }
};

static_assert([]() constexpr
{
    FDrivRouteProgress P;
    if (P.Step(0.,10.,10.,1.)) return false; // automated run
    P.Start(9.);
    if (P.Step(9.,10.,10.,1.)) return false; // jump
    P.Start(0.);
    if (P.Step(0.,5.,10.,1.) || P.Step(9.,10.,10.,1.)) return false;
    P.Reset(); P.Start(0.);
    if (P.Step(0.,10.,10.,.01)) return false; // teleport
    P.Reset(); P.Start(0.);
    if (P.Step(0.,5.,10.,1.)) return false;
    P.Reset();
    if (P.Step(5.,10.,10.,1.)) return false; // stale progress
    P.Start(0.);
    return !P.Step(0.,5.,10.,1.) && P.Step(5.,10.,10.,1.) && !P.Step(10.,10.,10.,1.);
}(), "Invalid DRIV route completion rules");

struct FDrivSession
{
    FDrivRouteProgress Progress;
    FDrivRideStream Stream;
    FDrivGhost Ghost;
    bool TryLive=false,TryValid=false;
    int32 TryBestMs=0;
    double TryStart=0.,TryEnd=0.,TryRoad=0.;
    bool bTogether=false;
    bool MarkTogether()
    {
        if(bTogether) return true;
        if(IsOpen() && !Write(TEXT(".together"),TEXT("unranked-v1\n")) &&
           !IFileManager::Get().FileExists(*(File+TEXT(".together")))) return false;
        bTogether=true;
        Best=0.;
        Ghost.Ranked=false;
        Ghost.Base.Empty();
        return true;
    }
    bool Resumed=false, WasMoving=false, RecoveryFailed=false;
    double PausedAt=-1., NextSnapshot=5., ReconnectAt=-100.;
    FString ReconnectText;
    FString File;
    // Scoped to the current launch. Losing control never changes how we
    // receive watts, award credit, or save the sensor ride.
    FString ControlId;
    bool bControlOff=false;
    int32 TrainerGear=0;
    double GearReceivedAt=-100.;
    bool ControlsGrade() const { return !ControlId.IsEmpty() && !bControlOff; }
    const TCHAR* TrainerLabel() const
    {
        return ControlsGrade() ? TEXT("Løypestyring") : TEXT("Kun målinger");
    }
    int32 Frames=0;
    bool bReady=false, bCompleted=false, bCheck=false;
    bool IsOpen() const { return !File.IsEmpty(); }

    void Init(double& RiderKg)
    {
        const TCHAR* Cmd=FCommandLine::Get();
        Resumed=FParse::Param(Cmd,TEXT("DrivResume"));
        bTrainer=FParse::Param(Cmd,TEXT("DrivSensorOnly"));
        TryLive=bTrainer && FParse::Param(Cmd,TEXT("DrivTryvannLive"));
        bStreetDemo=FParse::Param(Cmd,TEXT("DrivStreetDemo"));
        Stream.bEnabled=!(bStreetDemo || FParse::Param(Cmd,TEXT("DrivPreview")) ||
            FParse::Param(Cmd,TEXT("DrivPhotoTour")) || FParse::Param(Cmd,TEXT("DrivTestInput")) ||
            FParse::Param(Cmd,TEXT("DrivBench")) || FParse::Param(Cmd,TEXT("FtpCheck")) ||
            FParse::Param(Cmd,TEXT("SolaraCheck")));
        double Kg=RiderKg;
        int32 KitBike=0;
        FParse::Value(Cmd,TEXT("KitBike="),KitBike);
        Bike=FDrivBikePhysics::For(KitBike);
        bGravel=FParse::Param(Cmd,TEXT("DrivGravel"));
        // The service combines bike and clothing drag multiplicatively.
        // Trust only values inside this bike's 0-3% clothing allowance.
        double Spec=0.;
        if (FParse::Value(Cmd,TEXT("DrivAero="),Spec) &&
            Spec>=Bike.AeroPct && Spec<=Bike.AeroPct+(100.-Bike.AeroPct)*.03)
            Bike.AeroPct=Spec;
        // Original Solara courses were calibrated against a 9 kg reference bike.
        if (FParse::Param(Cmd,TEXT("FtpCheck")) || FParse::Param(Cmd,TEXT("SolaraCheck"))) Bike.Kg=9.;
        if (FParse::Value(Cmd,TEXT("RiderWeight="),Kg) && FMath::IsFinite(Kg) && Kg>=35. && Kg<=200.)
            RiderKg=Kg;
        if (!IsRunningGame() || !FParse::Value(Cmd,TEXT("DrivSession="),File,false)) return;
        FPaths::NormalizeFilename(File);
        if (File.IsEmpty() || FPaths::IsRelative(File) || File.StartsWith(TEXT("//")) ||
            File.Contains(TEXT("/../")) || FPaths::GetCleanFilename(File).IsEmpty())
        {
            File.Reset();
            return;
        }
        bCheck=FParse::Param(Cmd,TEXT("DrivSessionCheck"));
        FString Id;
        FGuid Guid;
        if (bTrainer && !bCheck && !bStreetDemo && FParse::Value(Cmd,TEXT("DrivControl="),Id,false)
            && Id.Len()==32 && FGuid::ParseExact(Id,EGuidFormats::Digits,Guid) && Guid.IsValid()
            && Id.Equals(Guid.ToString(EGuidFormats::Digits).ToLower(),ESearchCase::CaseSensitive))
        {
            ControlId=Id;
        }
        UE_LOG(LogTemp,Display,TEXT("DRIV SESSION: Rider %.2f kg, bike %.2f kg, aero %.2f pct"),RiderKg,Bike.Kg,Bike.AeroPct);
    }

    bool Write(const TCHAR* Suffix,const TCHAR* Message) const
    {
        return IsOpen() && FFileHelper::SaveStringToFile(Message,*(File+Suffix),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting);
    }

    void Fail(const TCHAR* Message) const
    {
        if (!IsOpen()) return;
        Write(TEXT(".error"),Message);
        UE_LOG(LogTemp,Error,TEXT("DRIV SESSION: %s"),Message);
        FPlatformMisc::RequestExitWithStatus(false,1);
    }

    void Frame(bool bPaused)
    {
        if (!IsOpen() || bReady || ++Frames<4) return;
        if (!Resumed && !Write(TEXT(".ready"),TEXT("ready\n")))
        {
            Fail(TEXT("Could not write DRIV session marker."));
            return;
        }
        bReady=true;
        UE_LOG(LogTemp,Display,TEXT("DRIV SESSION: Ready after %d frames."),Frames);
        if (bCheck)
        {
            UE_LOG(LogTemp,Display,TEXT("DRIV SESSION %s"),bPaused?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,bPaused?0:1);
        }
    }

    // A single launch can contain repeated climbs, laps and partial rides.
    // Keep independent totals: ResetRide also resets the HUD counters.
    FDrivBikePhysics Bike=FDrivBikePhysics::For(0);
    bool bGravel=false;
    double MetresEarned=0., Ascent=0., Kilocalories=0.;
    double Best=0., MovingTime=0., NextSave=60., LegTime=0.;
    int32 Finishes=0, TrackLaps=0;
    bool bTrack=false;
    bool bTrainer=false, bReturnValid=false, bStreetDemo=false;

    void BeginLeg()
    {
        Progress.Reset();
        Ghost.Reset(Stream);
        LegTime=0.;
        bReturnValid=false;
    }
    bool SaveTotals(bool bFinal=false)
    {
        if (!IsOpen() || !bReady || bCheck || bStreetDemo || MovingTime<=0. || MetresEarned<=0.) return true;
        if (bFinal) Stream.Row();
        Stream.Flush(File);
        const FString Text=FString::Printf(TEXT("DRIV1|%d|%.6f|%.6f|%.6f|%.6f|%.6f|%d\n"),
            bTrack?TrackLaps:Finishes,MetresEarned,Ascent,Kilocalories,Best,MovingTime,int32(bTrainer));
        const FString Dest=File+(bFinal?TEXT(".ride"):TEXT(".checkpoint"));
        const FString Temp=Dest+TEXT(".tmp");
        if (!FFileHelper::SaveStringToFile(Text,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
            !IFileManager::Get().Move(*Dest,*Temp,true))
        {
            UE_LOG(LogTemp,Warning,TEXT("DRIV: Unable to save ride totals."));
            return false;
        }
        if(bFinal && !Ghost.Commit())UE_LOG(LogTemp,Warning,TEXT("DRIV: Ghost file could not be saved."));
        return true;
    }
    void Advance(double From,double To,double Finish,double Dt,double Scale,double Rise,
                 double Watts,bool bBack,double Segment,bool bWholeCourse=false)
    {
        if (!IsOpen() || !bReady || bCheck || bStreetDemo) return;
        bool bFinish=false;
        if (bBack)
        {
            if (!bReturnValid || To>From || From-To>35.*Dt+.00001) return;
        }
        else
        {
            bFinish=Progress.Step(From,To,Finish,Dt);
            if (!bFinish && !Progress.bStarted) return;
            LegTime+=Dt;
        }
        MovingTime+=Dt;
        MetresEarned+=FMath::Abs(To-From)*Scale;
        Ascent+=FMath::Max(0.,Rise);
        Kilocalories+=Watts*Dt/(4184.*.24);
        Ghost.Step(Stream,File,From,To,Dt,Watts,bTrack?TrackLaps:Finishes,bBack,bFinish,MovingTime,MetresEarned,Ascent,Kilocalories);
        if (bFinish && bWholeCourse) Segment=LegTime;
        bool bNewTime=!bTogether && !bBack && Segment>0. && (Best<=0. || Segment<Best);
        if (bNewTime) Best=Segment;
        if (bFinish)
        {
            if (!bCompleted) bCompleted=Write(TEXT(".done"),TEXT("done\n")) || (Resumed && IFileManager::Get().FileExists(*(File+TEXT(".done"))));
            // Every 250 m gets a split, but open only one chest per track ride.
            if (bCompleted && bTrack) { ++TrackLaps; Finishes=1; }
            else if (bCompleted) Finishes=FMath::Min(100,Finishes+1);
            bReturnValid=true;
            UE_LOG(LogTemp,Display,TEXT("DRIV: Finish %d, %.2f m, %.2f kcal, split %.3f s."),
                Finishes,MetresEarned,Kilocalories,Best);
        }
        if (bNewTime || bFinish || MovingTime>=NextSave)
        {
            NextSave=MovingTime+60.;
            SaveTotals();
        }
    }
    void NextLap(double Carry=0.,double Scale=1.,double ExtraRise=0.)
    {
        if (!bReturnValid) return;
        Progress.Reset(); LegTime=0.; bReturnValid=false;
        Progress.Start(0.);
        Progress.Last=Carry;
        MetresEarned+=Carry*Scale;
        Ascent+=FMath::Max(0.,ExtraRise);
    }
};
