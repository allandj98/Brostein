#pragma once
#include "CoreMinimal.h"
class ADrivPawn;
class UProceduralMeshComponent;
// Per-rider data is kept alongside the existing session receipts.
struct FOsloJournal {
    struct Moment{FVector Point;FRotator Angle;double Clock,Cycle,Travel,Watts,Velocity;double Station=0.; bool Return=false; double Cadence=0.;};
    struct Segment{FString Name;double Start,End,Clock=-1.,Best=0.,Day=0.;};
    TArray<Moment> Samples;
    TArray<Segment> Climbs;
    TArray<double> Trace,BestTrace,Energy;
    TWeakObjectPtr<UProceduralMeshComponent> Ghost;
    FString Directory,Key,Message,Split,Week,Today,Course,Challenge;
    int32 Map=0,Quick=0;
    double Peaks[5]={},Records[5]={};
    double Delta=0.,Until=0.,BestTime=0.,NextSample=0.,StartClock=0.,Weekly=0.,WeekBest=0.,Reel=-1.,GhostAt=-1.,StartDist=0.,BestSprint=0.,BestPeak=0.;
    FTransform LiveRider, LiveCamera;
    float LiveField=65.f;
    bool LiveVisible=true;
    double Cuts[3]={},ClipWatts=0.,ClipVelocity=0.;
    int32 ClipIndex=0;
    int32 RideId=0;
    bool Enabled=false,ShowGhost=true,Drone=true,Stats=false,Coffee=false,Eligible=false,Dirty=false,King=false;
    void Init(ADrivPawn& P,const FString& Id);
    void Step(ADrivPawn& P,double S,double End,double Dt,bool Cross);
    void Second(ADrivPawn& P,double Joules);
    void Save(ADrivPawn& P);
    void Visual(ADrivPawn& P,double Dt);
    void StartReel(ADrivPawn& P);
    void PlayReel(ADrivPawn& P,double Dt);
    void FinishReel(ADrivPawn& P);
};
