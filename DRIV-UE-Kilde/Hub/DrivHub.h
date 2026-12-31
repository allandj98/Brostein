#pragma once
#include "CoreMinimal.h"
class APlayerController;
class APawn;
class UCameraComponent;
struct FDrivRiders;
namespace DrivHub
{
    bool Enabled();
    bool AllMuted();
    bool MusicEnabled();
    bool AudioHint();
    void AudioChange(bool Music);
    bool English();
    void ToggleLanguage();
    FString Translate(const FString& Text);
    bool Lobby();
    const TCHAR* Args();
    bool LoadMotion(TArray<uint8>& Bytes,const TCHAR* Path);
    FString CityKey();
    double TestDistance();
    bool CoastTest();
    bool HoldStation();
    void ClearPedal();
    void RecordTest(const FString& State,int32 Effort);
    int32 PlaybackTest(int32 Rate,int32 Pending,bool Assisted,double Elapsed);
    void ReportRace(int32 Count);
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
