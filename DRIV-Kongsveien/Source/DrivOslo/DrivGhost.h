#pragma once
#include "CoreMinimal.h"
#include "DrivRideStream.h"
#include "DrivBikePhysics.h"

// Distances in a trace are course stations, relative to the same start line.
// The independent variable is accepted, unpaused ride time, never wall time.
struct FDrivTrace
{
    TArray<FVector2D> Points; // seconds, metres
    double Time() const { return Points.IsEmpty()?0.:Points.Last().X; }
    double Length() const { return Points.IsEmpty()?0.:Points.Last().Y; }
    double Sample(double Value,bool Inverse) const;
    FString Encode() const;
    bool Decode(const FString& Data,double Limit,bool Complete=true);
};

struct FDrivGhost
{
    FDrivTrace Personal,LastRide,First,Previous,Fastest,Current,Pace;
    FString Base;
    double Start=0., End=0., Time=0., Energy=0., Station=0., AheadSeconds=0., AheadMetres=0.;
    double RoadMetres=0.; // Actual lane length since the line, including gradients and bends.
    double ResultTime=0.,ResultWatts=0.,ResultMetres=0.,ResultGap=0.,ResultUntil=0.;
    int32 ResultNumber=0, Mode=0, Watts=350, EffortId=0, FirstId=0, PreviousId=0;
    bool Active=false, IsClimb=false, HasGap=false, Running=false, SaveNow=false, Ranked=false;
    bool ShowResult() const {return ResultUntil>0. && FPlatformTime::Seconds()<ResultUntil;}
    void Init(const FString& File,const TCHAR* Args,bool Trainer,bool Gravel,double From,double To);
    void MakePace(const FDrivBikePhysics& Bike,double Mass,TFunctionRef<double(double)> Height,
        TFunctionRef<double(double)> Bend,TFunctionRef<bool(double)> Gravel);
    void Reset(FDrivRideStream& Stream);
    void Step(FDrivRideStream& Stream,const FString& File,double From,double To,double Dt,
        double WattsNow,int32 Lap,bool Back,bool Finish,double Moving,double Metres,double Up,double Kcal);
    void Compare(double Distance);
    const FDrivTrace* Rival() const;
    FString Label() const;
    bool Commit();
    FString Snapshot() const;
    bool Restore(const TArray<FString>& Lines,int32 Offset);
};