#pragma once
#include "CoreMinimal.h"

class ADrivPawn;
struct FDrivStreetScene;

// Kept separate from the athlete, trainer and progress clocks. Only active
// riding reaches Tick. Test captures and the menu do not need a street scene.
struct FDrivTraffic
{
    TSharedPtr<FDrivStreetScene> Scene;
    void Reset(ADrivPawn& P);
    void Tick(ADrivPawn& P, double Dt);
    void ToggleStop(ADrivPawn& P);
    void Pose(ADrivPawn& P);
    bool Stopped() const;
    void MapCyclists(const ADrivPawn& P,TArray<FVector,TInlineAllocator<12>>& Points) const;
    FString Message() const;
};
