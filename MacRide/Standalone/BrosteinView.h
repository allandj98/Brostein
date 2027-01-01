#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

namespace BrosteinView
{
    void Tick();
    void SendRide(const FString& Sample);
    bool ReadRide(FString& Snapshot);
    bool Mouse(APlayerController* PC,float& X,float& Y);
    bool Pressed(APlayerController* PC,const FKey& Key);
    bool Fullscreen();
}
