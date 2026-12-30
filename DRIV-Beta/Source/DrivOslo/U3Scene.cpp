#include "U3Scene.h"
#include "DrivGameMode.h"
#include "U3Settings.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Scene.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace U3Sky
{
struct Front{double Cover,Haze,Precipitation,Surface;};
// Forecast interface. No references to resistance, drag, weather physics or elapsed activity.
static Front Forecast(int32 Type){
    constexpr Front States[]={{.014,.03,0.,0.},{.27,.06,0.,0.},{.87,.13,0.,0.},
       {.72,.24,.32,.61},{.98,.49,1.,1.},{.68,.96,0.,.08},{.23,.12,0.,.96},{.85,.41,.58,.32}};
    return States[FMath::Clamp(Type,0,7)];
}
static double LocalHour(){
    const FDateTime Now=FDateTime::UtcNow();
    auto LastSunday=[](int Year,int Month){
        FDateTime Date(Year,Month,31,1,0);
        return Date-FTimespan::FromDays((int(Date.GetDayOfWeek())+1)%7);
    };
    const bool Summer=Now>=LastSunday(Now.GetYear(),3) && Now<LastSunday(Now.GetYear(),10);
    return std::fmod(Now.GetTimeOfDay().GetTotalHours()+(Summer?2.:1.),24.);
}
static double Shelter(const ADrivPawn& P){
    const double D=P.Tour.Active?P.Tour.RingAt(P.Metres,P.bReturning):P.bRing3?P.Metres:-1.;
    auto Tunnel=[D](double A,double B){return FMath::SmoothStep(A-10.,A+5.,D)*(1.-FMath::SmoothStep(B-5.,B+10.,D));};
    if(P.bHamar)return 1.-FMath::SmoothStep(62.,108.,FMath::Min(P.Metres,P.RouteLength()-P.Metres));
    if(P.bLyse){
        const double M=P.bReverse?P.RouteLength()-P.Metres:P.Metres;
        return FMath::SmoothStep(1925.,1944.,M)*(1.-FMath::SmoothStep(3035.,3052.,M));
    }
    return FMath::Max(FMath::Max(Tunnel(4798.,4840.),P.Tour.Active?Tunnel(13092.,13228.):0.),
        FMath::Max(Tunnel(6478.,6972.),Tunnel(10320.,P.Tour.Active?11670.:11642.)));
}
}

void FU3Scene::Begin(ADrivPawn& P){
    auto& S=U3::Get();
    S.Apply();
    P.CameraMode=S.Camera;
    Key=P.FindComponentByClass<UDirectionalLightComponent>();
    Sky=P.FindComponentByClass<USkyAtmosphereComponent>();
    Fill=P.FindComponentByClass<USkyLightComponent>();
    Mist=P.FindComponentByClass<UExponentialHeightFogComponent>();
    if(Mist.IsValid())InitialFog=Mist->FogDensity;
    if(auto* C=P.FindComponentByClass<UVolumetricCloudComponent>())Cloud=Cast<UMaterialInstanceDynamic>(C->GetMaterial());
    TArray<UPointLightComponent*> Lights;
    P.GetComponents(Lights);
    for(auto* L:Lights)if(L && L->GetAttachParent()==P.Rider && L->LightingChannels.bChannel1)
        PortraitLights.Add(Bounce{L,L->Intensity});
    auto* Beam=NewObject<USpotLightComponent>(&P);
    Beam->SetupAttachment(P.Rider);Beam->SetMobility(EComponentMobility::Movable);Beam->SetCastShadows(false);
    Beam->SetRelativeLocationAndRotation(FVector(66,0,89),FRotator(-8.,0.,0.));
    Beam->SetInnerConeAngle(13.f);Beam->SetOuterConeAngle(33.f);Beam->SetAttenuationRadius(2750.f);
    Beam->SetLightColor(FLinearColor(.84f,.93f,1.f));Beam->SetIntensity(0.f);Beam->RegisterComponent();Lamp=Beam;
    auto* Back=NewObject<UPointLightComponent>(&P);
    Back->SetupAttachment(P.Rider);Back->SetMobility(EComponentMobility::Movable);
    Back->SetRelativeLocation(FVector(-63,0,73));Back->SetCastShadows(false);
    Back->SetAttenuationRadius(118.f);Back->SetLightColor(FLinearColor(1.f,.019f,.004f));
    Back->SetIntensity(0.f);Back->RegisterComponent();Tail=Back;
}

