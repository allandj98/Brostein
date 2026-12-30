#pragma once
#include "CoreMinimal.h"

class ADrivPawn;
struct FDrivStreetScene;
struct FDrivVergeState;

// Kept separate from the athlete, trainer and progress clocks. Only active
// riding reaches Tick. Test captures and the menu do not need a street scene.
struct FDrivTraffic
{
    TSharedPtr<FDrivVergeState> Verge;
    void UpdateVerge(ADrivPawn& P,int32 Vegetation,int32 Cars,int32 Crowd,double Wetness,bool Night);
    bool VergeCar(FVector& Out) const;
    TSharedPtr<FDrivStreetScene> Scene;
    void Reset(ADrivPawn& P);
    void Tick(ADrivPawn& P, double Dt);
    void ToggleStop(ADrivPawn& P);
    void Pose(ADrivPawn& P);
    bool Stopped() const;
    bool SoundCar(FVector& Source) const;
    FString Message() const;
};
