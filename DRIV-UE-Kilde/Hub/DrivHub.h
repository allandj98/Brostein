#pragma once
#include "CoreMinimal.h"
class APlayerController;
class APawn;
class UCameraComponent;
struct FDrivRiders;
namespace DrivHub
{
    bool Enabled();
    bool English();
    void ToggleLanguage();
    FString Translate(const FString& Text);
    bool Lobby();
    const TCHAR* Args();
    bool LoadMotion(TArray<uint8>& Bytes,const TCHAR* Path);
    double TestDistance();
    int32 PlaybackTest(int32 Rate,int32 Pending,bool Assisted,double Elapsed);
    void RideFrame(bool Ready,bool Paused,double Metres,double Power);
    bool StartOnce(bool Paused,bool Available,bool Handled);
    void Leave(bool Failed=false);
    bool Workshop(APawn* Owner,UCameraComponent* Camera,const TArray<uint8>& Motion);
    const TCHAR* Appearance();
    bool TakeChange();
    bool InRide();
    void Attach(APlayerController* PC);
    void Close();
    void View(const FVector& Base,const FVector& Axis,FVector& Rig,FVector& Aim,double& Fov);
}
