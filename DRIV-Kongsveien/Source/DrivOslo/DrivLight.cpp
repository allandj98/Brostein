#include "DrivGameMode.h"
#include "DrivAllanLights.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Scene.h"
#include "DrivSkyArt.inl"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if __has_include("../U3Scene.h")
#include "../U3Scene.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#endif

void ADrivPawn::AddLighting()
{
    // One sun in world space. Do not rotate it with the camera on hairpins.
    // Cross-light the climbing lane to outline the rider and draw tree
    // shadows across the asphalt. Leave the lower sun selectable.
    const bool bDusk=FParse::Param(FCommandLine::Get(),TEXT("DrivDusk"));
    UDirectionalLightComponent* Sun = NewObject<UDirectionalLightComponent>(this);
    Sun->SetupAttachment(GetRootComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    const bool PhotoLight=FParse::Param(FCommandLine::Get(),TEXT("DrivHero"));
    double SunYaw=bDusk ? 143. : 59.;
    double SunElevation=bDusk ? 10.5 : 29.;
    if(PhotoLight)
    {
        FParse::Value(FCommandLine::Get(),TEXT("DrivSunYaw="),SunYaw);
        FParse::Value(FCommandLine::Get(),TEXT("DrivSunHeight="),SunElevation);
    }
    Sun->SetRelativeRotation(FRotator(-SunElevation,SunYaw,0.));
    Sun->SetIntensity(bDusk ? 31000.f : 47000.f);
    Sun->SetLightColor(bDusk ? FLinearColor(1.f,.80f,.60f) : FLinearColor(1.f,.899f,.777f));
    Sun->SetCastShadows(true);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetLightSourceAngle(bDusk ? 1.25f : 1.18f);
    Sun->SetDynamicShadowDistanceMovableLight(20500.f);
    Sun->SetDynamicShadowCascades(4);
    // Only close the very small gap at the tyres and the bases of trunks.
    // Long screen-space rays flicker on the moving spokes.
    Sun->ContactShadowLengthInWS = true;
    Sun->ContactShadowLength = 13.f;
    Sun->ContactShadowCastingIntensity = .60f;
    Sun->SetVolumetricScatteringIntensity(bDusk ? .55f : .30f);
    Sun->RegisterComponent();
    DrivAllanLights::Add(Rider.Get(), HeroBuffers.Style, Sun->Intensity);

    USkyAtmosphereComponent* Sky = NewObject<USkyAtmosphereComponent>(this);
    Sky->SetupAttachment(GetRootComponent());
    Sky->SetSkyLuminanceFactor(bDusk ? FLinearColor(1.2f,1.18f,1.24f) : FLinearColor(1.34f,1.52f,1.69f));
    Sky->SetMieScatteringScale(bDusk ? .005f : .0049f);
    Sky->RegisterComponent();

    if (!FParse::Param(FCommandLine::Get(),TEXT("DrivLightSky")))
    {
        auto* Vapour=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"),nullptr,LOAD_NoWarn);
        if (Vapour)
        {
            UVolumetricCloudComponent* Clouds=NewObject<UVolumetricCloudComponent>(this);
            Clouds->SetupAttachment(GetRootComponent());
            Clouds->SetMaterial(Vapour);
            Clouds->SetLayerBottomAltitude(2.15f);
            Clouds->SetLayerHeight(2.9f);
            Clouds->SetViewSampleCountScale(.86f);
            Clouds->SetShadowViewSampleCountScale(.36f);
            Clouds->SetReflectionViewSampleCountScale(.25f);
            DrivSkyArt::Apply(Sky,Clouds,Vapour,bDusk);
            Clouds->RegisterComponent();
        }
    }

    USkyLightComponent* Fill = NewObject<USkyLightComponent>(this);
    Fill->SetupAttachment(GetRootComponent());
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(PhotoLight ? 3.25f : (bDusk ? 2.48f : 3.06f));
    Fill->SetRealTimeCaptureEnabled(true);
    Fill->RegisterComponent();

    UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetupAttachment(GetRootComponent());
    Fog->SetRelativeLocation(FVector(0.,0.,17500.));
    Fog->SetFogDensity(bDusk ? .014f : .013f);
    Fog->SetFogHeightFalloff(.067f);
    Fog->SetStartDistance(3500.f);
    Fog->SetFogMaxOpacity(.70f);
    Fog->SetVolumetricFog(!FParse::Param(FCommandLine::Get(),TEXT("DrivLightSky")));
    Fog->RegisterComponent();

    FPostProcessSettings& PP = Cam->PostProcessSettings;
    PP.bOverride_MotionBlurAmount = true;
    PP.MotionBlurAmount = .018f;
    PP.bOverride_MotionBlurMax = true;
    PP.MotionBlurMax = .55f;
    PP.bOverride_MotionBlurTargetFPS = true;
    PP.MotionBlurTargetFPS = 60;
    PP.bOverride_VignetteIntensity = true;
    PP.VignetteIntensity = .225f;
    PP.bOverride_BloomIntensity = true;
    PP.BloomIntensity = bDusk ? .32f : .245f;
    PP.bOverride_LensFlareIntensity = true;
    PP.LensFlareIntensity = .025f;
    // Ignore isolated specular flashes. Hold detail across a short tree
    // shadow without locking the camera to a single exposure at the bridge.
    PP.bOverride_AutoExposureMethod = true;
    PP.AutoExposureMethod = AEM_Histogram;
    PP.bOverride_AutoExposureLowPercent = true;
    PP.AutoExposureLowPercent = 55.f;
    PP.bOverride_AutoExposureHighPercent = true;
    PP.AutoExposureHighPercent = 88.f;
    PP.bOverride_AutoExposureSpeedUp = true;
    PP.AutoExposureSpeedUp = 2.25f;
    PP.bOverride_AutoExposureSpeedDown = true;
    PP.AutoExposureSpeedDown = 1.20f;
    PP.bOverride_AutoExposureBias = true;
    PP.AutoExposureBias = bDusk ? .18f : .26f;
    PP.bOverride_ColorSaturation = true;
    PP.ColorSaturation = FVector4(1.03,1.005,1.025,bDusk ? 1.06 : 1.145);
    if (FParse::Param(FCommandLine::Get(),TEXT("DrivHero")))
    {
        PP.ColorSaturation=FVector4(1.012,1.01,1.025,bDusk ? 1.09 : 1.12);
        PP.AutoExposureBias+=.04f;
    }
    // Reduce cold spill from the sky on grey asphalt and white timber.
    PP.bOverride_ColorSaturationShadows=true;
    PP.ColorSaturationShadows=FVector4(1.,1.,1.04,1.025);
    PP.bOverride_ColorContrast=true;
    PP.ColorContrast=FVector4(1.,1.,1.,1.025);
    PP.bOverride_ColorOffsetShadows=true;
    PP.ColorOffsetShadows=FVector4(.002,.004,.010,0.);
    PP.bOverride_AmbientOcclusionIntensity=true;
    PP.AmbientOcclusionIntensity=.91f;
    PP.bOverride_AmbientOcclusionRadius=true;
    PP.AmbientOcclusionRadius=72.f;
    PP.bOverride_AmbientOcclusionRadiusInWS=true;
    PP.AmbientOcclusionRadiusInWS=true;
    PP.bOverride_ColorGainShadows = true;
    PP.ColorGainShadows = FVector4(.987,1.019,1.083,1.05);
    PP.bOverride_ColorGainHighlights = true;
    PP.ColorGainHighlights = FVector4(1.031,1.01,.968,1.);
    Cam->PostProcessBlendWeight = 1.f;
#if __has_include("../U3Scene.h")
    // Kongsveien has its own pawn in the merged build. Share the live
    // Oslo sky and headlight; leave the standalone photo utility intact.
    if(!PhotoLight && GetWorld() && Cam && Rider){
        auto SkyCycle=MakeShared<FU3Scene>();
        SkyCycle->PrepareSky(*this,Rider.Get());
        SkyCycle->Illuminate(*Cam.Get(),Seconds);
        FTimerHandle ClockHandle;
        GetWorld()->GetTimerManager().SetTimer(ClockHandle,
            FTimerDelegate::CreateWeakLambda(this,[this,SkyCycle](){
                if(Cam)SkyCycle->Illuminate(*Cam.Get(),Seconds);
            }),.10f,true);
    }
#endif
}
