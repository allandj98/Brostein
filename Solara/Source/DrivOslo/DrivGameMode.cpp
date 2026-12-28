#include "DrivGameMode.h"
#include "DrivManual.h"
#include "DrivScenery.h"
#include "DrivRoadFrame.h"
#include "DrivPhotoFrame.h"
#include "DrivAutumn.h"
#include "Camera/CameraComponent.h"
#include "Common/UdpSocketBuilder.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

ADrivGameMode::ADrivGameMode()
{
    DefaultPawnClass = ADrivPawn::StaticClass();
    HUDClass = ADrivHUD::StaticClass();
}

ADrivPawn::ADrivPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    Land = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Holmenkollen"));
    Autumn = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Birches"));
    Autumn->SetupAttachment(GetRootComponent());
    Autumn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rider = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("DrivCyclist"));
    Cam = CreateDefaultSubobject<UCameraComponent>(TEXT("Follow"));
    Land->SetupAttachment(GetRootComponent());
    Rider->SetupAttachment(GetRootComponent());
    Cam->SetupAttachment(GetRootComponent());
    Land->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Cam->bUsePawnControlRotation = false;
    Cam->bConstrainAspectRatio = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationPitch = false;
    bUseControllerRotationRoll = false;
}

void ADrivPawn::BeginPlay()
{
    Super::BeginPlay();
    SetActorTransform(FTransform::Identity);
    Session.Init(Mass);
    bSensorOnly=FParse::Param(FCommandLine::Get(),TEXT("DrivSensorOnly"));
    LoadCatalog();
    FParse::Value(FCommandLine::Get(),TEXT("Solara="),RouteId);
    RouteId=FMath::Clamp(RouteId,0,FSolernaGraph::Free+9);
    IslandMenu=RouteId>=FSolernaGraph::Free;
    if (!ReadData())
    {
        UE_LOG(LogTemp, Error, TEXT("DRIV: Missing or invalid route or animation in Content/DrivData"));
        Session.Fail(TEXT("Ugyldig rute eller rytterfil."));
        return;
    }
    AddLighting();

    UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    if (Paint)
    {
        UMaterialInterface* Ground = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
        Land->SetMaterial(0, Ground ? Ground : Paint);
        Autumn->SetMaterial(0, Paint);
        // The alpha channel identifies a surface on this rider only.
        // Keep the authored palette as the fallback when content is missing.
        UMaterialInterface* LocalPaint=Paint;
        if(Hero.Style.Enabled && Hero.Style.Persona==1 &&
            !FParse::Param(FCommandLine::Get(),TEXT("DrivBasicPaint")))
        {
            UMaterialInterface* Surface=LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/DrivMaterials/M_DrivAllan.M_DrivAllan"),nullptr,LOAD_NoWarn);
            if(Surface) LocalPaint=Surface;
            UE_LOG(LogTemp,Display,TEXT("DRIV: Allan surface %s"),Surface?TEXT("active"):TEXT("fallback"));
        }
        Rider->SetMaterial(0, LocalPaint);
        if(Hero.Style.Enabled) Rider->SetMaterial(1, LocalPaint);
        PaintMat = Paint;
        RockMat = Ground ? Ground : Paint;
        bMaterialReady = true;
    }
    if(!SetRoute(RouteId)) { UE_LOG(LogTemp,Error,TEXT("SOLARA: %s"),*TourError); Session.Fail(*TourError); return; }
    Dress(false);
    if (bSensorOnly) Power=DemoWatts=0.;
    if(IsRunningGame() && FParse::Param(FCommandLine::Get(),TEXT("SolernaCheck")))
    {
        CheckIsland();
        return;
    }
    if(IsRunningGame() && FParse::Param(FCommandLine::Get(),TEXT("FtpCheck")))
    {
        CheckFtp();
        return;
    }
    // Exercise the shipping simulation and scenery loader without opening the
    // trainer socket, overriding the user's saved preferences or rendering.
    if(IsRunningGame() && FParse::Param(FCommandLine::Get(),TEXT("SolaraCheck")))
    {
        bool Ok=bMaterialReady && RockMat!=PaintMat;
        for(int32 Id=1;Id<=9;++Id)
        {
            if(!SetRoute(Id)) { Ok=false; break; }
            Kit=(Id-1)%6; Helmet=Id%4; BikePaint=Id%3; Complexion=Id%5;
            Dress(false); bGarage=true; Animate(false); Pose(); bGarage=false;
            bPausedRide=false;
            bool Half=false;
            for(int32 I=0;I<900000 && !bFinished;++I)
            {
                MoveRide(1./60.);
                if(!Half && Metres>=.5*CourseLength())
                {
                    Half=true;
                    Animate(false); Pose();
                }
            }
            Animate(false); Pose();
            const bool Good=bFinished && bPausedRide && FMath::Abs(Climbing-Tours[Id].Ascent)<.5
                && FMath::Abs(Seconds-Tours[Id].Hours*3600.)<1. && FMath::Abs(NPower-220.)<.01;
            Ok=Ok && Good;
            UE_LOG(LogTemp,Display,TEXT("SOLARA TEST %d %s %.3f s %.1f km %.2f hm %.1f W"),
                Id,Good?TEXT("PASS"):TEXT("FAIL"),Seconds,Distance*.001,Climbing,NPower);
        }
        UE_LOG(LogTemp,Display,TEXT("SOLARA CHECK %s"),Ok?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
        return;
    }
    // Optional headless review. Never attach to a trainer during captures.
    bFtpPreview=IsRunningGame() && RouteId==FtpHill::Id && FParse::Param(FCommandLine::Get(),TEXT("FtpPreview"));
    bBatchPhotos = bFtpPreview || (IsRunningGame() && FParse::Param(FCommandLine::Get(),TEXT("DrivPhotoTour")));
    bShowcase = bBatchPhotos && RouteId>0 && FParse::Param(FCommandLine::Get(),TEXT("SolaraShowcase"));
    if (!bBatchPhotos)
    {
        if (DrivManualWatts()<0)
        {
            Socket = FUdpSocketBuilder(TEXT("DrivLocal")).AsNonBlocking()
                .BoundToAddress(FIPv4Address::InternalLoopback).BoundToPort(47639);
            if (!Socket) UE_LOG(LogTemp, Warning, TEXT("DRIV: 127.0.0.1:47639 unavailable, demo only."));
        }
    }
    if (Session.IsOpen() && bSensorOnly && !Socket)
    {
        Session.Fail(TEXT("Rulleporten er opptatt. Lukk andre DRIV-vinduer og start igjen."));
        return;
    }
    bDataReady = true;
    bAtlas=!Session.IsOpen() && RouteId>0 && !bBatchPhotos && !FParse::Param(FCommandLine::Get(),TEXT("RideNow"));
    if (bBatchPhotos)
    {
        UE_LOG(LogTemp, Display, TEXT("DRIV: Photo tour ready, %d route samples, %d cyclist vertices."), Path.Num(), NumVerts);
        UpdatePhotos(0.f,true);
    }
    else StartForest();
}

void ADrivPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    bPausedRide = true;
    LastSent = -100.;
    if (Socket)
    {
        ReadDevice();
        Socket->Close();
        if (ISocketSubsystem* Subsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
            Subsystem->DestroySocket(Socket);
        Socket = nullptr;
    }
    StopForest();
    Traffic.Reset(*this);
    if (!Dock.bExiting) Session.SaveTotals(true);
    Super::EndPlay(Reason);
}

bool ADrivPawn::ReadData()
{
    const FString Dir = FPaths::ProjectContentDir() / TEXT("DrivData");
    Hero.Style.Read();
    if(Hero.Style.Enabled)
    {
        // The launcher uses the same full-detail rig and kit as Oslo.
        // Direct launches still use the original Solara garage below.
        if(!FFileHelper::LoadFileToArray(HeroMotion, *(Dir / TEXT("hero.drv"))) ||
           !Hero.Build(HeroMotion.GetData(),HeroMotion.Num(),false) || !Hero.Style.Enabled)
            return false;
        NumVerts=int32(Hero.Clip.Verts);
        NumFrames=int32(Hero.Clip.Frames);
        return true;
    }
    TArray<uint8> Data;
    if (!FFileHelper::LoadFileToArray(Data, *(Dir / TEXT("rider.drv"))) ||
        Data.Num()<12 || FMemory::Memcmp(Data.GetData(),"DRV1",4)!=0) return false;
    const uint8* Raw = Data.GetData();
    FMemory::Memcpy(&NumVerts,Raw+4,4);
    FMemory::Memcpy(&NumFrames,Raw+8,4);
    if (NumVerts<3 || NumVerts>180000 || NumVerts%3!=0 || NumFrames<2 || NumFrames>96 ||
        Data.Num()!=12+NumVerts*(3+6*NumFrames)) return false;
    Positions.SetNumUninitialized(NumVerts);
    Normals.SetNumUninitialized(NumVerts);
    Colours.Reserve(NumVerts);
    Indices.Reserve(NumVerts);
    for (int32 I=0; I<NumVerts; ++I)
    {
        const uint8* C = Raw + 12 + I*3;
        Colours.Add(FColor(C[0],C[1],C[2],255));
        Indices.Add(I);
    }
    Animation.SetNumUninitialized(NumFrames*NumVerts);
    Raw += 12 + NumVerts*3;
    for (FVector3f& V : Animation)
    {
        int16 XYZ[3];
        FMemory::Memcpy(XYZ, Raw, 6);
        V = FVector3f(XYZ[0]*.01f, XYZ[1]*.01f, XYZ[2]*.01f);
        Raw += 6;
    }
    Original=Colours;
    // Weld matching points of the jersey and body only for shading. Corners
    // of the fork, wheels and glasses keep their crisp manufactured edges.
    if(NumVerts==59064)
    {
        TMap<FIntVector,int32> Map;
        SmoothGroup.Init(-1, NumVerts);
        for(int32 I=24114; I<NumVerts; ++I)
        {
            if(I>=32826 && I<36768) continue;
            const FVector3f V=Animation[I]*50.f;
            const FIntVector Key(FMath::RoundToInt32(V.X),FMath::RoundToInt32(V.Y),FMath::RoundToInt32(V.Z));
            const int32 Slot=Map.Num();
            SmoothGroup[I]=Map.FindOrAdd(Key,Slot);
        }
        WeightedNormals.SetNumZeroed(Map.Num());
    }
    return true;
}

void ADrivPawn::Animate(bool bFirst)
{
    if(Hero.Style.Enabled)
    {
        const float Steer=float(FMath::Clamp(Curvature(Metres)*1.028,-.14,.14));
        Hero.Style.SetPower(Power,Hero.Kit[0],bFirst?1.:GetWorld()->GetDeltaSeconds());
        Hero.Sample(Phase,Distance,float(HeroEffort.Stance(0)),Steer,&HeroEffort.Body);
        const TArray<FProcMeshTangent> EmptyTangents;
        for(int32 Section=0;Section<2;++Section)
        {
            if(bFirst) Rider->CreateMeshSection(Section,Hero.Positions[Section],Hero.Indices[Section],
                Hero.Normals[Section],Hero.UVs[Section],Hero.Kit[0][Section],EmptyTangents,false);
            else Rider->UpdateMeshSection(Section,Hero.Positions[Section],Hero.Normals[Section],
                Hero.UVs[Section],Hero.Kit[0][Section],EmptyTangents);
        }
        return;
    }
    const double Frame = bGarage ? 13.*NumFrames/32. : Phase*NumFrames;
    const int32 K = FMath::FloorToInt32(Frame);
    const FVector3f* A = Animation.GetData() + (K%NumFrames)*NumVerts;
    const FVector3f* B = Animation.GetData() + ((K+1)%NumFrames)*NumVerts;
    const float Alpha = float(Frame-K);
    // Frame zero contains two equal wheel meshes. Their rotation must follow
    // the road, including coasting downhill at zero cadence.
    constexpr int32 WheelVertices = 7152;
    const int32 Articulated = (NumVerts==59064) ? 2*WheelVertices : 0;
    const double Theta = Distance/.35;
    const double S = FMath::Sin(Theta), C = FMath::Cos(Theta);
    for (int32 I=0; I<Articulated; ++I)
    {
        const FVector3f& P = Animation[I];
        const double HubX = (I<WheelVertices) ? -51.4 : 51.4;
        const double X = P.X-HubX, Z = P.Z-35.;
        Positions[I] = FVector(HubX+X*C+Z*S, P.Y, 35.+Z*C-X*S);
    }
    for (int32 I=Articulated; I<NumVerts; ++I) Positions[I] = FVector(A[I]+(B[I]-A[I])*Alpha);
    for (int32 I=0; I<NumVerts; I+=3)
    {
        const FVector N = FVector::CrossProduct(Positions[I+2]-Positions[I], Positions[I+1]-Positions[I]).GetSafeNormal();
        Normals[I] = Normals[I+1] = Normals[I+2] = N;
    }
    if(!SmoothGroup.IsEmpty())
    {
        FMemory::Memzero(WeightedNormals.GetData(),WeightedNormals.Num()*sizeof(FVector));
        for(int32 I=24114;I<NumVerts;++I) if(SmoothGroup[I]>=0)
            WeightedNormals[SmoothGroup[I]]+=Normals[I];
        for(FVector& N:WeightedNormals) N.Normalize();
        for(int32 I=24114;I<NumVerts;++I) if(SmoothGroup[I]>=0)
        {
            const FVector& N=WeightedNormals[SmoothGroup[I]];
            if(FVector::DotProduct(N,Normals[I])>.42) Normals[I]=N;
        }
    }
    const TArray<FVector2D> UV;
    const TArray<FProcMeshTangent> Tangents;
    if (bFirst) Rider->CreateMeshSection(0,Positions,Indices,Normals,UV,Colours,Tangents,false);
    else Rider->UpdateMeshSection(0,Positions,Normals,UV,Colours,Tangents);
}

FVector ADrivPawn::At(double Dist) const
{
    const double T = FMath::Clamp(Dist*.5, 0., double(Path.Num()-1));
    const int32 I = FMath::Min(int32(T), Path.Num()-2);
    return Path[I] + (Path[I+1]-Path[I])*(T-I);
}

FVector ADrivPawn::LaneAt(double Dist) const
{
    const TArray<FVector>& Lane = bReturning ? DownLane : UpLane;
    // Extrapolate beyond both timing gates so a chase camera never collapses
    // onto the cyclist. The simulation itself remains clamped to the course.
    const double U=Dist*.5;
    const int32 I=FMath::Clamp(FMath::FloorToInt32(U),0,Lane.Num()-2);
    return Lane[I]+(Lane[I+1]-Lane[I])*(U-I);
}

double ADrivPawn::Curvature(double Dist) const
{
    // Signed inverse circumradius in 1/m, measured on the ridden lane.
    const double D=bReturning ? -5. : 5.;
    const FVector A=(LaneAt(Dist)-LaneAt(Dist-D))*.01;
    const FVector B=(LaneAt(Dist+D)-LaneAt(Dist))*.01;
    return 2.*(A.X*B.Y-A.Y*B.X)/FMath::Max(1.,A.Size2D()*B.Size2D()*(A+B).Size2D());
}

void ADrivPawn::Pose()
{
    StreamRoad();
    const double Dir=bReturning ? -1. : 1.;
    const FVector Base=LaneAt(Metres);
    const FVector Tangent=(LaneAt(Metres+Dir*1.8)-LaneAt(Metres-Dir*1.8)).GetSafeNormal();
    const double Bend=Curvature(Metres);
    const double Bank=FMath::RadiansToDegrees(FMath::Atan(Speed*Speed*Bend/9.80665));
    FRotator Lean = Tangent.Rotation();
    Lean.Roll = FMath::Clamp(Bank,-30.,30.) +
        1.15*FMath::Sin(Phase*2.*UE_PI)*FMath::Min(1.,Rpm/70.);
    Rider->SetWorldLocationAndRotation(Base,Lean);
    const bool bEyes = CameraMode==1;
    const bool bWide = CameraMode==2;
    const double Approach = FMath::SmoothStep(5180.,5350.,Metres);
    const double Jump = FMath::SmoothStep(2420.,2590.,Metres)*(1.-FMath::SmoothStep(2960.,3150.,Metres));
    const double Open = RouteId ? .42 : (bReturning || bEyes || bWide) ? 0. : FMath::Max(Approach,.7*Jump);
    Rider->SetVisibility(!bEyes || bGarage);
    // Follow the road behind the rider instead of extending a tangent
    // through the outside wall. A short look-ahead leads tight turns.
    const double Tight = FMath::SmoothStep(.018,.078,FMath::Abs(Bend));
    const double Gap = bEyes ? -.31 : (bWide ? 7.-1.5*Tight : 5.0+.78*Open);
    const double Look = bEyes ? 13.-6.*Tight : (bWide ? 4.-2.*Tight : 2.75-1.25*Tight);
    FVector Rig = LaneAt(Metres-Dir*Gap) + FVector::UpVector*(bEyes ? 156. : (bWide ? 295. : 180.));
    FVector Aim = LaneAt(Metres+Dir*Look) +
        FVector::UpVector*(bEyes ? 156.-4.6*Look : (bWide ? 124. : 102.+53.*Open));
    double Field=bEyes ? 83.f : (bWide ? 73.f : 65.f+10.f*float(Open));
    if (RouteId || bGarage) FrameRider(Base,Tangent,Rig,Aim,Field);
    else if (IsPhotoTour()) DrivPhotoAngle(Metres,Base,Tangent,Rig,Aim,Field);
    Cam->SetWorldLocationAndRotation(Rig, (Aim-Rig).Rotation());
    Cam->SetFieldOfView(float(Field));
    Traffic.Pose(*this);
}
