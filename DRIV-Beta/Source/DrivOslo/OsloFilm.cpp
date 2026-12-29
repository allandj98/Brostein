#include "OsloJournal.h"
#include "DrivGameMode.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace OsloFilm
{
using Frame=FOsloJournal::Moment;
constexpr double Shot=4.,Duration=3.*Shot;

// A jump from the debug controls, a new session or a long gap in the
// trainer stream must never turn into a cross-town flight through buildings.
static bool Joined(const Frame& A,const Frame& B)
{
    const double Dt=B.Clock-A.Clock;
    const double MaxStep=2.5+Dt*(6.+FMath::Max(A.Velocity,B.Velocity));
    return Dt>.001 && Dt<1.8 && B.Travel>=A.Travel-.03 &&
           FVector::DistSquared(A.Point,B.Point)<FMath::Square(100.*MaxStep);
}

static int Before(const TArray<Frame>& Frames,double Clock)
{
    int A=0,B=Frames.Num()-1;
    while(B>A+1){
        const int M=A+(B-A)/2;
        if(Frames[M].Clock<=Clock)A=M;else B=M;
    }
    return A;
}

static void Cut(ADrivPawn& P)
{
    if(auto* PC=Cast<APlayerController>(P.GetController()))
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}

// Recorded forward directions provide Hermite tangents through tight turns.
// Clamp tangent length to prevent overshooting a braking rider at a stop.
static FVector Between(const Frame& A,const Frame& B,double T)
{
    const double Dt=B.Clock-A.Clock;
    const FVector D=B.Point-A.Point;
    const double Limit=1.37*D.Size();
    const FVector U=A.Angle.Vector()*FMath::Clamp(A.Velocity*100.*Dt,0.,Limit);
    const FVector V=B.Angle.Vector()*FMath::Clamp(B.Velocity*100.*Dt,0.,Limit);
    return A.Point+D*(T*T*(3.-2.*T))+U*(T*(1.-T)*(1.-T))-V*(T*T*(1.-T));
}

static double Turn(const Frame& A,const Frame& B)
{
    const double Dt=B.Clock-A.Clock;
    const double Expected=FMath::Max(0.,(A.Cadence+B.Cadence)*Dt/120.);
    const double Gap=B.Cycle-A.Cycle;
    return FMath::Max(0.,Gap+std::round(Expected-Gap));
}

// The large tours stream separate valleys. Only swap render visibility.
// Do not feed historical time to traffic, lap detection or the trainer.
static void Landscape(ADrivPawn& P,double Station,bool Back)
{
    auto Show=[](USceneComponent* C,bool Visible){
        if(C && C->IsVisible()!=Visible)C->SetVisibility(Visible,true);
    };
    if(P.Tour.Active){
        auto& Tour=P.Tour;
        const bool South=Tour.Special && Station<16720.;
        const bool City=!South && Tour.RingAt(Station,Back)>=0.;
        const bool Hill=!South && !City && !Back && Station>Tour.Climb()-810. && Station<Tour.Climb()+13040.;
        for(const auto& C:Tour.West.Summit)Show(C.Get(),Hill);
        Show(Tour.West.ValleyRoot.Get(),!South && !City && !Hill);
        Show(Tour.East.ValleyRoot.Get(),City);
        Show(Tour.South.ValleyRoot.Get(),South);
    }else if(P.bValley){
        const bool Hill=Station>P.Valley.Climb-833.;
        for(const auto& C:P.Valley.Summit)Show(C.Get(),Hill);
        Show(P.Valley.ValleyRoot.Get(),!Hill);
    }
}
}

void FOsloJournal::StartReel(ADrivPawn& P)
{
    if(Reel>=0. || Samples.Num()<6 || !P.Rider || !P.Cam || P.GroupRide.Active())return;
    P.bPausedRide=true;
    LiveCamera=P.Cam->GetComponentTransform();
    LiveField=P.Cam->FieldOfView;
    LiveRider=P.Rider->GetComponentTransform();
    LiveVisible=!P.Rider->bHiddenInGame;
    // Pick a sustained effort rather than a one-sample sensor spike,
    // the highest moving view and the latest recorded run-in.
    double BestPower=-1.,BestAltitude=-1.e12;
    int Effort=0,Scenery=0;
    for(int I=0;I<Samples.Num();++I){
        const Moment& M=Samples[I];
        const int Left=FMath::Max(0,I-1),Right=FMath::Min(I+1,Samples.Num()-1);
        const double Watts=.50*M.Watts+.25*(Samples[Left].Watts+Samples[Right].Watts);
        if(Watts>BestPower){BestPower=Watts;Effort=I;}
        const double Altitude=M.Point.Z+(M.Velocity>.6?120.:0.);
        if(Altitude>BestAltitude){BestAltitude=Altitude;Scenery=I;}
    }
    const double First=Samples[0].Clock,Last=Samples.Last().Clock;
    const double Span=FMath::Max(0.,Last-First);
    const double Window=FMath::Min(3.,Span);
    Cuts[0]=FMath::Clamp(Samples[Effort].Clock-.61*Window,First,Last-Window);
    Cuts[1]=FMath::Clamp(Samples[Scenery].Clock-.73*Window,First,Last-Window);
    Cuts[2]=Last-Window;
    for(UProceduralMeshComponent* Other:P.Pacers)if(Other)Other->SetVisibility(false);
    if(Ghost.IsValid())Ghost->SetVisibility(false);
    Reel=0.;ClipIndex=0;
    OsloFilm::Cut(P);
    PlayReel(P,0.);
}

