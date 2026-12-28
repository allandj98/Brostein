#pragma once
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace DrivAllanLights
{
    // Keep the sun, sky and their shadows. Only the local mesh also receives
    // channel 1. No indirect, fog, transparency, reflection or shadow passes.
    inline void Add(UProceduralMeshComponent* Mesh, const FDrivOutfit& Style, float SunLux)
    {
        if (!Style.Enabled || Style.Persona != 1 || !Mesh ||
            FParse::Param(FCommandLine::Get(), TEXT("DrivNoPortraitLights"))) return;
        Mesh->SetLightingChannels(true, true, false);
        const double Lift = 7.9*FMath::Clamp((Style.Height-185.)/30.,-1.25,1.25);
        const float ExposureScale = FMath::Clamp(SunLux / 47000.f, .50f, 1.20f);
        auto Bounce = [Mesh,Lift,ExposureScale](FVector Offset, FLinearColor Tint, float Cd,
                                               float Radius, float Size, float Specular)
        {
            UPointLightComponent* Source = NewObject<UPointLightComponent>(Mesh->GetOwner());
            Source->SetupAttachment(Mesh);
            Source->SetMobility(EComponentMobility::Movable);
            Source->SetRelativeLocation(Offset + FVector(0., 0., Lift));
            Source->SetLightingChannels(false, true, false);
            Source->SetCastShadows(false);
            Source->SetAffectTranslucentLighting(false);
            Source->SetAffectReflection(false);
            Source->SetAffectGlobalIllumination(false);
            Source->SetIndirectLightingIntensity(0.f);
            Source->SetVolumetricScatteringIntensity(0.f);
            Source->SetUseInverseSquaredFalloff(true);
            Source->SetIntensityUnits(ELightUnits::Candelas);
            Source->SetLightColor(Tint, true);
            Source->SetIntensity(Cd * ExposureScale);
            Source->SetSourceRadius(Size);
            Source->SetAttenuationRadius(Radius);
            Source->SetSpecularScale(Specular);
            Source->RegisterComponent();
        };
        // Cool high three-quarter edge on swept hair and shoulder contours.
        Bounce(FVector(-42.,-86.,209.), FLinearColor(.31f,.62f,1.f), 17400.f, 223.f, 19.f, 1.f);
        // A much softer low bounce into the glasses, jaw and collar.
        Bounce(FVector(134.,-25.,123.), FLinearColor(.51f,.7f,1.f), 2620.f, 178.f, 33.f, .52f);
    }
}

