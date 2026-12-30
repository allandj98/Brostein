#pragma once
#include "CoreMinimal.h"
#include "U2Metrics.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"

// The receipt is authoritative. This sidecar only follows accepted ride time.
// Keep the session copyable for the headless career checks; never hold a live
// file handle between samples or write to the disk at render frequency.
struct FDrivRideStream
{
    bool bEnabled=true, bHasCadence=false, bWritten=false, bWarned=false;
    double Rpm=-1., Bpm=-1., Kph=0., Altitude=0., Grade=0., RiderKg=0.;
    double Elapsed=0., LastRow=0., Next=1., Metres=0., Up=0., Kcal=0.;
    double Duration=0., Joules=0., CadSum=0., CadTime=0., HrSum=0., HrTime=0., SpeedSum=0., GradeSum=0.;
    int32 Lap=0, Queued=0, Interval=0, Block=0;
    double PauseSeconds=0., EndAt=-1.;
    // Optional workout extension after the existing 16 fields.
    int32 U2Target=-1,U2Kind=-1;
    double U2Progress=0.;
    FString Pending;

    void Observe(bool Live,double Cad,double Pulse,double Speed,double Height,double Slope,double Kg)
    {
        Rpm=Live && bHasCadence ? Cad : -1.;
        Bpm=Live && Pulse>0. ? Pulse : -1.;
        Kph=Speed*3.6;
        Altitude=Height;
        Grade=Slope;
        RiderKg=Kg;
    }

    void Flush(const FString& Base)
    {
        if (Pending.IsEmpty() || !bEnabled) return;
        if (FFileHelper::SaveStringToFile(Pending,*(Base+TEXT(".stream")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),
            bWritten ? FILEWRITE_Append : FILEWRITE_NoReplaceExisting))
        {
            Pending.Reset();
            bWritten=true;
            Queued=0;
        }
        else
        {
            if (!bWarned) UE_LOG(LogTemp,Warning,TEXT("DRIV: Could not write diary measurements. Ride totals are stored independently."));
            bWarned=true;
            // Bound memory use on a full drive. A failed write must never
            // interfere with the separately persisted career receipt.
            if (Pending.Len()>1024*1024) bEnabled=false;
        }
    }

    void Row()
    {
        if (!bEnabled || Duration<=0. || Elapsed-LastRow<.00000051) return;
        // Active seconds, cumulative m, ascent m, kcal, mean W, rpm, bpm,
        // km/h, altitude m, slope %, zero-based finish count, rider kg.
        // Unavailable sensors have no weight; genuine zeroes count.
        FString Line=FString::Printf(TEXT("%.6f|%.6f|%.6f|%.6f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%d|%.3f|%d|%d|%.3f|%d|%d|%d|%.4f|%d"),
            Elapsed,Metres,Up,Kcal,Joules/Duration,CadTime>0.?CadSum/CadTime:-1.,
            HrTime>0.?HrSum/HrTime:-1.,SpeedSum/Duration,Altitude,GradeSum/Duration,Lap,RiderKg,Interval,Block,PauseSeconds,int32(EndAt>0. && FMath::Abs(Elapsed-EndAt)<.00000051),
            U2Kind,U2Target,U2Progress,U2::Ftp());
        Line.ReplaceCharInline(TEXT(','),TEXT('.'));
        if(LastRow<=0.){
            for(int32 Limit:U2::Settings().Power)Line.Appendf(TEXT("|%d"),Limit);
            for(int32 Limit:U2::Settings().Heart)Line.Appendf(TEXT("|%d"),Limit);
        }
        Line+=TEXT("\n");
        Pending+=Line;
        ++Queued;
        LastRow=Elapsed;
        Duration=Joules=CadSum=CadTime=HrSum=HrTime=SpeedSum=GradeSum=0.;
    }

    void Step(const FString& Base,double Time,double Distance,double Ascent,double Calories,
              double Watts,int32 LapIndex,bool Finish)
    {
        if (!bEnabled || Time<=Elapsed) return;
        const int32 Before=Queued;
        Lap=LapIndex;
        while (Time>Elapsed)
        {
            const double End=Time<Next+0.0000005 ? Time : Next;
            const double Dt=End-Elapsed;
            const double Fraction=Dt/(Time-Elapsed);
            Metres+=(Distance-Metres)*Fraction;
            Up+=(Ascent-Up)*Fraction;
            Kcal+=(Calories-Kcal)*Fraction;
            Duration+=Dt;
            Joules+=Dt*Watts;
            SpeedSum+=Dt*Kph;
            GradeSum+=Dt*Grade;
            if (Rpm>=0.) { CadSum+=Dt*Rpm; CadTime+=Dt; }
            if (Bpm>0.) { HrSum+=Dt*Bpm; HrTime+=Dt; }
            Elapsed=End;
            if (End>=Next-0.0000005) { Row(); Next+=1.; }
        }
        if (Finish) Row();
        if (Queued!=Before && Queued>=5 && Queued%5==0) Flush(Base);
    }
};
