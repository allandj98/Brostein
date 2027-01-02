#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

namespace BrosteinView
{
    void Tick(double Seconds,double Distance,double Work,double Climb);
    void SendRide(const FString& Sample);
    bool ReadRide(FString& Snapshot);
    bool Mouse(APlayerController* PC,float& X,float& Y);
    bool Pressed(APlayerController* PC,const FKey& Key);
    bool Fullscreen();
}