void FU3Scene::Light(ADrivPawn& P){
    auto& S=U3::Get();
    const double T=P.Seconds;
    const double Dt=FMath::Clamp(double(P.GetWorld()->GetDeltaSeconds()),.001,.1);
    const double RideDt=FMath::Clamp(T-Last,0.,.25);
    Last=T;
    static constexpr double Presets[]={5.85,6.47,9.1,12.45,15.8,18.,18.675,19.23,23.4};
    if(First || S.Hour!=PreviousHour || PreviousMode!=S.TimeMode)Day=Presets[S.Hour];
    if(S.TimeMode==1)Day=std::fmod(Day+RideDt*S.Multiplier()/3600.,24.);
    if(S.TimeMode==2)Day=U3Sky::LocalHour();
    PreviousHour=S.Hour;PreviousMode=S.TimeMode;
    const double Alpha=First?1.:1.-std::exp(-Dt*.79);
    const double Twilight=FMath::Cos((Day-12.55)*PI/12.);
    const double Height=(P.InSpain()?58.:46.)*Twilight+4.1;
    const double Golden=1.-FMath::SmoothStep(6.,28.,Height);
    const double Moon=1.-FMath::SmoothStep(-9.,3.,Height);
    const double Azimuth=143.+(Day-18.)*15.+(P.InSpain()?6.:P.bHamar?-6.:0.);
    const bool Venue=P.bTrack;
    const double SolarAngle=Venue?69.:FMath::Lerp(FMath::Max(2.4,Height),26.,Moon);
    const bool SnowOK=!P.InSpain() || P.ElevationAt(P.Metres)>950.;
    const auto SkyState=U3Sky::Forecast(S.Weather==7 && !SnowOK?3:S.Weather);
    Cloudiness+=Alpha*(SkyState.Cover-Cloudiness);Fog+=Alpha*(SkyState.Haze-Fog);
    Precip+=Alpha*(SkyState.Precipitation-Precip);Water+=Alpha*(SkyState.Surface-Water);
    Dark+=Alpha*(Moon-Dark);
    S.Night=float(Dark);S.Shelter=float(U3Sky::Shelter(P));
    S.Rain=float(Precip*(1.-S.Shelter));S.Wet=float(Water*(1.-S.Shelter));
    const double NightLights=FMath::Max(Dark,double(S.Shelter));
    if(Lamp.IsValid())Lamp->SetIntensity(float(2150.*NightLights));
    if(Tail.IsValid())Tail->SetIntensity(float(18.*NightLights));
    if(Water>.01 || WaterLevel>0 || Roads.Num())Paving(P,float(Water));
    // Only animate light on weather changes, or at 10 Hz while moving.
    // Use the render clock on pause so the preview of a new setting remains live.
    const double Now=P.GetWorld()->GetTimeSeconds();
    if(!First && Now-LastLight<.083)return;
    const double Blend=First?1.:1.-std::exp(-FMath::Clamp(Now-LastLight,.001,.25)*1.3);
    LastLight=Now;
    const double MovingShade=1.-.06*Cloudiness*(1.+FMath::Sin(T*.024)+.22*FMath::Cos(T*.062));
    const double SunPower=FMath::Lerp(57000.,31100.,Golden)*MovingShade*(1.-.858*Cloudiness)*(1.-.945*Dark);
    for(const auto& R:PortraitLights)if(auto* L=R.Light.Get())
        L->SetIntensity(R.DayLux*float((1.-.96*Dark)*(1.-.43*Cloudiness)));
    const FLinearColor Clear=FMath::Lerp(FLinearColor(1.f,.953f,.875f),FLinearColor(1.f,.657f,.352f),float(Golden));
    const FLinearColor LightColor=FMath::Lerp(FMath::Lerp(Clear,FLinearColor(.86f,.91f,1.f),float(.89*Cloudiness)),
        FLinearColor(.29f,.455f,.83f),float(Dark));
    if(auto* Sun=Key.Get()){
        const FRotator Target(-SolarAngle,Venue?-65.:Azimuth,0.);
        const FQuat Aim=FQuat::Slerp(Sun->GetComponentQuat(),Target.Quaternion(),Blend).GetNormalized();
        if(!Aim.Equals(Sun->GetComponentQuat(),1.e-6))Sun->SetWorldRotation(Aim);
        Sun->SetIntensity(FMath::Lerp(Sun->Intensity,float(SunPower),float(Blend)));
        Sun->SetLightColor(FMath::Lerp(Sun->GetLightColor(),LightColor,float(Blend)));
        Sun->SetLightSourceAngle(float(.94+3.25*Cloudiness));
        Sun->SetSpecularScale(float(.68+.48*Water));
        Sun->SetDynamicShadowDistanceMovableLight(float(9200.+4100.*S.Shadows));
    }
    if(auto* C=Cloud.Get()){
        C->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),float(-.171+.54*Cloudiness));
        C->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),float(.0096+.032*Cloudiness));
        C->SetVectorParameterValue(TEXT("Layout_WindControls"),FLinearColor(1.48f,.61f,.17f,.91f));
    }
    if(auto* H=Sky.Get()){
        H->SetSkyLuminanceFactor(FLinearColor(1.05f,1.25f,1.62f)*float(1.-.22*Dark));
        H->SetMieScatteringScale(float(.0027+.006*Fog));
        H->SetAerialPespectiveViewDistanceScale(float(.48+.8*Fog));
    }
    if(auto* F=Fill.Get())F->SetIntensity(float(((P.bHamar || P.InSpain())?3.22:2.69)*(1.+.37*Cloudiness)*(1.-.38*Dark)));
    if(auto* F=Mist.Get()){
        F->SetFogHeightFalloff(.046f);
        F->SetFogDensity(float(InitialFog*.91+.0006+.112*Fog*Fog));
        F->SetStartDistance(float(780.+(P.bLyse?4800.:17900.)*FMath::Pow(1.-Fog,4.)));
        F->SetFogMaxOpacity(float(.48+.514*Fog));
        F->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.51f,.61f,.72f),FLinearColor(.025f,.042f,.105f),float(Dark)));
    }
    auto& PP=P.Cam->PostProcessSettings;
    PP.MotionBlurAmount=S.Blur?.052f:0.f; PP.LensFlareIntensity=0.f; PP.BloomIntensity=.142f;
    PP.AutoExposureSpeedUp=P.bQuickShots?9.f:2.6f;PP.AutoExposureSpeedDown=P.bQuickShots?8.f:1.45f;
    PP.bOverride_AutoExposureMinBrightness=true;PP.AutoExposureMinBrightness=float(2.2+Dark*6.7);
    PP.bOverride_AutoExposureMaxBrightness=true;PP.AutoExposureMaxBrightness=17.f;
    PP.bOverride_ColorGain=true;
    PP.ColorGain=FVector4(1.-.07*Cloudiness-.38*Dark,1.-.02*Cloudiness-.26*Dark,1.+.04*Cloudiness-.05*Dark,1.);
    PP.ColorGainShadows=FVector4(.962,1.018,1.102,1.034);
    PP.ColorGainHighlights=FVector4(1.046,1.012,.956,1.);
    PP.ColorSaturation=FVector4(1.015,1.009,1.027,1.062-.24*Cloudiness);
    PP.ColorContrast=FVector4(1.,1.,1.,1.045-.026*Fog);
    PP.VignetteIntensity=.152f;
    First=false;
}

