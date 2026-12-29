#pragma once
#include "CoreMinimal.h"

class ADrivPawn;
class UCanvas;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// One instance per pawn. Ride-clock timing freezes in the pause menu,
// and all local geometry lives under that pawn's world origin.
struct FOsloWeather
{
    int32 Weather=0,Season=0;
    bool Dawn=false;
    double Headwind=0.,Rain=0.,Mist=0.,HornUntil=-1.;
    void Setup(ADrivPawn& P);
    void Tick(ADrivPawn& P,double Dt);
    void Overlay(ADrivPawn& P,UCanvas* Canvas);
    void Sound(int16* Frames,int Count,int Rate);
private:
    TWeakObjectPtr<UDirectionalLightComponent> Sun;
    TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
    TWeakObjectPtr<UMaterialInstanceDynamic> Cloud;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Extras;
    double NextLight=-1.,NextPose=-1.,LastS=-999.,LastClock=-9.,LastHorn=-60.,AudioHorn=0.;
    double SunPower=47000.,Crosswind=0.,SoundLevel=0.,Low=0.,Drop=0.;
    int32 HornType=0;
    double FlightStart[2]={-1.,-1.};
    FVector FlightOrigin[2]={FVector::ZeroVector,FVector::ZeroVector};
    FVector FlightDirection[2]={FVector::ForwardVector,FVector::ForwardVector};
    uint32 NoiseSeed=0x41a85b31;
    bool Active=false,Indoors=false;
    void Street(ADrivPawn& P,double Time);
};
