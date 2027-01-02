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

#include "DrivStreet.inl"
namespace U3Sky
{
struct Front{double Cover,Haze,Precipitation,Surface;};
// Forecast interface. No references to resistance, drag, weather physics or elapsed activity.
static Front Forecast(int32 Type){
    constexpr Front States[]={{.014,.03,0.,0.},{.27,.06,0.,0.},{.87,.13,0.,0.},
       {.72,.24,.32,.61},{.98,.49,1.,1.},{.68,.96,0.,.08},{.23,.12,0.,.96},{.85,.41,.58,.32}};
    return States[FMath::Clamp(Type,0,7)];
}
// All included regions use CET/CEST. The solar model uses UTC directly,
// so a daylight-saving change never jumps the sun by an hour.
static double LocalHour(const FDateTime& Now){
    auto LastSunday=[](int Year,int Month){
        FDateTime Date(Year,Month,31,1,0);
        return Date-FTimespan::FromDays((int(Date.GetDayOfWeek())+1)%7);
    };
    const bool Summer=Now>=LastSunday(Now.GetYear(),3) && Now<LastSunday(Now.GetYear(),10);
    return std::fmod(Now.GetTimeOfDay().GetTotalHours()+(Summer?2.:1.),24.);
}

static void Location(const ADrivPawn* Ride,double& Latitude,double& Longitude){
    Latitude=59.92;Longitude=10.73;
    if(Ride){
        if(Ride->InNetwork() && Ride->Network->French){
            const FString& RegionFR=Ride->Network->Map;
            if(RegionFR==TEXT("paris48")){Latitude=48.87;Longitude=2.33;}
            else if(RegionFR==TEXT("roubaix48")){Latitude=50.5;Longitude=3.17;}
            else if(RegionFR==TEXT("azur48")){Latitude=43.75;Longitude=7.37;}
            else if(RegionFR==TEXT("ventoux48")){Latitude=44.16;Longitude=5.28;}
            else {Latitude=45.16;Longitude=6.26;}
        }
        else if(Ride->InNetwork() && Ride->Network->Id.StartsWith(TEXT("geir-"))){Latitude=62.10;Longitude=7.21;}
        else if(Ride->InNetwork() && Ride->Network->Id.StartsWith(TEXT("troll-"))){Latitude=62.46;Longitude=7.67;}
        else if(Ride->InCalpe()){Latitude=38.66;Longitude=.02;}
        else if(Ride->InSpain()){Latitude=36.77;Longitude=-3.96;}
        else if(Ride->InFlanders()){Latitude=50.81;Longitude=3.66;}
        else if(Ride->bKopparen){Latitude=63.78;Longitude=9.80;}
        else if(Ride->bHamar){Latitude=60.84;Longitude=11.11;}
        else if(Ride->bLyse){Latitude=59.03;Longitude=6.72;}
    }
}
static void SunPosition(const FDateTime& Now,double Latitude,double Longitude,double& Height,double& Azimuth){
    const double H=Now.GetTimeOfDay().GetTotalHours();
    const double Gamma=UE_TWO_PI*(Now.GetDayOfYear()-1.+(H-12.)/24.)/(FDateTime::IsLeapYear(Now.GetYear())?366.:365.);
    const double A=FMath::Cos(Gamma),B=FMath::Sin(Gamma);
    const double C=FMath::Cos(2.*Gamma),D=FMath::Sin(2.*Gamma);
    const double Offset=229.18*(.000075+.001868*A-.032077*B-.014615*C-.040849*D);
    const double Decl=.006918-.399912*A+.070257*B-.006758*C+.000907*D
        -.002697*FMath::Cos(3.*Gamma)+.00148*FMath::Sin(3.*Gamma);
    const double Angle=FMath::DegreesToRadians((H-12.)*15.+Longitude+Offset*.25);
    const double Lat=FMath::DegreesToRadians(Latitude);
    const double Flat=FMath::Cos(Decl)*FMath::Cos(Angle);
    const double Up=FMath::Sin(Lat)*FMath::Sin(Decl)+FMath::Cos(Lat)*Flat;
    const double North=FMath::Cos(Lat)*FMath::Sin(Decl)-FMath::Sin(Lat)*Flat;
    const double East=-FMath::Cos(Decl)*FMath::Sin(Angle);
    Height=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Up,-1.,1.)));
    Azimuth=FMath::RadiansToDegrees(FMath::Atan2(-East,-North));
}

