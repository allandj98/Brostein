#pragma once
#include "CoreMinimal.h"
class ADrivPawn;
struct FDrivRiders;
struct FOsloGestureState;

struct FOsloGestures
{
    bool Kom=false;
    void Drink();
    void Glasses();
    void Apply(ADrivPawn& P,FDrivRiders& Buffers);
private:
    TSharedPtr<FOsloGestureState> State;
};