// Store only marked road vertices and their initial colour. Tile swaps invalidate
// matching sections automatically. A dry road always uses the original values.
void FU3Scene::Paving(ADrivPawn& P,float Wet){
    const int Band=FMath::Clamp(FMath::RoundToInt(Wet*5.f),0,5);
    const double Now=P.GetWorld()->GetTimeSeconds();
    if(Band==WaterLevel && Now<NextWet)return;
    NextWet=Now+.45;
    WaterLevel=Band;
    Roads.RemoveAll([](const SavedRoad& R){return !R.Part.IsValid();});
    TArray<UProceduralMeshComponent*> Parts;
    P.GetComponents(Parts);
    for(auto* Part:Parts){
        if(!Part || (Band && !Part->IsVisible()) || !Part->GetNumSections() || !Part->GetMaterial(0))continue;
        if(Part->GetMaterial(0)->GetFName()!=FName(TEXT("M_DrivGround")))continue;
        bool Changed=false;
        for(int I=0;I<Part->GetNumSections();++I){
            FProcMeshSection* Mesh=Part->GetProcMeshSection(I);
            if(!Mesh || Mesh->ProcVertexBuffer.IsEmpty())continue;
            auto& Buffer=Mesh->ProcVertexBuffer;
            SavedRoad* R=Roads.FindByPredicate([&](const SavedRoad& A){return A.Part.Get()==Part && A.Index==I;});
            if(!R){if(!Band)continue; R=&Roads.AddDefaulted_GetRef();R->Part=Part;R->Index=I;}
            if(R->Buffer!=Buffer.GetData() || R->Size!=Buffer.Num() || !R->Test.Equals(Buffer[0].Position,.01)){
                R->Buffer=Buffer.GetData();R->Size=Buffer.Num();R->Test=Buffer[0].Position;
                R->Strip.Reset();R->WetLevel=0;
                for(int K=0;K<Buffer.Num();++K){
                    auto& Pt=Buffer[K];if(Pt.UV1.X<.985 || Pt.UV1.X>1.015)continue;
                    R->Strip.Add(SavedRoad::Pixel{K,Pt.Color,float(Pt.UV1.Y)});
                }
            }
            if(R->WetLevel==Band)continue;
            for(const auto& V:R->Strip){
                auto& Pt=Buffer[V.Id];
                const float Amount=float(.2*Band*(.69+.21*std::sin(Pt.Position.X*.0016+Pt.Position.Y*.00084)+.10*std::cos(Pt.Position.Y*.0028)));
                const auto C=V.Color;
                Pt.Color=FColor(uint8(C.R*(1.f-.31f*Amount)),uint8(C.G*(1.f-.29f*Amount)),uint8(C.B*(1.f-.23f*Amount)),C.A);
                Pt.UV1.Y=Band?FMath::Clamp(V.Gloss+.59f*Amount,-.2f,.71f):V.Gloss;
            }
            R->WetLevel=Band;Changed|=!R->Strip.IsEmpty();
        }
        if(Changed)Part->MarkRenderStateDirty();
    }
    if(!Band)Roads.Reset();
}