// A single sky mesh follows the eye in translation only. Tops of trees,
// roofs and ridgelines occlude its points through normal depth testing.
static UProceduralMeshComponent* SkyPart(UCameraComponent& View){
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"),nullptr,LOAD_NoWarn);
    if(!Material)return nullptr;
    auto* Part=NewObject<UProceduralMeshComponent>(View.GetOwner());
    Part->SetupAttachment(&View);
    Part->SetAbsolute(false,true,true);
    Part->SetCastShadow(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetMaterial(0,Material);
    return Part;
}
static UProceduralMeshComponent* NightSky(UCameraComponent& View){
    auto* Part=SkyPart(View);
    if(!Part)return nullptr;
    TArray<FVector> V,N;TArray<FColor> Colours;TArray<int32> I;
    FRandomStream Rng(1529341);
    constexpr double Radius=680000.;
    for(int32 J=0;J<940;++J){
        const double Angle=Rng.FRand()*UE_TWO_PI,Pitch=.132+.863*Rng.FRand();
        const double C=FMath::Sqrt(1.-Pitch*Pitch);
        const FVector Axis(C*FMath::Cos(Angle),C*FMath::Sin(Angle),Pitch);
        const FVector Centre=Axis*Radius;
        const double Magnitude=FMath::Square(double(Rng.FRand()));
        const double Width=Radius*(.00041+.00074*Magnitude);
        const FVector R=FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal()*Width;
        const FVector U=FVector::CrossProduct(Axis,R);
        const uint8 L=uint8(178+77*Magnitude);
        const FColor Tint=J%7?FColor(L,L,255):FColor(255,L,uint8(.81*L));
        const int32 K=V.Num();
        V.Append({Centre-R,Centre-U,Centre+R,Centre+U});
        for(int32 M=0;M<4;++M){N.Add(FVector::UpVector);Colours.Add(Tint);}
        I.Append({K,K+1,K+2,K,K+2,K+3});
    }
    Part->CreateMeshSection(0,V,I,N,TArray<FVector2D>(),Colours,TArray<FProcMeshTangent>(),false);
    Part->RegisterComponent();
    return Part;
}
// A curved terminator tracks the projection of the sun on the disc. Like
// the stars, the mesh follows the eye, but keeps its world-space direction.
static void DrawMoon(UProceduralMeshComponent& Part,const U3Moon::Sky& Phase,
                     double SunHeight,double SunYaw){
    const FVector Axis=FRotator(Phase.Altitude,Phase.Bearing,0.).Vector();
    const FVector Sun=FRotator(SunHeight,SunYaw+180.,0.).Vector();
    FVector Bright=(Sun-Axis*FVector::DotProduct(Sun,Axis)).GetSafeNormal();
    if(Bright.IsNearlyZero())Bright=FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal();
    const FVector Across=FVector::CrossProduct(Axis,Bright);
    constexpr double Range=660000.;
    TArray<FVector> V,N;TArray<FColor> Colours;TArray<int32> I;
    for(int32 J=0;J<=32;++J){
        const double Angle=PI*(J/32.-.5);
        const FVector Limb=Bright*(Range*Phase.Radius*FMath::Cos(Angle));
        const FVector Middle=Axis*Range+Across*(Range*Phase.Radius*FMath::Sin(Angle));
        const int32 K=V.Num();
        V.Add(Middle+Limb*(1.-2.*Phase.Fraction));V.Add(Middle+Limb);
        // Face the night key so the lit world material reads as a bright disc.
        N.Add(Axis);N.Add(Axis);
        Colours.Add(FColor(220,226,239));Colours.Add(FColor(250,247,232));
        if(J)I.Append({K-2,K-1,K+1,K-2,K+1,K});
    }
    Part.CreateMeshSection(0,V,I,N,TArray<FVector2D>(),Colours,TArray<FProcMeshTangent>(),false);
}
static double Shelter(const ADrivPawn& P){
    const double D=P.Tour.Active?P.Tour.RingAt(P.Metres,P.bReturning):P.bRing3?P.Metres:-1.;
    auto Tunnel=[D](double A,double B){return FMath::SmoothStep(A-10.,A+5.,D)*(1.-FMath::SmoothStep(B-5.,B+10.,D));};
    if(P.InNetwork() && P.Network->French){
        double Cover=0.;
        for(const auto& M:P.Network->Places)if(M.Kind==TEXT("tunnel") && P.Network->Map==TEXT("azur48"))
            Cover=FMath::Max(Cover,1.-FMath::SmoothStep(11.,25.,FMath::Abs(M.S-P.Metres)));
        return Cover;
    }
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
    if(P.InNetwork() && P.Network->French)S.Load(); // the lobby can start several rides in the same process
    S.Apply();
    P.CameraMode=S.Camera;
    PrepareSky(P,P.Rider.Get());
}
void FU3Scene::PrepareSky(AActor& P,USceneComponent* Anchor){
    Key=P.FindComponentByClass<UDirectionalLightComponent>();
    Sky=P.FindComponentByClass<USkyAtmosphereComponent>();
    Fill=P.FindComponentByClass<USkyLightComponent>();
    Mist=P.FindComponentByClass<UExponentialHeightFogComponent>();
    if(Mist.IsValid())InitialFog=Mist->FogDensity;
    if(auto* C=P.FindComponentByClass<UVolumetricCloudComponent>())Cloud=Cast<UMaterialInstanceDynamic>(C->GetMaterial());
    TArray<UPointLightComponent*> Lights;
    P.GetComponents(Lights);
    for(auto* L:Lights)if(L && L->GetAttachParent()==Anchor && L->LightingChannels.bChannel1)
        PortraitLights.Add(Bounce{L,L->Intensity});
    auto* Beam=NewObject<USpotLightComponent>(&P);
    Beam->SetupAttachment(Anchor);Beam->SetMobility(EComponentMobility::Movable);Beam->SetCastShadows(false);
    Beam->SetRelativeLocationAndRotation(FVector(66,0,89),FRotator(-8.,0.,0.));
    Beam->SetInnerConeAngle(13.f);Beam->SetOuterConeAngle(33.f);Beam->SetAttenuationRadius(2750.f);
    Beam->SetLightColor(FLinearColor(.84f,.93f,1.f));Beam->SetIntensity(0.f);Beam->RegisterComponent();Lamp=Beam;
    auto* Back=NewObject<UPointLightComponent>(&P);
    Back->SetupAttachment(Anchor);Back->SetMobility(EComponentMobility::Movable);
    Back->SetRelativeLocation(FVector(-63,0,73));Back->SetCastShadows(false);
    Back->SetAttenuationRadius(118.f);Back->SetLightColor(FLinearColor(1.f,.019f,.004f));
    Back->SetIntensity(0.f);Back->RegisterComponent();Tail=Back;
}

void FU3Scene::Light(ADrivPawn& P){
    Illuminate(*P.Cam.Get(),P.Seconds,&P);
}
void FU3Scene::Illuminate(UCameraComponent& View,double T,ADrivPawn* Ride){
    auto& S=U3::Get();
    const bool Spain=Ride && Ride->InSpain(),Hamar=Ride && Ride->bHamar;
    const double Dt=Ride?FMath::Clamp(double(View.GetWorld()->GetDeltaSeconds()),.001,.1):.10;
    const double RideDt=FMath::Clamp(T-Last,0.,.25);
    Last=T;
    static constexpr double Presets[]={5.85,6.47,9.1,12.45,15.8,18.,18.675,19.23,23.4};
    if(First || S.Hour!=PreviousHour || PreviousMode!=S.TimeMode)Day=Presets[S.Hour];
    if(S.TimeMode==1)Day=std::fmod(Day+RideDt*S.Multiplier()/3600.,24.);
    const FDateTime UTC=FDateTime::UtcNow();
    if(S.TimeMode==2){
        Day=U3Sky::LocalHour(UTC);
        S.LocalMinutes=FMath::Clamp(int32(Day*60.),0,1439);
    }
    PreviousHour=S.Hour;PreviousMode=S.TimeMode;
    const double Alpha=First?1.:1.-std::exp(-Dt*.79);
    const double Twilight=FMath::Cos((Day-12.55)*PI/12.);
    double Height=(Spain?58.:46.)*Twilight+4.1;
    double Azimuth=143.+(Day-18.)*15.+(Spain?6.:Hamar?-6.:0.);
    const bool LiveSky=S.TimeMode==2 && !(Ride && Ride->InNetwork() && Ride->Network->FrNight && Ride->Network->Map==TEXT("paris48"));
    const int64 Stamp=UTC.ToUnixTimestamp();
    const bool RefreshMoon=LiveSky && (LunarSecond<0 || Stamp/10!=LunarSecond/10);
    if(S.TimeMode==2){
        double Latitude,Longitude;
        U3Sky::Location(Ride,Latitude,Longitude);
        U3Sky::SunPosition(UTC,Latitude,Longitude,Height,Azimuth);
        if(RefreshMoon)Lunar=U3Moon::Observe(double(Stamp),Latitude,Longitude);
    }
    if(Ride && Ride->InNetwork() && Ride->Network->French){
        const auto& NetworkFR=*Ride->Network;
        // Light the Paris finish progressively, independent of test jumps,
        // keeping dusk readable on city walls and out of the pitch-black range.
        if(NetworkFR.FrNight && NetworkFR.Map==TEXT("paris48")){
            const double Evening=FMath::SmoothStep(5.,1090.,T);
            Height=FMath::Lerp(12.,-5.6,Evening);
            Azimuth=FMath::Lerp(144.,162.,Evening);
        }else if(S.TimeMode==0 && S.Hour==5){
            Height=NetworkFR.Map==TEXT("paris48")?19.:
                NetworkFR.Map==TEXT("roubaix48")?15.:NetworkFR.Map==TEXT("azur48")?16.:21.;
        }
    }
    const double Golden=1.-FMath::SmoothStep(6.,28.,Height);
    const double Moon=1.-FMath::SmoothStep(-9.,2.,Height);
    const double SunYaw=Azimuth;
    const double Horizon=FMath::SmoothStep(0.,8.,Lunar.Altitude);
    const double Moonlight=LiveSky?Horizon*Lunar.Fraction:1.;
    // Keep the old art direction for presets and the scripted Paris finish.
    const double Turn=LiveSky?FMath::UnwindDegrees(Lunar.Bearing+180.-Azimuth):180.;
    Azimuth+=Turn*FMath::SmoothStep(.23,.96,Moon);
    const bool Venue=Ride && Ride->bTrack && S.TimeMode!=2;
    // The key also lights the road and atmosphere. Grazing light makes
    // both disappear in city streets. Only the mesh follows true altitude.
    const double LunarRise=LiveSky?FMath::Max(18.,Lunar.Altitude):13.+10.*FMath::SmoothStep(9.,45.,-Height);
    const double SolarAngle=Venue?69.:FMath::Lerp(FMath::Max(.65,Height),LunarRise,Moon);
    const bool SnowOK=!Spain || Ride->ElevationAt(Ride->Metres)>950.;
    const auto SkyState=U3Sky::Forecast(S.Weather==7 && !SnowOK?3:S.Weather);
    Cloudiness+=Alpha*(SkyState.Cover-Cloudiness);Fog+=Alpha*(SkyState.Haze-Fog);
    Precip+=Alpha*(SkyState.Precipitation-Precip);Water+=Alpha*(SkyState.Surface-Water);
    Dark+=Alpha*(Moon-Dark);
    S.Night=float(Dark);S.Shelter=Ride?float(U3Sky::Shelter(*Ride)):0.f;
    S.Rain=float(Precip*(1.-S.Shelter));S.Wet=float(Water*(1.-S.Shelter));
    const double NightLights=FMath::Max(Dark,double(S.Shelter));
    if(Lamp.IsValid())Lamp->SetIntensity(float(3650.*NightLights));
    if(Tail.IsValid())Tail->SetIntensity(float(18.*NightLights));
    if(Ride && (Water>.01 || WaterLevel>0 || Roads.Num()))Paving(*Ride,float(Water));
    // Only animate light on weather changes, or at 10 Hz while moving.
    // Use the render clock on pause so the preview of a new setting remains live.
    const double Now=View.GetWorld()->GetTimeSeconds();
    if(!First && Now-LastLight<.083)return;
    const double Blend=First?1.:1.-std::exp(-FMath::Clamp(Now-LastLight,.001,.25)*1.3);
    LastLight=Now;
    if(Ride && Streets)Streets->Update(*Ride,Ride->VisualAt(Ride->Metres),Dark);
    const double MovingShade=1.-.06*Cloudiness*(1.+FMath::Sin(T*.024)+.22*FMath::Cos(T*.062));
    const bool Starlight=Dark>.74 && Cloudiness<.55 && Fog<.5;
    if(Starlight && !Stars.IsValid())Stars=U3Sky::NightSky(View);
    if(Stars.IsValid() && Stars->IsVisible()!=Starlight)Stars->SetVisibility(Starlight);
    const bool VisibleMoon=LiveSky && Dark>.50 && Lunar.Altitude>.27 &&
        Lunar.Fraction>.002 && Cloudiness<.78 && Fog<.6;
    if(VisibleMoon && !LunarDisc.IsValid()){
        LunarDisc=U3Sky::SkyPart(View);
        if(LunarDisc.IsValid())LunarDisc->RegisterComponent();
    }
    if(auto* DiscMesh=LunarDisc.Get()){
        if(VisibleMoon && (RefreshMoon || !DiscMesh->IsVisible() || !DiscMesh->GetNumSections()))
            U3Sky::DrawMoon(*DiscMesh,Lunar,Height,SunYaw);
        if(DiscMesh->IsVisible()!=VisibleMoon)DiscMesh->SetVisibility(VisibleMoon);
    }
    if(RefreshMoon)LunarSecond=Stamp;
    const double DayPower=FMath::Lerp(57000.,31100.,Golden)*MovingShade*(1.-.858*Cloudiness);
    const double SunPower=FMath::Lerp(DayPower,(2300.+1300.*Moonlight)*(1.-.45*Cloudiness),Dark);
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
        Sun->SetLightSourceAngle(float(FMath::Lerp(.94+3.25*Cloudiness,1.52,Dark)));
        const float Disc=float((LiveSky?1.-FMath::SmoothStep(.0,.23,Moon):1.)*(1.-.96*Cloudiness)*(1.-.85*Fog));
        Sun->SetAtmosphereSunDiskColorScale(FMath::Lerp(FLinearColor::White,
            FLinearColor(.019f,.017f,.012f),float(Dark))*Disc);
        Sun->SetSpecularScale(float(.68+.48*Water));
        Sun->SetDynamicShadowDistanceMovableLight(float(9200.+4100.*S.Shadows));
    }
    // Retain the world-space sun, time and heading. Build the muted
    // overcast sky from optical scattering, including on cooked clients
    // that do not have the engine volumetric cloud instance.
    double HillLight=0.;
    if(Ride && (Ride->IsTryvann() || Ride->bValley || Ride->Tour.Active)){
        double Local=Ride->Metres-(Ride->Tour.Active?Ride->Tour.Climb():Ride->bValley?Ride->Valley.Climb:0.);
        if((Ride->Tour.Active || Ride->bValley) && Local>6012.)Local=5590.+6640.-Local;
        HillLight=FMath::SmoothStep(1700.,2110.,Local)*(1.-Dark);
    }
    if(auto* C=Cloud.Get()){
        C->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),float(-.171+.54*Cloudiness+HillLight*(.085+.043*Cloudiness)));
        C->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),float(.0096+.032*Cloudiness));
        C->SetVectorParameterValue(TEXT("Layout_WindControls"),FLinearColor(1.48f,.61f,.17f,.91f));
    }
    if(auto* H=Sky.Get()){
        H->SetSkyLuminanceFactor(FMath::Lerp(FLinearColor(1.05f,1.25f,1.62f),FLinearColor(.28f,.39f,.66f),float(Dark)));
        H->SetMieScatteringScale(float(.0027+.006*Fog+HillLight*(.0017+.034*Cloudiness*Cloudiness)));
        if(Ride && (Ride->IsTryvann() || Ride->bValley || Ride->Tour.Active)){
            H->SetRayleighScatteringScale(float(.0331*(1.-HillLight*.72*Cloudiness)));
            if(HillLight>.001)H->SetSkyLuminanceFactor(FMath::Lerp(FLinearColor(1.05f,1.25f,1.62f),
                FLinearColor(1.21f,1.30f,1.37f),float(HillLight*(.35+.62*Cloudiness)))*(1.f-.68f*float(Dark)));
        }
        H->SetAerialPespectiveViewDistanceScale(float(.48+.8*Fog+.39*HillLight));
    }
    if(auto* F=Fill.Get())F->SetIntensity(float(((Hamar || Spain)?3.22:2.69)*(1.+.37*Cloudiness)*(1.-.12*Dark)));
    if(auto* F=Mist.Get()){
        F->SetFogHeightFalloff(.046f);
        F->SetFogDensity(float(InitialFog*.91+.0006+.112*Fog*Fog+.0036*HillLight));
        F->SetStartDistance(float(780.+(Ride && Ride->bLyse?4800.:17900.-9700.*HillLight)*FMath::Pow(1.-Fog,4.)));
        F->SetFogMaxOpacity(float(.48+.514*Fog));
        F->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.51f,.61f,.72f),FLinearColor(.025f,.042f,.105f),float(Dark)));
    }
    auto& PP=View.PostProcessSettings;
    PP.MotionBlurAmount=S.Blur?.052f:0.f; PP.LensFlareIntensity=0.f; PP.BloomIntensity=.142f;
    PP.AutoExposureSpeedUp=Ride && Ride->bQuickShots?9.f:2.6f;PP.AutoExposureSpeedDown=Ride && Ride->bQuickShots?8.f:1.45f;
    PP.bOverride_AutoExposureMinBrightness=true;PP.AutoExposureMinBrightness=float(2.2+Dark*5.7);
    PP.bOverride_AutoExposureMaxBrightness=true;PP.AutoExposureMaxBrightness=17.f;
    PP.bOverride_ColorGain=true;
    PP.ColorGain=FVector4(1.-.07*Cloudiness-.38*Dark,1.-.02*Cloudiness-.26*Dark,1.+.04*Cloudiness-.05*Dark,1.);
    PP.ColorGainShadows=FVector4(.962,1.018,1.102,1.034);
    PP.ColorGainHighlights=FVector4(1.046,1.012,.956,1.);
    PP.ColorSaturation=FVector4(1.015,1.009,1.027,1.062-.24*Cloudiness);
    if(Ride && (Ride->IsTryvann() || Ride->bValley || Ride->Tour.Active)){
        double S50=Ride->Metres-(Ride->Tour.Active?Ride->Tour.Climb():Ride->bValley?Ride->Valley.Climb:0.);
        if(Ride->Tour.Active && S50>6012.)S50=5590.+6640.-S50;
        const double W50=FMath::SmoothStep(1780.,2140.,S50);
        PP.ColorSaturation=FVector4(1.015-.022*W50,1.009-.018*W50,1.027-.048*W50,1.062-.24*Cloudiness-W50*(.139-.081*Cloudiness));
        PP.ColorGainShadows=FVector4(.987+.016*W50,1.019-.012*W50,1.083-.073*W50,1.05-.031*W50);
    }
    PP.ColorContrast=FVector4(1.,1.,1.,1.045-.026*Fog);
    if(Ride && (Ride->IsTryvann() || Ride->bValley || Ride->Tour.Active)){
        PP.bOverride_AmbientOcclusionQuality=true;
        PP.AmbientOcclusionQuality=float(50.+30.*HillLight);
        PP.AmbientOcclusionIntensity=float(.91+.17*HillLight);
        PP.AmbientOcclusionRadius=float(72.+21.*HillLight);
    }
    if(!Ride)PP.AutoExposureBias=float(.26-.80*Dark);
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
    PP.AutoExposureBias=float(.26-.27*Cloudiness-.80*Dark-(P.bHamar?.68:.20)*S.Shelter);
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
