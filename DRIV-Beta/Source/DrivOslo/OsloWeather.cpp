#include "OsloWeather.h"
#include "U3Settings.h"
#include "DrivGameMode.h"
#include "DrivStreetShape.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Canvas.h"
#include "Engine/Scene.h"
#include "CanvasItem.h"
#include "ProceduralMeshComponent.h"
#include "OsloLife.inl"

namespace OsloClimate
{
// These are the original, already assembled road sections. UV1.x is the
// asphalt mask and UV1.y controls specular roughness. Modify in place
// before the first render. No second set of terrain meshes, no decals.
static void Surface(ADrivPawn& P,int Season,int Weather)
{
    const bool Wet=Weather==1 || Weather==3;
    if(!Wet && !Season)return;
    TArray<UProceduralMeshComponent*> Parts;
    P.GetComponents<UProceduralMeshComponent>(Parts);
    const FName GroundName(TEXT("M_DrivGround")), CanopyName(TEXT("M_DrivCanopy"));
    auto Byte=[](double A){return uint8(FMath::Clamp(A,0.,255.));};
    for(auto* Part:Parts){
        if(!Part || !Part->GetNumSections())continue;
        auto* Material=Part->GetMaterial(0);
        if(!Material)continue;
        const bool Ground=Material->GetFName()==GroundName;
        const bool Canopy=Material->GetFName()==CanopyName;
        if(!Ground && !(Season && Canopy))continue;
        bool Changed=false;
        for(int32 K=0;K<Part->GetNumSections();++K){
            auto* Mesh=Part->GetProcMeshSection(K);
            if(!Mesh)continue;
            for(auto& Pt:Mesh->ProcVertexBuffer){
                FColor& C=Pt.Color;
                if(Ground && Pt.UV1.X>.98){
                    if(!Wet)continue;
                    const double Run=.5+.29*std::sin(Pt.Position.X*.0015+Pt.Position.Y*.0008)
                                       +.21*std::cos(Pt.Position.Y*.0039-Pt.Position.X*.0018);
                    const double Damp=(Weather==1?1.:.67)*(.62+.38*Run);
                    Pt.UV1.Y=FMath::Clamp(Pt.UV1.Y+.55*Damp,-.2,.65);
                    C=FColor(Byte(C.R*(1.-.33*Damp)),Byte(C.G*(1.-.30*Damp)),Byte(C.B*(1.-.23*Damp)),C.A);
                    Changed=true;
                    continue;
                }
                if(!Season || (Ground && C.A>2) || C.B>C.G+9 || C.R>C.G+32)continue;
                if(Season==2){
                    const double Light=Canopy?.59+.30*C.A/255.:.93;
                    const double Gleam=.63*C.G+132.;
                    C=FColor(Byte(Light*Gleam),Byte(Light*(Gleam+8)),Byte(Light*(Gleam+17)),C.A);
                }else if(Season==1){
                    const double Birch=Canopy && Pt.UV0.Y>.25 && Pt.UV0.Y<.5?1.:.27;
                    const double Gold=.62+.19*std::cos(Pt.Position.X*.0009)+.19*std::sin(Pt.Position.Y*.00062);
                    C=FColor(Byte(C.R*(1.-Birch)+Birch*C.G*(1.19+.55*Gold)),Byte(C.G*(1.-Birch*.42*Gold)),
                             Byte(C.B*(1.-Birch*.46)),C.A);
                }else{
                    C=FColor(Byte(C.R*1.09),Byte(C.G*1.17),Byte(C.B*1.04),C.A);
                }
                Changed=true;
            }
        }
        if(Changed)Part->MarkRenderStateDirty();
    }
}
}

void FOsloWeather::Setup(ADrivPawn& P)
{
    if(Active || P.bTrack || P.bKopparen || P.bLyse || P.RouteLength()<100.)return;
    Active=true;
    Dawn=Dawn || P.bDawn;
    Sun=P.FindComponentByClass<UDirectionalLightComponent>();
    Fog=P.FindComponentByClass<UExponentialHeightFogComponent>();
    if(Sun.IsValid())SunPower=Sun->Intensity;
    if(auto* Layer=P.FindComponentByClass<UVolumetricCloudComponent>())
        Cloud=Cast<UMaterialInstanceDynamic>(Layer->GetMaterial());
    OsloClimate::Surface(P,Season,Weather);
    if(auto* Colour=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"))){
        for(int I=0;I<OsloLife::Total;++I){
            auto* M=NewObject<UProceduralMeshComponent>(&P);
            M->SetupAttachment(P.GetRootComponent());
            M->SetMobility(EComponentMobility::Movable);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetCanEverAffectNavigation(false);
            M->SetVisibility(false);
            M->SetCastShadow(I<OsloLife::Plane);
            M->SetMaterial(0,Colour);
            M->RegisterComponent();
            Extras.Add(M);
        }
    }
    Tick(P,0.);
}

