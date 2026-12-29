#pragma once

#include "CoreMinimal.h"

class ADrivPawn;
struct FOsloBunchState;

// Local riders only. The online roster, trainer readings and saved watts
// remain independent. The only feedback into the bicycle is aero relief.
struct FOsloBunch
{
    int32 Event=0, Pace=0, Count=0, Position=0;
    double Draft=0., TargetKmh=0.;
    FString Phase, Notice;
    TArray<FVector> MapDots;
    void Setup(ADrivPawn& P);
    void Tick(ADrivPawn& P,double Dt);
    void Lead();
    void Toggle(ADrivPawn& P);
    bool Eligible() const { return State.IsValid(); }
    bool Active() const { return Eligible() && !Disabled; }
private:
    bool Disabled=false;
    TSharedPtr<FOsloBunchState> State;
};