void FU3Scene::Camera(ADrivPawn& P,const FVector& Base,const FVector& Heading,FVector& Rig,FVector& Aim,double& Field){
    auto& S=U3::Get();
    auto& PP=P.Cam->PostProcessSettings;
    PP.AutoExposureBias=float(.26-.27*Cloudiness-1.15*Dark-(P.bHamar?.68:.20)*S.Shelter);
    if(P.IsPhotoTour() || P.bSideShot || P.VistaMode || (P.bShowcase && !P.bQuickShots && !P.CaptureLimit && !P.bBench))return;
    const int View=P.CameraMode;
    const FVector Up=FVector::UpVector,Side=FVector::CrossProduct(Up,Heading).GetSafeNormal();
    const bool Indoor=S.Shelter>.08f;
    const bool PointOfView=View==1 || View==5 || View==8;
    const bool Stable=!S.Motion;
    const double Sign=P.bReturning?-1.:1.;
    const bool Fixed=P.bQuickShots && View==0;
    auto Near=[&](double D){return P.VisualAt(P.Metres+Sign*D);};
    if(View==4){Rig=Near(-3.5)+Up*151.;Aim=Near(1.45)+Up*107.;Field=70.;}
    if(View==5){Rig=Base+Heading*56.+Up*108.;Aim=Near(13.)+Up*86.;Field=87.;}
    if(View==6){Rig=Near(4.4)+Up*114.+Side*(Indoor?0.:39.);Aim=Base+Up*86.;Field=54.;}
    if(View==2){Rig=Near(-8.75)+Up*(Indoor?241.:682.);Aim=Near(2.1)+Up*81.;Field=68.;}
    if(View==7){
        const double Arc=Stable?0.:FMath::Sin(P.Seconds*.19);
        Rig=Near(-4.7)+Up*(181.+Arc*64.)+Side*((Indoor?.25:1.)*(-108.+Arc*65.));
        Aim=Near(1.1)+Up*90.;Field=60.+2.*Arc;
    }
    if(View==8){Rig=Base-Heading*39.+Up*146.;Aim=Near(-14.)+Up*101.;Field=82.;}
    if(Stable && View==0 && !Fixed){Rig=Near(-5.65)+Up*198.;Aim=Near(2.75)+Up*116.;Field=64.;}
    if(!Fixed){
        if(!PointOfView)Rig=Base+(Rig-Base)*FVector(.01*S.Distance,.01*S.Distance,1.);
        Rig.Z+=S.Height;Aim.Z+=S.Height*.4;
        Field=FMath::Clamp(Field+S.Fov+(S.SpeedFeel && !Stable?FMath::SmoothStep(7.,23.,P.Speed)*5.:0.),32.,104.);
        // Ease the rig relative to the bike, never interpolate across a route seek.
        const double Dt=FMath::Clamp(double(P.GetWorld()->GetDeltaSeconds()),.001,.1);
        const bool SafeBlend=OldView>=0 && !Stable && !P.bQuickShots && FVector::DistSquared(Base,PrevBase)<1600.*1600.;
        const double Weight=SafeBlend?1.-std::exp(-Dt*(View==OldView?15.:8.)):1.;
        if(SafeBlend){
            const FVector Advance=Base-PrevBase;
            Rig=FMath::Lerp(PrevEye+Advance,Rig,Weight);
            Aim=FMath::Lerp(PrevAim+Advance,Aim,Weight);
            Field=FMath::Lerp(LastFov,Field,Weight);
        }
        // Most route meshes intentionally have collision disabled. Stay in the
        // lane envelope in tunnels and use a sweep for any authored colliders.
        const double Along=FVector::DotProduct(Rig-Base,Heading)*.01;
        const FVector Ground=Near(Along);
        Rig.Z=FMath::Max(Rig.Z,Ground.Z+68.);
        if(Indoor){
            Rig.Z=FMath::Min(Rig.Z,Ground.Z+265.);
            const double Lat=FVector::DotProduct(Rig-Ground,Side);
            Rig-=Side*(Lat-FMath::Clamp(Lat,-121.,87.));
        }
        FHitResult Hit;
        const FVector Pivot=Base+Up*129.;
        if(!PointOfView && P.GetWorld()->SweepSingleByChannel(Hit,Pivot,Rig,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(13.f),FCollisionQueryParams(SCENE_QUERY_STAT(DrivCamera),false,&P))){
            Rig=Hit.Location+Hit.Normal*14.;
        }
        if(!PointOfView && FVector::DistSquared2D(Rig,Base)<105.*105.)Rig.Z=FMath::Max(Rig.Z,Base.Z+202.);
    }
    PrevEye=Rig;PrevAim=Aim;PrevBase=Base;LastFov=Field;OldView=View;
}
