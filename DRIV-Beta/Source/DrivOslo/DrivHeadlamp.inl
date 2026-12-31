// Travel with the helmet. Aim along the road so banking and pedalling
// do not shake the pool of light. The running lights remain independent.
#include "Components/SpotLightComponent.h"

void ADrivPawn::UpdateHeadlamp(const FVector& Base,const FRotator& Lean)
{
    USpotLightComponent* Beam=HelmetBeam.Get();
    if(!bHeadlamp){
        if(Beam && Beam->IsVisible())Beam->SetVisibility(false);
        return;
    }
    if(!Beam){
        Beam=NewObject<USpotLightComponent>(this);
        Beam->SetupAttachment(GetRootComponent());
        Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetCastShadows(false);
        Beam->SetAffectTranslucentLighting(false);
        Beam->SetVolumetricScatteringIntensity(0.f);
        Beam->SetSpecularScale(.12f);
        Beam->SetIntensityUnits(ELightUnits::Candelas);
        Beam->SetAttenuationRadius(3600.f);
        Beam->SetOuterConeAngle(16.f);
        Beam->SetInnerConeAngle(4.f);
        Beam->SetLightColor(FLinearColor(.86f,.94f,1.f));
        Beam->SetIntensity(1450000.f);
        Beam->RegisterComponent();
        HelmetBeam=Beam;
    }
    const FVector Source=Base+Lean.RotateVector(FVector(54.,-1.,155.));
    const FVector Forward=Lean.Vector();
    const FVector Ahead=VisualAt(Metres+(bReturning?-13.:13.))-Base;
    const double ForwardReach=FVector::DotProduct(Ahead,Forward);
    // At a route end or a teleport, stay on the forward tangent.
    const FVector Target=ForwardReach>650. && Ahead.SizeSquared()<1900.*1900.
        ? Base+Ahead : Base+Forward*1300.;
    Beam->SetWorldLocationAndRotation(Source,(Target-Source).Rotation());
    if(!Beam->IsVisible())Beam->SetVisibility(true);
}
