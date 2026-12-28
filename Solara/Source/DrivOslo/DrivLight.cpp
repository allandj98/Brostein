#include "DrivGameMode.h"
#include "DrivAllanLights.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Scene.h"
#include "DrivSkyArt.inl"
#include "Components/VolumetricCloudComponent.h"

void ADrivPawn::AddLighting()
{
    // The light travels down the mountain, across the rider's left shoulder.
    // Use movable lights so the procedural geometry receives live shadows.
    UDirectionalLightComponent* Sun = NewObject<UDirectionalLightComponent>(this);
    Sun->SetupAttachment(GetRootComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(RouteId ? FRotator(-30., -54., 0.) : FRotator(-8.4, 158., 0.));
    Sun->SetIntensity(RouteId?62000.f:28000.f);
    Sun->SetLightColor(RouteId?FLinearColor(1.f,.921f,.812f):FLinearColor(1.f,.675f,.395f));
    Sun->SetCastShadows(true);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetLightSourceAngle(1.45f);
    Sun->RegisterComponent();
    DrivAllanLights::Add(Rider.Get(), Hero.Style, Sun->Intensity);

    USkyAtmosphereComponent* Sky = NewObject<USkyAtmosphereComponent>(this);
    Sky->SetupAttachment(GetRootComponent());
    Sky->RegisterComponent();

    // Keep the cloud base above the highest pass (3,280 m).
    UVolumetricCloudComponent* Clouds=NewObject<UVolumetricCloudComponent>(this);
    Clouds->SetupAttachment(GetRootComponent());
    Clouds->SetLayerBottomAltitude(4.25f);
    Clouds->SetLayerHeight(5.5f);
    Clouds->SetViewSampleCountScale(.75f);
    if (auto* Vapour=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"),nullptr,LOAD_NoWarn))
    {
        Clouds->SetMaterial(Vapour);
        DrivSkyArt::Apply(Sky,Clouds,Vapour,RouteId==0);
        Clouds->SetLayerBottomAltitude(4.25f);
        Clouds->SetLayerHeight(5.5f);
    }
    Clouds->RegisterComponent();

    USkyLightComponent* Fill = NewObject<USkyLightComponent>(this);
    Fill->SetupAttachment(GetRootComponent());
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(1.52f);
    Fill->SetRealTimeCaptureEnabled(true);
    Fill->RegisterComponent();

    UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetupAttachment(GetRootComponent());
    Fog->SetRelativeLocation(FVector(0.,0.,17500.));
    Fog->SetFogDensity(RouteId?.0054f:.012f);
    Fog->SetFogHeightFalloff(.012f);
    Fog->SetStartDistance(3200.f);
    Fog->SetFogMaxOpacity(.86f);
    Fog->SetVolumetricFog(true);
    Fog->RegisterComponent();

    FPostProcessSettings& PP = Cam->PostProcessSettings;
    PP.bOverride_MotionBlurAmount = true;
    PP.MotionBlurAmount = .026f;
    PP.bOverride_VignetteIntensity = true;
    PP.VignetteIntensity = .24f;
    PP.bOverride_BloomIntensity = true;
    PP.BloomIntensity = .34f;
    PP.bOverride_LensFlareIntensity = true;
    PP.LensFlareIntensity = .07f;
    PP.bOverride_AutoExposureBias = true;
    PP.AutoExposureBias = .18f;
    PP.bOverride_ColorSaturation = true;
    PP.ColorSaturation = FVector4(1.025,1.,1.016,1.105);
    PP.bOverride_ColorGainShadows=true;
    PP.ColorGainShadows=FVector4(.981,1.008,1.062,1.05);
    PP.bOverride_ColorGainHighlights=true;
    PP.ColorGainHighlights=FVector4(1.025,1.005,.97,1.);
    Cam->PostProcessBlendWeight = 1.f;
}
