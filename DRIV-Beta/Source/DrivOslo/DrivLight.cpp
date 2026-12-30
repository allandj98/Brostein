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

void ADrivPawn::AddLighting()
{
    // One sun in world space. Do not rotate it with the camera on hairpins.
    // Cross-light the climbing lane to outline the rider and draw tree
    // shadows across the asphalt. Leave the lower sun selectable.
    const bool bDusk=true; // Fixed Golden Hour at first launch. FU3Scene animates the live key light.
    UDirectionalLightComponent* Sun = NewObject<UDirectionalLightComponent>(this);
    Sun->SetupAttachment(GetRootComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    const bool PhotoLight=FParse::Param(FCommandLine::Get(),TEXT("DrivHero"));
    double SunYaw=bDusk ? 143. : -52.;
    double SunElevation=bDusk ? 10.5 : 22.;
    if (bTrack) { SunYaw=-65.; SunElevation=69.; }
    else if (bValley && !bDusk) { SunElevation=28.; SunYaw=-57.; }
    else if (bDawn && !bDusk) { SunElevation=16.5; SunYaw=-78.; }
    else if (bMaridalen && !bDusk) { SunElevation=24.; SunYaw=-51.; }
    else if ((bRing3 || Tour.Active) && !bDusk) { SunElevation=29.; SunYaw=57.; }
    else if (bLyse && !bDusk) { SunElevation=42.; SunYaw=25.; }
    else if (bKopparen && !bDusk) { SunElevation=28.; SunYaw=-77.; }
    if (InSpain()) { SunElevation=bDusk ? 15.5 : 31.; SunYaw=bDusk ? 149. : -58.; }
    if (bHamar) { SunElevation=bDusk ? 14. : 26.; SunYaw=bDusk ? 137. : -48.; }
    const bool Early=(bDawn || Atmos.Dawn) && !bDusk && !bTrack;
    if(Early){SunElevation=10.75;SunYaw=-99.;}
    else if(Atmos.Season==2 && !bDusk && !bTrack)SunElevation*=.69;
    if(PhotoLight)
    {
        FParse::Value(FCommandLine::Get(),TEXT("DrivSunYaw="),SunYaw);
        FParse::Value(FCommandLine::Get(),TEXT("DrivSunHeight="),SunElevation);
    }
    Sun->SetRelativeRotation(FRotator(-SunElevation,SunYaw,0.));
    Sun->SetIntensity(Early ? 32900.f : bDusk ? 31000.f : 47000.f);
    Sun->SetLightColor(Early ? FLinearColor(1.f,.705f,.455f) : bDusk ? FLinearColor(1.f,.735f,.48f) : FLinearColor(1.f,.899f,.777f));
    if(InOslo() || bHamar || InSpain())Sun->SetSpecularScale(.59f);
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
    const bool Oslo=InOslo() || bHamar || InSpain();
    if(Oslo){
        Sky->SetMieScatteringScale(.0024f);
        Sky->SetAerialPespectiveViewDistanceScale(.34f);
    }
    if(bKopparen)
    {
        Sky->SetMieScatteringScale(.0024f);
        Sky->SetAerialPespectiveViewDistanceScale(.44f);
    }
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
            DrivSkyArt::Apply(Sky,Clouds,Vapour,bDusk || Early);
            if(Atmos.Weather!=0 && !bTrack){
                Clouds->SetLayerBottomAltitude(1.09f);
                Clouds->SetSkyLightCloudBottomOcclusion(.63f);
            }
            Clouds->RegisterComponent();
        }
    }

    USkyLightComponent* Fill = NewObject<USkyLightComponent>(this);
    Fill->SetupAttachment(GetRootComponent());
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity((bHamar || InSpain()) ? 3.65f : PhotoLight ? 3.25f : (bDusk ? 2.78f : 3.06f));
    Fill->SetRealTimeCaptureEnabled(true);
    Fill->RegisterComponent();

    UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetupAttachment(GetRootComponent());
    Fog->SetRelativeLocation(FVector(0.,0.,17500.));
    Fog->SetFogDensity(bHamar ? .0072f : InSpain() ? .0052f : Oslo ? .0031f : bKopparen ? .00145f : bTrack ? .001f : bLyse ? .012f : bDusk ? .016f : (IsOsloNorth() || bValley) ? .0125f : .022f);
    Fog->SetFogHeightFalloff(.067f);
    Fog->SetStartDistance(bHamar?14400.f:InSpain()?18500.f:Oslo?55000.f:bKopparen?65000.f:3200.f);
    Fog->SetFogMaxOpacity(Oslo?.44f:bKopparen?.36f:.78f);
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
    if(bDusk){
        PP.ColorGainHighlights=FVector4(1.075,1.015,.932,1.);
        PP.AutoExposureSpeedUp=1.35f;
        PP.AutoExposureSpeedDown=.88f;
    }
    if(Early){
        PP.BloomIntensity=.4f;
        PP.LensFlareIntensity=.058f;
        PP.ColorGainShadows=FVector4(.96,1.01,1.12,1.);
        PP.ColorGainHighlights=FVector4(1.082,1.012,.932,1.);
    }
    if(bHamar || InSpain()){
        PP.ColorContrast=FVector4(1.,1.,1.,.98);
        PP.ColorOffsetShadows=FVector4(.008,.013,.018,0.);
        PP.AutoExposureSpeedUp=2.4f;
        PP.AutoExposureSpeedDown=1.65f;
        PP.ColorSaturation=FVector4(1.01,1.01,1.02,1.012);
        PP.BloomIntensity=.215f;
    }
    Cam->PostProcessBlendWeight = 1.f;
}