void FOsloWeather::Tick(ADrivPawn& P,double Dt)
{
    if(!Active || P.RouteLength()<100.)return;
    const double T=P.Seconds,S=P.Metres;
    const bool Seek=T<LastClock || std::abs(T-LastClock)>2. || std::abs(S-LastS)>55.;
    if(!Seek && LastClock==T && LastS==S)return;
    if(Seek){
        NextLight=NextPose=-1.;LastHorn=T-50.;HornUntil=-1.;AudioHorn=0.;
        FlightStart[0]=FlightStart[1]=-1.;
    }
    LastClock=T; LastS=S;
    const double Ring=OsloLife::RingStation(P,S);
    Indoors=(Ring>6478. && Ring<6972.) || (Ring>10320. && Ring<11568.);
    const FVector Forward=(P.At(S+2.)-P.At(S-2.)).GetSafeNormal2D()*(P.bReturning?-1.:1.);
    const double WindBearing=1.06+.29*std::sin(T*.008);
    const FVector WindAxis(std::cos(WindBearing),std::sin(WindBearing),0.);
    const double Squall=.5+.32*std::sin(T*.028+S*.00032)+.18*std::sin(T*.074+S*.00013);
    const double Front=Weather==3?FMath::SmoothStep(.36,.77,Squall):(Weather==1?1.:0.);
    Rain=Indoors?0.:Front;
    Mist=Weather==2?.9+.10*std::cos(T*.037):.42*Front;
    const double Speed=Indoors?.15:((Weather?.98:0.)+1.7*Front+1.35)*
        (.92+.16*std::cos(T*.133)+.06*std::sin(T*.88));
    const double Factor=Seek?1.:1.-std::exp(-FMath::Max(0.,Dt)*1.9);
    Headwind+=Factor*(Speed*FVector::DotProduct(Forward,WindAxis)-Headwind);
    Crosswind=Speed*FVector::CrossProduct(Forward,WindAxis).Z;
    if(!P.Visuals && T>=NextLight){
        NextLight=T+.36;
        const double Cover=FMath::Max(Front,.73*Mist);
        if(Sun.IsValid() && Weather){
            Sun->SetIntensity(float(SunPower*(1.-Cover*.69)));
            Sun->SetLightSourceAngle(float(1.18+Cover*3.8));
            Sun->SetSpecularScale(float(.59+.58*Front));
        }
        if(Cloud.IsValid() && Weather){
            Cloud->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),float(-.105+.43*Cover));
            Cloud->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),float(.0124+.025*Cover));
        }
        if(Fog.IsValid() && (Dawn || Weather || Season==2)){
            const double Haze=FMath::Max(Dawn?.125:Season==2?.11:0.,Mist);
            Fog->SetFogHeightFalloff(.042f);
            Fog->SetFogDensity(float(.0031+.101*Haze*Haze+.017*Haze));
            Fog->SetStartDistance(float(1250.+35500.*std::pow(1.-Haze,5.)));
            Fog->SetFogMaxOpacity(float(.54+.449*Haze));
            Fog->SetFogInscatteringColor(Dawn && Cover<.31?FLinearColor(.76,.52,.44):FLinearColor(.53,.63,.73));
        }
        if(P.Cam && (Weather || Season)){
            auto& PP=P.Cam->PostProcessSettings;
            PP.ColorSaturation=FVector4(1.025,1.01,1.03,(Season==2?.89:1.135)-.23*Cover);
            PP.ColorContrast=FVector4(1.,1.,1.,1.02+.036*Front);
            PP.AutoExposureBias=float(.235-.42*Front+.102*Mist);
            PP.bOverride_ColorGain=true;
            PP.ColorGain=FVector4(1.-.105*Cover,1.-.035*Cover,1.+.065*Cover,1.);
        }
    }
    if(T>=NextPose && Extras.Num()==OsloLife::Total){
        NextPose=T+1./24.;
        Street(P,T);
    }
}

#include "OsloRain.inl"
