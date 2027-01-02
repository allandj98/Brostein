#pragma once
#include "CoreMinimal.h"
#include "U3Moon.h"

class ADrivPawn;
class AActor;
class USceneComponent;
class UCameraComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USpotLightComponent;
class UPointLightComponent;
struct FU3Scene
{
    TWeakObjectPtr<UDirectionalLightComponent> Key;
    TWeakObjectPtr<USkyLightComponent> Fill;
    TWeakObjectPtr<USkyAtmosphereComponent> Sky;
    TWeakObjectPtr<UExponentialHeightFogComponent> Mist;
    TWeakObjectPtr<UMaterialInstanceDynamic> Cloud;
    TWeakObjectPtr<USpotLightComponent> Lamp;
    TWeakObjectPtr<UProceduralMeshComponent> Stars,LunarDisc;
    U3Moon::Sky Lunar{};
    int64 LunarSecond=-1;
    TWeakObjectPtr<UPointLightComponent> Tail;
    struct Bounce { TWeakObjectPtr<UPointLightComponent> Light; float DayLux; };
    TArray<Bounce> PortraitLights;
    TSharedPtr<struct FDrivStreetGrid> Streets;
    double Day=18.,Last=0.,Cloudiness=0.,Fog=0.,Precip=0.,Water=0.,LastLight=-1.,Dark=0.;
    int PreviousHour=-1,PreviousMode=-1;
    bool First=true;
    FVector PrevEye=FVector::ZeroVector,PrevAim=FVector::ZeroVector,PrevBase=FVector::ZeroVector;
    double LastFov=0.;
    int OldView=-1;
    float InitialFog=.006f;
    struct SavedRoad{
        TWeakObjectPtr<UProceduralMeshComponent> Part;
        const void* Buffer=nullptr;
        int32 Index=0,Size=0,WetLevel=0;
        FVector Test=FVector::ZeroVector;
        struct Pixel{int32 Id;FColor Color;float Gloss;};
        TArray<Pixel> Strip;
    };
    TArray<SavedRoad> Roads;
    int32 WaterLevel=0,Scan=0;
    double NextWet=0.;
    void Begin(ADrivPawn& P);
    void PrepareSky(AActor& Owner,USceneComponent* Anchor);
    void Illuminate(UCameraComponent& View,double Time,ADrivPawn* Ride=nullptr);
    void Light(ADrivPawn& P);
    void Paving(ADrivPawn& P,float Wet);
    void Camera(ADrivPawn& P,const FVector& Base,const FVector& Heading,FVector& Rig,FVector& Aim,double& Field);
};
