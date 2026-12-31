#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

namespace BrosteinView
{
    void Tick();
    bool Mouse(APlayerController* PC,float& X,float& Y);
    bool Pressed(APlayerController* PC,const FKey& Key);
    bool Fullscreen();
}