void FOsloJournal::PlayReel(ADrivPawn& P,double Dt)
{
    if(Reel<0.)return;
    Reel+=FMath::Max(0.,Dt);
    if(Reel>=OsloFilm::Duration || Samples.Num()<2 || !P.bPausedRide){
        FinishReel(P);return;
    }
    const int Chapter=FMath::Clamp(int(Reel/OsloFilm::Shot),0,2);
    if(Chapter!=ClipIndex)OsloFilm::Cut(P);
    ClipIndex=Chapter;
    const double U=Reel/OsloFilm::Shot-Chapter;
    const double Ease=U*U*(3.-2.*U);
    const double Window=FMath::Clamp(Samples.Last().Clock-Samples[0].Clock,0.,3.);
    // Slight slow motion with gentle ease into each camera move.
    const double Clock=Cuts[Chapter]+Window*(.82*U+.18*Ease);
    const int I=OsloFilm::Before(Samples,Clock);
    const Moment& A=Samples[I];
    const Moment& B=Samples[I+1];
    const bool Smooth=OsloFilm::Joined(A,B);
    const double T=Smooth?FMath::Clamp((Clock-A.Clock)/(B.Clock-A.Clock),0.,1.):0.;
    const FVector Point=OsloFilm::Between(A,B,T);
    const FQuat Heading=FQuat::Slerp(A.Angle.Quaternion(),B.Angle.Quaternion(),T).GetNormalized();
    const double Cycle=FMath::Frac(A.Cycle+OsloFilm::Turn(A,B)*T);
    const double Travel=FMath::Lerp(A.Travel,B.Travel,T);
    ClipWatts=FMath::Lerp(A.Watts,B.Watts,T);
    ClipVelocity=FMath::Lerp(A.Velocity,B.Velocity,T);
    const Moment& Active=T<.5?A:B;
    OsloFilm::Landscape(P,Active.Station,Active.Return);
    const FVector Forward=Heading.GetForwardVector();
    const FVector Up=FVector::UpVector;
    const FVector Right=FVector::CrossProduct(Up,Forward).GetSafeNormal();
    const double TurnAngle=FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(A.Angle.Yaw,B.Angle.Yaw));
    const double Radius=FMath::Max(.25,(B.Point-A.Point).Size()*.01);
    const float Steer=Smooth?float(FMath::Clamp(1.028*TurnAngle/Radius,-.14,.14)):0.f;
    const float Stand=float(FMath::SmoothStep(535.,870.,ClipWatts));
    // Use the actual equipped rider mesh. Only the render buffers, camera
    // and transform change; the paused bike keeps its elapsed time,
    // Metres, Distance, power, cadence, live input and rolling resistance.
    auto& Buffers=P.HeroBuffers;
    Buffers.Sample(Cycle,Travel,Stand,Steer);
    const TArray<FProcMeshTangent> Tangents;
    for(int J=0;J<2;++J)
        P.Rider->UpdateMeshSection(J,Buffers.Positions[J],Buffers.Normals[J],
            Buffers.UVs[J],Buffers.Kit[0][J],Tangents);
    P.Rider->SetWorldLocationAndRotation(Point,Heading);
    P.Rider->SetHiddenInGame(false);

    // Never place a camera on the far side of a barrier. In a tunnel,
    // shorten the jib arm and keep it below the ceiling and gantries.
    const bool Narrow=P.Tour.Active?P.Tour.InTraffic(Active.Station,Active.Return):
                      P.bRing3 || P.bFree;
    const double Space=Narrow?.66:1.;
    const double Swing=FMath::Clamp(1.-std::abs(TurnAngle)*1.22,.56,1.);
    FVector Eye,Aim;
    double Fov;
    if(Chapter==0){
        // Sprint. Low three-quarter tracking shot moving toward the crank.
        Eye=Point+Forward*((313.-235.*Ease)*Swing)-Right*(Space*(126.+91.*Ease))+Up*(65.+43.*Ease);
        Aim=Point+Up*(91.+4.*Ease)+Forward*(18.-14.*Ease);
        Fov=57.+10.*Ease+(Narrow?14.:0.);
    }else if(Chapter==1){
        // Scenic pullback. Reveal the road over the shoulder on the crest.
        Eye=Point-Forward*((405.+355.*Ease)*Swing)-Right*(Space*(111.-76.*Ease))
                 +Up*(Narrow?188.+111.*Ease:246.+456.*Ease);
        Aim=Point+Up*97.+Forward*(63.+283.*Ease);
        Fov=63.+10.*Ease;
    }else{
        // Run-in. Settle into a rear chase as the rider catches the camera.
        Eye=Point-Forward*((165.+277.*Ease)*Swing)-Right*(Space*(215.-203.*Ease))+Up*(108.+77.*Ease);
        Aim=Point+Up*93.+Forward*(8.+95.*Ease);
        Fov=62.+4.*Ease+(Narrow?8.*(1.-Ease):0.);
    }
    P.Cam->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
    P.Cam->SetFieldOfView(float(Fov));
}

void FOsloJournal::FinishReel(ADrivPawn& P)
{
    if(Reel<0.)return;
    Reel=-1.;
    if(P.Tour.Active)P.Tour.Current=-1;
    if(P.bValley)P.Valley.bAtSummit=!(P.Metres>P.Valley.Climb-833.);
    P.Animate(false);
    P.Pose();
    P.Rider->SetWorldTransform(LiveRider);
    P.Rider->SetHiddenInGame(!LiveVisible);
    P.Cam->SetWorldTransform(LiveCamera);
    P.Cam->SetFieldOfView(LiveField);
    OsloFilm::Cut(P);
}
