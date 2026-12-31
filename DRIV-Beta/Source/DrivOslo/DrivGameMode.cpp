#include "DrivGameMode.h"
#include "Engine/World.h"
#include "U3Settings.h"
#include "U3Scene.h"
#include "DrivManual.h"
#include "Gasbu.h"
#include "VelodromePath.h"
#include "Algo/Reverse.h"
#include "DrivPath.h"
#include "DrivPackPath.h"
#include "DrivCamera.h"
#include "DrivBalance.h"
#include "DrivSideCamera.h"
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
#include "HAL/FileManager.h"
#include "Serialization/Archive.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "DrivSupporters.inl"
#include "KopparenRoad.inl"
#include "Async/Async.h"
#include "DrivDetailStream.inl"
#include "HamarRoad.inl"
#include "HamarScene.inl"
#include "FlandersCourse.inl"
#include "SpainScene.inl"
#include "FlandersWorld.inl"
#include "Norway47.inl"
#include "ScenicRoutes.inl"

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
    Leaves = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Windfall"));
    Leaves->SetupAttachment(GetRootComponent());
    Leaves->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Leaves->SetCastShadow(false);
    Rider = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("DrivCyclist"));
    Cam = CreateDefaultSubobject<UCameraComponent>(TEXT("Follow"));
    Land->SetupAttachment(GetRootComponent());
    Rider->SetupAttachment(GetRootComponent());
    Cam->SetupAttachment(GetRootComponent());
    Land->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // Hide the body from the eyes camera while keeping its moving shadow.
    Rider->SetCastShadow(true);
    Rider->bCastHiddenShadow=true;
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
    if (!ReadData())
    {
        UE_LOG(LogTemp, Error, TEXT("DRIV: Missing or invalid route or animation in Content/DrivData"));
        Session.Fail(TEXT("Ugyldig rute eller rytterfil."));
        return;
    }
    if(InOslo()){
        auto Option=[](const TCHAR* Flag,int Top,int Default=0){
            int32 V=Default; FParse::Value(FCommandLine::Get(),Flag,V);return FMath::Clamp(V,0,Top);
        };
        CityEvent=bEnebakk?0:Option(TEXT("CityEvent="),4);
        Atmos.Dawn=CityEvent==1;
        Atmos.Weather=Option(TEXT("CityWeather="),3);
        Atmos.Season=Option(TEXT("CitySeason="),3);
        Journal.Drone=Option(TEXT("CityDrone="),1,1)!=0;
        Journal.ShowGhost=false; // Replays use the explicit Ghost Rider selector.
    }
    AddLighting();
    Visuals=MakeShared<FU3Scene>();
    Visuals->Begin(*this);
    FDrivLots Lots;
    TArray<FTransform> Stands;
    if(InNetwork()){
        if(!LoadNetwork() || !StreamSpain()){Session.Fail(TEXT("Mangler kartdata for Norge."));return;}
    }else if(InFlanders()){
        if(!LoadFlanders() || !StreamSpain()){Session.Fail(TEXT("Ugyldige kartdata for Flandern."));return;}
    }
    else if(bHamar)
    {
        if(!BuildHamar()){Session.Fail(TEXT("Ugyldig Hamar-modell eller veidata."));return;}
    }
    else if (InSpain())
    {
        if (!LoadSpain() || !StreamSpain())
        {
            Session.Fail(InCalpe()?TEXT("Kunne ikke åpne kartet for Calpe."):TEXT("Mangler eller har ugyldige 3D-data for El Pino."));
            return;
        }
    }
    else if (bTrack) BuildVelodrome(Land);
    else if (Tour.Active)
    {
        if(!Tour.Build(GetRootComponent(),Land,Autumn,Path,DownLane,Stands)){
            Session.Fail(TEXT("Mangler en del av Oslo-ruten."));return;
        }
    }
    else if(bFree) Valley.Build(GetRootComponent(),Roam.Roads);
    else if (IsOsloNorth()) Valley.Build(GetRootComponent(),Path);
    else if (bValley)
    {
        TArray<FVector> Summit;
        Summit.Append(Path.GetData()+Path.Num()-2796,2796);
        BuildDrivScenery(Land,Summit,0.,Lots,Stands,false);
        BuildDrivAutumn(Autumn,Summit,Lots);
        Valley.Summit.Add(Land.Get());
        Valley.Summit.Add(Autumn.Get());
        Valley.Build(GetRootComponent(),Path);
    }
    else if (bKopparen)
    {
        Kopparen::BuildRoad(Land,Path);
        if (!DrivScenery::Fosen::Build(Land,Path))
        {
            Session.Fail(TEXT("Mangler terrengdata for Kopparen."));
            return;
        }
    }
    else if (bLyse) BuildLyseScenery(Land,Path,Session.bGravel);
    else
    {
        BuildDrivScenery(Land, Path, 0., Lots, Stands, Session.bGravel);
        BuildDrivAutumn(Autumn, Path, Lots);
    }
    if(!bFree)PrepareLanes();
    // The scenery and the timed climb use the original alignment. Add the
    // two different ridden lanes only after that landscape has been built.
    if ((bValley || IsTryvann()) && !FDrivValley::ExtendToTower(Land,Path,UpLane,DownLane))
    {
        Session.Fail(TEXT("Mangler veien til Tryvannstårnet."));
        return;
    }
    if(IsTryvann() || bValley || IsOsloNorth())
        bPanoramaReady=FDrivValley::Panorama(GetRootComponent(),bFree?Roam.Roads:Path,IsTryvann(),bValley || Tour.Active || IsTryvann(),bEnebakk);
    AltMax=FMath::Max(AltMax,Path.Last().Z*.01);
    // Only Hamar's scripted encounter or a live session needs secondary meshes.
    int32 RoomPort=0;
    const int32 Slots=bHamar?FDrivRiders::Count:
        ((OnRates() || IsTryvann()) && FParse::Value(FCommandLine::Get(),TEXT("DrivGroupPort="),RoomPort)?FDrivGroupRide::MaxPeers:0);
    for (int32 J=0;J<Slots;++J)
    {
        UProceduralMeshComponent* Other=NewObject<UProceduralMeshComponent>(this);
        Other->SetupAttachment(GetRootComponent());
        Other->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Other->SetCastShadow(true);
        Other->SetVisibility(false);
        Other->RegisterComponent();
        Pacers.Add(Other);
    }
    if (IsTryvann()) UpdateLeaves(true);
    Animate(true);
    UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    if (Paint)
    {
        UMaterialInterface* Ground = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
        if(!bHamar) Land->SetMaterial(0, Ground && !bTrack ? Ground : Paint);
        Autumn->SetMaterial(0, Ground && !bKopparen ? Ground : Paint);
        UMaterialInterface* Jersey = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/DrivMaterials/M_DrivJersey.M_DrivJersey"),nullptr,LOAD_NoWarn);
        Leaves->SetMaterial(0, Paint);
        if(U3::Get().Crowd>0 || !(IsTryvann() || bValley || Tour.Active))
            DrivSupporters::Build(GetRootComponent(),Paint,Stands,SignHolders);
        // The alpha channel identifies a surface on this rider only.
        // Keep the authored palette as the fallback when content is missing.
        UMaterialInterface* LocalPaint=Paint;
        if(HeroBuffers.Style.Enabled && HeroBuffers.Style.Persona==1 &&
            !FParse::Param(FCommandLine::Get(),TEXT("DrivBasicPaint")))
        {
            UMaterialInterface* Surface=LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/DrivMaterials/M_DrivAllan.M_DrivAllan"),nullptr,LOAD_NoWarn);
            if(Surface) LocalPaint=Surface;
            UE_LOG(LogTemp,Display,TEXT("DRIV: Allan surface %s"),Surface?TEXT("active"):TEXT("fallback"));
        }
        Rider->SetMaterial(0, LocalPaint);
        Rider->SetMaterial(1, Jersey && !HeroBuffers.Style.Enabled ? Jersey : LocalPaint);
        for (UProceduralMeshComponent* Other : Pacers)
        {
            Other->SetMaterial(0, Paint);
            Other->SetMaterial(1, Paint);
        }
        UMaterialInterface* FoliageMaterial = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/DrivMaterials/M_DrivCanopy.M_DrivCanopy"),nullptr,LOAD_NoWarn);
        bMaterialReady = Ground && Jersey && FoliageMaterial;
        if (!Ground) UE_LOG(LogTemp, Warning, TEXT("DRIV: M_DrivGround missing"));
        if (!Jersey) UE_LOG(LogTemp, Warning, TEXT("DRIV: M_DrivJersey missing"));
        if (!FoliageMaterial) UE_LOG(LogTemp, Warning, TEXT("DRIV: M_DrivCanopy missing"));
    }
    // Optional headless review. Never attach to a trainer during captures.
    bBatchPhotos = IsRunningGame() && FParse::Param(FCommandLine::Get(),TEXT("DrivPhotoTour"));
    bShowcase=IsRunningGame() && !bBatchPhotos && FParse::Param(FCommandLine::Get(), TEXT("DrivPreview"));
    if (bShowcase)
    {
        FParse::Value(FCommandLine::Get(), TEXT("DrivFrames="),CaptureLimit);
        FParse::Value(FCommandLine::Get(), TEXT("DrivCaptureHz="),CaptureHz);
        CaptureHz=FMath::Clamp(CaptureHz,24,60);
        bQuickShots=FParse::Param(FCommandLine::Get(), TEXT("DrivContact"));
        bBench=FParse::Param(FCommandLine::Get(), TEXT("DrivBench"));
        UE_LOG(LogTemp,Display,TEXT("DRIV: Offline preview. %d samples, %d vertices, materials %d"),Path.Num(),int32(HeroBuffers.Clip.Verts),int(bMaterialReady));
    }
    if (!bBatchPhotos && !bShowcase)
    {
        bSensorCheck=FParse::Param(FCommandLine::Get(),TEXT("DrivTestInput"));
        bSensorOnly=FParse::Param(FCommandLine::Get(),TEXT("DrivSensorOnly")) || bSensorCheck;
        if (DrivManualWatts()<0)
        {
            Socket = FUdpSocketBuilder(TEXT("DrivLocal")).AsNonBlocking()
                .BoundToAddress(FIPv4Address::InternalLoopback).BoundToPort(bSensorCheck?47638:47639);
            if (!Socket) UE_LOG(LogTemp, Warning, TEXT("DRIV: Loopback unavailable."));
        }
        if (bSensorCheck)
        {
            SensorCheckStart=FPlatformTime::Seconds();
            UE_LOG(LogTemp,Display,TEXT("DRIV: Sensor check ready, socket=%d."),Socket?1:0);
        }
        if (bSensorOnly) DemoWatts=0.;
    }
    if (Session.IsOpen() && bSensorOnly && !Socket)
    {
        Session.Fail(TEXT("Rulleporten er opptatt. Lukk andre Brostein-vinduer og start igjen."));
        return;
    }
    if (!bBatchPhotos && !bShowcase && !bSensorCheck && !Session.bCheck && !Session.bStreetDemo && (OnRates() || IsTryvann()) &&
        !GroupRide.Open(OnRates() || Path[0].Equals(Path.Last(),.01)))
    {
        Session.Fail(TEXT("Kunne ikke koble til fellesturen. Åpne turen på nytt."));
        return;
    }
    bDataReady = true;
    if(InOslo()){
        Atmos.Setup(*this);
        FString CourseId=TEXT("tryvann");
        FParse::Value(FCommandLine::Get(),TEXT("DrivNorge="),CourseId);
        Journal.Init(*this,CourseId);
    }
    if(OnRates())Rates.Init();
    ResetRide(0.);
    SetupTraining();
    if (!bBatchPhotos && !bShowcase) UE_LOG(LogTemp,Display,TEXT("DRIV: Ride ready. Sensor only %d."),int(bSensorOnly));
    if (bBatchPhotos)
    {
        UE_LOG(LogTemp, Display, TEXT("DRIV: Photo tour ready, %d route samples, %d cyclist vertices."), Path.Num(), int32(HeroBuffers.Clip.Verts));
        UpdatePhotos(0.f,true);
    }
    else
    {
        if (bShowcase) { bHideHUD=!FParse::Param(FCommandLine::Get(),TEXT("DrivShowHUD")); bPausedRide=false; }
        StartForest();
    }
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
    Journal.Save(*this);
    GroupRide.Close();
    StopForest();
    SpainBytes.Empty();
    SpainTownBytes.Empty();
    SpainGreenBytes.Empty();
    Traffic.Reset(*this);
    if (!Dock.bExiting) Session.SaveTotals(true);
    Super::EndPlay(Reason);
}

bool ADrivPawn::ReadData()
{
    const FString Dir = FPaths::ProjectContentDir() / TEXT("DrivData");
    FString Course;
    FParse::Value(FCommandLine::Get(),TEXT("DrivNorge="),Course);
    const int32 RondeCount=Course==TEXT("rvvblue")?40201:Course==TEXT("rvvyellow")?51001:Course==TEXT("rvvred")?57901:0;
    if(RondeCount) FlandersId=Course;
    if(Course.StartsWith(TEXT("fr-")) || Course.StartsWith(TEXT("city-")) || Course.StartsWith(TEXT("geir-")) || Course.StartsWith(TEXT("troll-")) || Course.StartsWith(TEXT("custom-"))){
        Network=MakeShared<FNetwork47>();Session.bGravel=false;
        if(Course.StartsWith(TEXT("fr-"))){
            const TCHAR* FranceArgs=FCommandLine::Get();
            int32 Day48=1,Night48=0,Steady48=0,Stationary48=0,Target48=160;
            FParse::Value(FranceArgs,TEXT("FrRace="),Day48);
            FParse::Value(FranceArgs,TEXT("FrNight="),Night48);
            FParse::Value(FranceArgs,TEXT("FrSteady="),Steady48);
            FParse::Value(FranceArgs,TEXT("FrWarmup="),Stationary48);
            FParse::Value(FranceArgs,TEXT("FrWarmupW="),Target48);
            Network->FrRace=Day48!=0;Network->FrNight=Night48!=0;Network->FrSteady=Steady48!=0;
            if(Course.StartsWith(TEXT("fr-galibier")) && (Stationary48==900 || Stationary48==1200)){
                Network->Warmup=Stationary48;Network->WarmW=FMath::Clamp(Target48,50,450);
            }
        }
    }
    int32 SpainStations=Course==TEXT("calpecosta")?13411:Course==TEXT("calpevall")?26918:Course==TEXT("calperates")?37188:0;
    CalpeId=SpainStations?Course:FString();
    if (Course==TEXT("torrox-frigiliana")) SpainStations=15354;
    if (Course==TEXT("torrox-competa")) SpainStations=22977;
    if (Course==TEXT("torrox-gran-vuelta")) SpainStations=34086;
    AxarquiaId=SpainStations?Course:FString();
    bHamarLong=Course==TEXT("hamar-tangen");
    bHamar=bHamarLong || Course==TEXT("hamar-gasbu");
    if(bHamar) Session.bGravel=false;
    bTrack=Course==TEXT("ghettodromen");
    Session.bTrack=bTrack;
    bKopparen=Course==TEXT("kopparen");
    bValley=Course==TEXT("sorkedalen");
    bFree=Course==TEXT("oslo-free");
    bEnebakk=Course==TEXT("enebakk");
    bDawn=Course==TEXT("dawn-patrol");
    bMaridalen=Course==TEXT("maridalen");
    bRing3=Course==TEXT("ring3");
    Tour.Special=Course==TEXT("oslo-spesial");
    Tour.Active=Tour.Special || Course==TEXT("oslo-3-kings");
    if (InFlanders() || InSpain() || bTrack || bKopparen || bValley || IsOsloNorth()) Session.bGravel=false;
    bReverse=Course==TEXT("sirdal-lysebotn");
    bLyseOpp=Course==TEXT("lysebotn-opp");
    bLyse=bReverse || bLyseOpp || Course==TEXT("lysebotn-sirdal");
    if (!Course.IsEmpty() && IsTryvann()) return false;
    if(bFree){
        FString Folder=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData");
        if(!FPaths::FileExists(Folder/TEXT("oslo-free.csv")))Folder=Dir;
        if(!Roam.Load(Folder) || !Valley.Load(Folder/TEXT("oslo-free-scene.csv"),Roam.Roads))return false;
        Valley.KongStart=Roam.Edges[3].First; Valley.KongSize=Roam.Edges[3].Count;
        const int First[]={0,2,3,4,5,6};
        Roam.Enter(*this,Roam.Origin,First[Roam.Origin]);
    }
    else if (bTrack)
    {
        for(int32 I=0;I<=125;++I) Path.Add(Velodrome::At(2.*I));
    }
    else
    {
        TArray<FString> Lines;
        FString Csv=Dir/TEXT("tryvann.csv");
        if (bHamar || InNetwork() || InFlanders() || InSpain() || bLyse || bKopparen || bValley || IsOsloNorth())
        {
            const FString File=(bHamar || InNetwork() || InFlanders() || InSpain() || IsOsloNorth()) ? Course+TEXT(".csv") : bValley ? TEXT("sorkedalen.csv") : bKopparen ? TEXT("kopparen.csv") : TEXT("lysebotn.csv");
            Csv=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData")/File;
            if(!FPaths::FileExists(Csv)) Csv=Dir/File;
        }
        if (!FFileHelper::LoadFileToStringArray(Lines,*Csv)) return false;
        if (InNetwork() ? (Lines.Num()<30 || Lines.Num()>150001) : RondeCount ? Lines.Num()!=RondeCount : bHamar ? Lines.Num()!=(bHamarLong?39764:16193) : InSpain() ? Lines.Num()!=SpainStations : Tour.Active ? Lines.Num()!=1+int(Tour.Finish()*.5) : bEnebakk ? (Lines.Num()<40000 || Lines.Num()>43000) : bDawn ? (Lines.Num()<16000 || Lines.Num()>21000) : IsOsloNorth() ? Lines.Num()!=(bMaridalen?8852:7110) : (bLyse || bValley) ? Lines.Num()<8000 || Lines.Num()>35001 :
            Lines.Num()!=(bKopparen ? Kopparen::Stations : 2796)) return false;
        Path.Reserve(Lines.Num());
        for (const FString& Line : Lines)
        {
            TArray<FString> Fields;
            if (Line.ParseIntoArray(Fields, TEXT(","), false) != 3) return false;
            if (!Fields[0].IsNumeric() || !Fields[1].IsNumeric() || !Fields[2].IsNumeric()) return false;
            const FVector P(FCString::Atod(*Fields[0]),FCString::Atod(*Fields[1]),FCString::Atod(*Fields[2]));
            if (P.ContainsNaN() || FMath::Abs(P.X)>((bHamar || InNetwork() || InFlanders() || InSpain() || bLyse || bValley || IsOsloNorth())?50000.:6000.) ||
                FMath::Abs(P.Y)>((bHamar || InNetwork() || InFlanders() || InSpain() || bLyse || bValley || IsOsloNorth())?50000.:bKopparen?6000.:5000.) || FMath::Abs(P.Z)>(InNetwork()?2900.:1200.)) return false;
            if (!Path.IsEmpty())
            {
                const FVector Delta = P - Path.Last()*.01;
                if(InNetwork()){if(Delta.Size2D()<.35 || Delta.Size2D()>2.6 || FMath::Abs(Delta.Z)>.6)return false;}
                else if(Tour.Active || InFlanders()){if(Delta.Size2D()<.65 || Delta.Size2D()>3.5 || FMath::Abs(Delta.Z)>.5)return false;}
                else if (FMath::Abs(Delta.Size2D()-2.)>((bValley || IsOsloNorth())?.30:(bHamar || bLyse)?.18:.08) || FMath::Abs(Delta.Z)>.5) return false;
            }
            Path.Add(P*100.);
        }
        if(InNetwork() && !Network->Read(FPaths::GetPath(Csv)/(Course+TEXT(".bin")),Course,Path.Num()))return false;
        if (!Tour.Active && (bValley || IsOsloNorth()) && !Valley.Load(FPaths::GetPath(Csv)/(Course+TEXT("-scene.csv")),Path)) return false;
        if(InFlanders()){
            if(!Path[0].Equals(Path.Last(),.2))return false;
            Ronde=MakeShared<FFlandersCourse>();
            if(!Ronde->Read(FPaths::GetPath(Csv)/(Course+TEXT(".be")),RouteLength()))return false;
        }
        if (IsTryvann() && !FDrivRoadFrame::IsUsable(Path)) return false;
    }
    return FFileHelper::LoadFileToArray(MotionBytes, *(Dir / TEXT("rider.drv"))) &&
        HeroBuffers.Build(MotionBytes.GetData(),MotionBytes.Num(),false) &&
        ((FFileHelper::LoadFileToArray(PackBytes, *(Dir / TEXT("peloton.drv"))) &&
        PackBuffers.Build(PackBytes.GetData(),PackBytes.Num(),true)));
}

void ADrivPawn::PrepareLanes()
{
    // The landscape always sees the entire road in fjord-to-mountain order.
    // Reorient only the racing line so either start has an increasing station.
    if(bReverse) Algo::Reverse(Path);
    if(bLyseOpp)
    {
        int32 Finish=7500;
        FParse::Value(FCommandLine::Get(),TEXT("DrivOppMetres="),Finish);
        Path.SetNum(1+FMath::Clamp(Finish/2,3000,4500));
    }
    AltMin=AltMax=Path[0].Z*.01;
    for (const FVector& P:Path)
    {
        AltMin=FMath::Min(AltMin,P.Z*.01);
        AltMax=FMath::Max(AltMax,P.Z*.01);
    }
    if(Tour.Active){UpLane=Path;return;}
    if (bTrack) return;
    // Use precisely the road mesh's cross sections. Both lanes travel on
    // the right, even where the road loops back or runs east-west.
    UpLane.Reserve(Path.Num());
    DownLane.Reserve(Path.Num());
    constexpr double Lane = 1.52;
    const double Crown = 2.8*FMath::Square(Lane/FDrivRoadFrame::RoadEdge);
    for (int32 I=0; I<Path.Num(); ++I)
    {
        const FVector Axis = IsOsloLoop() && (!I || I==Path.Num()-1) ? Path[1]-Path[Path.Num()-2] :
            Path[FMath::Min(I+1,Path.Num()-1)] - Path[FMath::Max(0,I-1)];
        const FVector Across = FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal();
        const double Motor=bRing3?FMath::SmoothStep(4960.,5020.,I*2.)*(1.-FMath::SmoothStep(11568.,11660.,I*2.)):0.;
        const double Offset=InNetwork()?FMath::Min(1.52,.42*Network->Half(I*2.)):InFlanders() ? Ronde->Half(I*2.)*.225 : bFree ? FMath::SmoothStep(0.,8.,double(I))*(Roam.Kongsveien && !Roam.Reverse?2.52:Lane):
            bKopparen ? Kopparen::Lane(2.*I) : Lane+1.28*Motor;
        const double Height=(InNetwork() || InFlanders())?0.:bKopparen ? Kopparen::CrownCm(Offset,Kopparen::HalfWidth(2.*I)) : bRing3 ? -2.8*FMath::Square(Offset/FDrivRoadFrame::RoadEdge) : -Crown;
        const FVector Contact=Path[I]+FVector::UpVector*Height;
        UpLane.Add(Contact + Across*(100.*Offset));
        DownLane.Add(Contact - Across*(100.*Offset));
    }
}

static_assert(FDrivRiders::Count==FDrivGroupCycle::Count);

const DrivPackPath::Pose& ADrivPawn::PacerAt(int32 K,double S)
{
    const double Spread=bKopparen ? Kopparen::HalfWidth(S)/3.5 : 1.;
    return GroupPoses[K].Get([this](double D){return LaneAt(D);},Path,S,Spread*DrivSpin::Offset(K,Support));
}

#include "TryvannRider.inl"

void ADrivPawn::Animate(bool bFirst)
{
    if((InNetwork() || InFlanders() || InSpain()) && !StreamSpain())
    {
        if(bDataReady) Session.Fail(InFlanders()?TEXT("Kunne ikke laste neste del av Flandern."):InCalpe()?TEXT("Kunne ikke laste neste del av Calpe."):TEXT("Kan ikke laste neste del av El Pino."));
        bDataReady=false;
        return;
    }
    const TArray<FProcMeshTangent> Tangents;
    for (int32 K=0;K<=Pacers.Num();++K)
    {
        if (K && !bFirst && !(bHamarFriend && K==FDrivRiders::Count)) continue;
        UProceduralMeshComponent* Mesh=K ? Pacers[K-1].Get() : Rider.Get();
        const double Gap=DrivSpin::Gap(K,Support);
        const double Cycle=bHamarFriend && K==FDrivRiders::Count ? Seconds*1.46 : K ? GroupCycle.Phase[K] : Phase;
        const float Steer=float(FMath::Clamp(Curvature(Metres+Gap)*1.028,-.14,.14));
        const double Upright=Effort.Stance(K);
        FDrivRiders& Buffers=K ? PackBuffers : HeroBuffers;
        const double Travel=K ? PackTravel.Update(K,Metres,Distance,Support,PacerAt(K,Metres+Gap).Base) : Distance;
        if(!K) Buffers.Style.SetPower(Power,Buffers.Kit[0],(bFirst||bQuickShots)?1.:GetWorld()->GetDeltaSeconds());
        const double TryAmount=K?0.:BrosteinTryRider::Weight(*this);
        const auto TryBody=BrosteinTryRider::Posture(Effort.Body,TryAmount);
        Buffers.Sample(Cycle,Travel,float(DrivBalance::PoseBlend(Upright)),Steer,&TryBody,K);
        if(!K && Journal.Enabled)Gestures.Apply(*this,Buffers);
        TArray<FColor> TryFinish[2];
        const TArray<FColor>* UploadKit=Buffers.Kit[K];
        const bool TryWarmup=bFirst && !K && (IsTryvann() || bValley || Tour.Active || bFree);
        if(TryAmount>0. || TryWarmup)
        {
            const double TryBank=FMath::RadiansToDegrees(FMath::Atan(Speed*Speed*Curvature(Metres)/9.80665));
            const double TryRoll=DrivBalance::RollDegrees(FMath::Clamp(TryBank,-30.,30.),Phase,Rise,LoadBlend);
            if(BrosteinTryRider::Apply(Buffers,TryAmount,Cycle,Effort.Body,TryRoll,TryFinish))
                UploadKit=TryFinish;
        }
        for (int32 J=0;J<2;++J)
        {
            if(bFirst && bHamar && K==FDrivRiders::Count && J==1){
                for(int32 Vh=0;Vh<Buffers.Kit[K][J].Num();++Vh){
                    const FVector2D PointH=Buffers.UVs[J][Vh];
                    const double Stripe=FMath::Min(FMath::Abs(PointH.X-.39),FMath::Abs(PointH.Y-.5));
                    Buffers.Kit[K][J][Vh]=Stripe<.018 ? FColor(13,42,91) : Stripe<.04 ? FColor::White : FColor(215,24,51);
                }
            }
            if (bFirst)
            {
                Mesh->CreateMeshSection(J,Buffers.Positions[J],Buffers.Indices[J],Buffers.Normals[J],
                    Buffers.UVs[J],UploadKit[J],Tangents,false);
            }
            else
            {
                Mesh->UpdateMeshSection(J,Buffers.Positions[J],Buffers.Normals[J],
                    Buffers.UVs[J],UploadKit[J],Tangents);
            }
        }
    }
}

FVector ADrivPawn::At(double Dist) const
{
    if (bTrack) return Velodrome::At(Dist);
    if(Tour.Active && bReturning)return LaneAt(FMath::Clamp(Dist,Tour.Stop(),RouteLength()));
    if (bReturning && (IsTryvann() || bValley) && Dist>RouteLength()-FDrivValley::SummitLength)
        return LaneAt(FMath::Min(RouteLength(),Dist));
    if (IsOsloLoop() && (Dist<0. || Dist>RouteLength())) Dist=FMath::Fmod(Dist+RouteLength(),RouteLength());
    const double T = FMath::Clamp(Dist*.5, 0., double(Path.Num()-1));
    const int32 I = FMath::Min(int32(T), Path.Num()-2);
    return Path[I] + (Path[I+1]-Path[I])*(T-I);
}

FVector ADrivPawn::LaneAt(double Dist) const
{
    if (bTrack) return Velodrome::At(Dist);
    if (IsOsloLoop() && (Dist<0. || Dist>RouteLength())) Dist=FMath::Fmod(Dist+RouteLength(),RouteLength());
    // Beyond the finish, look ahead into the opposite lane. Camera,
    // steering and the two wheel contacts all cross the same physical arc.
    const bool AcrossTop=(IsTryvann() || bValley || Tour.Active) && Dist>RouteLength();
    if(AcrossTop)Dist=2.*RouteLength()-Dist;
    const TArray<FVector>& Lane = (bReturning!=AcrossTop) ? DownLane : UpLane;
    // Extrapolate beyond both timing gates so a chase camera never collapses
    // onto the cyclist. The simulation itself remains clamped to the course.
    if(Tour.Active && bReturning!=AcrossTop)Dist-=Tour.Stop();
    const double U=Dist*.5;
    const int32 I=FMath::Clamp(FMath::FloorToInt32(U),0,Lane.Num()-2);
    return Lane[I]+(Lane[I+1]-Lane[I])*(U-I);
}

FVector ADrivPawn::VisualAt(double Dist) const
{
    if (bTrack) return Velodrome::At(Dist);
    return DrivPath::Smooth([this](double S){return LaneAt(S);},Dist);
}

double ADrivPawn::Curvature(double Dist) const
{
    // Signed inverse circumradius in 1/m, measured on the ridden lane.
    const double D=bReturning ? -5. : 5.;
    const FVector A=(LaneAt(Dist)-LaneAt(Dist-D))*.01;
    const FVector B=(LaneAt(Dist+D)-LaneAt(Dist))*.01;
    return 2.*(A.X*B.Y-A.Y*B.X)/FMath::Max(1.,A.Size2D()*B.Size2D()*(A+B).Size2D());
}

#include "CalpeCamp.inl"

void ADrivPawn::Pose()
{
    if(bHamar) UpdateHamar();
    auto& Graphics=U3::Get();
    if(Visuals)Visuals->Light(*this);
    DrivSupporters::Cheer(SignHolders,Metres-(Tour.Active?Tour.Climb():Valley.Climb),Seconds);
    if(Tour.Active)Tour.Update(Metres,bReturning,Seconds,At(Metres));
    else if (bValley || IsOsloNorth()) Valley.Update(Metres,Seconds,At(Metres),Path);
    if(bDataReady && (!bShowcase || bQuickShots || CaptureLimit || bBench))
        Traffic.UpdateVerge(*this,Graphics.Plants,Graphics.Cars,Graphics.Crowd,Graphics.Wet,Graphics.Night>.46f);
    if (bKopparen) DrivScenery::Fosen::Race(Autumn,Path,Seconds,Metres);
    if (IsTryvann() && (Metres!=LeafStation || Seconds!=LeafTime)) UpdateLeaves(false);
    const double Dir=bReturning ? -1. : 1.;
    const double Scale=FMath::Clamp((LaneAt(Metres+1.)-LaneAt(Metres-1.)).Size()*.005,.70,(IsTryvann() || bValley)?1.55:1.30);
    const double Half=Dir*.514/Scale;
    FVector Base=VisualAt(Metres);
    // Seat the tyres on the actual road surface at the two axle stations.
    FVector FrontContact=VisualAt(Metres+Half), RearContact=VisualAt(Metres-Half);
    FrontContact.Z=LaneAt(Metres+Half).Z;
    RearContact.Z=LaneAt(Metres-Half).Z;
    Base.Z=.5*(FrontContact.Z+RearContact.Z)-.095;
    const FVector Tangent=(FrontContact-RearContact).GetSafeNormal();
    const double Bend=Curvature(Metres);
    const double Bank=FMath::RadiansToDegrees(FMath::Atan(Speed*Speed*Bend/9.80665));
    FRotator Lean = Tangent.Rotation();
    Lean.Roll=bTrack ? FMath::Clamp(Bank,-48.,0.)+DrivBalance::SwayDegrees(Phase,Rise,LoadBlend) :
        DrivBalance::RollDegrees(FMath::Clamp(Bank,-30.,30.),Phase,Rise,LoadBlend);
    Rider->SetWorldLocationAndRotation(Base,Lean);
    PoseRival();
    if(InSpain())PoseCalpeCamp();
    if(InNetwork())NetworkMotion();
    if (GroupRide.Active()) PoseGroup();
    else for (int32 I=0;I<Pacers.Num();++I)
    {
        const int32 K=I+1;
        UProceduralMeshComponent* Other=Pacers[I].Get();
        if(bHamarFriend && K==FDrivRiders::Count){
            const double AtH=Metres+3.+(Seconds-HamarMeet)*.55;
            const FVector DirH=(At(AtH+1.)-At(AtH-1.)).GetSafeNormal();
            const FVector BaseH=At(AtH)+FVector::CrossProduct(FVector::UpVector,DirH)*38.;
            Other->SetVisibility(true);
            Other->SetWorldLocationAndRotation(BaseH,DirH.Rotation());
            HamarTag=BaseH+FVector::UpVector*195.;
            continue;
        }
        if(Other->IsVisible())Other->SetVisibility(false);
    }
    Rider->SetHiddenInGame(CameraMode==1 || CameraMode==5 || CameraMode==8);
    FVector Rig,Aim;
    double Field;
    // Sample both sides of the chosen roundabout exit, even when the chase
    // arm and the look-ahead straddle the change of centreline station.
    // Before a repeat the wheel distance cannot exceed 1.30 x station
    // (the Hamar lane-scale cap in MoveRide).
    const bool GasbuRide=bHamar && !bHamarLong && !bShowcase;
    const bool FromDescent=GasbuRide && Metres>=DrivGasbu::Repeat && Distance>1.30*Metres;
    const auto CameraLane=[this,GasbuRide,FromDescent](double S){
        if(GasbuRide && bHamarAgain && S>=DrivGasbu::Decision)
            S=DrivGasbu::Repeat+(S-DrivGasbu::Decision);
        else if(FromDescent && S<DrivGasbu::Repeat)
            S=DrivGasbu::Decision+(S-DrivGasbu::Repeat);
        return LaneAt(S);
    };
    // Retain the original photo framing for direct comparisons across builds.
    if (IsPhotoTour() || bSideShot)
    {
        const bool bEyes = CameraMode==1;
        const bool bWide = CameraMode==2;
        const double Approach = FMath::SmoothStep(5180.,5350.,Metres);
        const double Jump = FMath::SmoothStep(2420.,2590.,Metres)*(1.-FMath::SmoothStep(2960.,3150.,Metres));
        const double Open = (bReturning || bEyes || bWide) ? 0. : FMath::Max(Approach,.7*Jump);
        // Follow the road behind the rider instead of extending a tangent
        // through the outside wall. A short look-ahead leads tight turns.
        const double Tight = FMath::SmoothStep(.018,.078,FMath::Abs(Bend));
        const double Gap = bEyes ? -.31 : (bWide ? 7.-1.5*Tight : 5.65+.78*Open);
        const double Look = bEyes ? 13.-6.*Tight : (bWide ? 4.-2.*Tight : 2.75-1.25*Tight);
        Rig = VisualAt(Metres-Dir*Gap) + FVector::UpVector*(bEyes ? 156. : (bWide ? 295. : 180.));
        Aim = VisualAt(Metres+Dir*Look) +
            FVector::UpVector*(bEyes ? 156.-4.6*Look : (bWide ? 124. : 102.+53.*Open));
        Field=bEyes ? 83.f : (bWide ? 73.f : 65.f+10.f*float(Open));
        DrivPhotoAngle(Metres,Base,Tangent,Rig,Aim,Field,bSideShot);
    }
    // Stay on the carriageway, including through hairpins. The side camera
    // travels on the opposite lane, where roadside posts cannot cut across it.
    else if (CameraMode==3 && !(Tour.Active && Tour.InTraffic(Metres,bReturning)) && !(bRing3 && Metres>4620. && Metres<11850.))
    {
        const auto View=DrivSideCamera::Evaluate(CameraLane,Metres,bReturning);
        Rig=View.Rig;
        Aim=View.Aim;
        Field=View.Fov;
    }
    else
    {
        const auto View=DrivCamera::Evaluate(CameraLane,Metres,bReturning,CameraMode,IsTryvann());
        Rig=View.Rig;
        Aim=View.Aim;
        Field=View.Fov;
        if(bTrack && CameraMode==0) Field=73.;
        if((IsTryvann() || bValley) && (CameraMode==0 || CameraMode==2))
        {
            const double Left=RouteLength()-Metres;
            const double High=1.-FMath::SmoothStep(32.,132.,Left);
            const double ViewDeck=FMath::SmoothStep(26.,63.,Left)*(1.-FMath::SmoothStep(116.,188.,Left));
            const FVector Side=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
            const double Parking=bReturning?FMath::SmoothStep(68.,124.,Left)*(1.-FMath::SmoothStep(315.,399.,Left)):0.;
            Rig+=FVector::UpVector*(High*155.+Parking*131.)+Side*(High*118.);
            Aim.Z+=High*48.+Parking*36.+ViewDeck*77.;
            Aim-=Side*(High*94.);
            Field+=High*14.+Parking*9.+ViewDeck*9.;
        }
        // The tours have a separate 628 m return lane around the car park.
        // Map the camera to mountain metres, never to the total ride odometer.
        if(CameraMode==0 && (IsTryvann() || bValley || (Tour.Active && !bReturning))){
            const double XLocal=Metres-(Tour.Active?Tour.Climb():bValley?Valley.Climb:0.);
            const bool TourDown=Tour.Active && XLocal>FDrivValley::Finish;
            const bool Down=TourDown || bReturning;
            double Hill=XLocal;
            if(TourDown){
                constexpr double BackJoin=FDrivValley::Finish+628.;
                Hill=FDrivValley::Access+(BackJoin-XLocal)*(XLocal<BackJoin?FDrivValley::SummitLength/628.:1.);
            }
            auto Band=[&](double A,double B,double C,double D){
                return FMath::SmoothStep(A,B,Hill)*(1.-FMath::SmoothStep(C,D,Hill));
            };
            const double Large=Down?Band(2740.,2825.,2990.,3050.):Band(2390.,2535.,2648.,2770.);
            const double Chapel=Down?0.:Band(2770.,2820.,2890.,2970.);
            const double NormalHill=Down?0.:Band(2950.,3018.,3065.,3155.);
            const double Cafe=Down?Band(4460.,4510.,4570.,4650.):Band(4260.,4365.,4420.,4520.);
            const double Lift=Down?Band(5660.,5750.,5890.,5984.):Band(5575.,5690.,5805.,5900.);
            // The uphill view includes the access on the left and the first portal ahead.
            // A QA-only marker reproduces the 0.4.9.0 camera when comparing paired frames.
            static const bool MatchCamera49=FPlatformMisc::GetEnvironmentVariable(TEXT("BROSTEIN_QA_MATCH49"))==TEXT("1");
            const double Yaw=(Down?1.:-1.)*(Large*(Down?.60:(MatchCamera49?.728:.59))+Chapel*.105+NormalHill*.19-Cafe*(Down?.29:.55))+Lift*.244;
            const double Interest=FMath::Min(1.,Large+Chapel+NormalHill+Cafe+Lift);
            if(Interest>0.){
                const FVector Axis=(Base-Rig).GetSafeNormal2D();
                const FVector Right=FVector::CrossProduct(FVector::UpVector,Axis);
                const double Arm=(Base-Rig).Size2D();
                const FVector Gaze=Axis*std::cos(Yaw)+Right*std::sin(Yaw);
                const FVector Screen=FVector::CrossProduct(FVector::UpVector,Gaze);
                const double Lead=(Aim-Base).Size2D();
                Rig+=(Axis-Gaze)*Arm;
                const double Pan=(Down?1.:-1.)*(Large*((Down || MatchCamera49)?1.16:.85)+Chapel*.17+NormalHill*.21-Cafe*.71)+Lift*.33;
                const FVector Target=Base+Gaze*Lead+Screen*(Pan*100.);
                Aim.X=FMath::Lerp(Aim.X,Target.X,Interest);Aim.Y=FMath::Lerp(Aim.Y,Target.Y,Interest);
                Rig.Z+=Large*67.+Chapel*35.+NormalHill*22.+Cafe*41.+Lift*19.;
                Aim.Z+=Large*(Down?149.:107.)+Chapel*52.+NormalHill*47.+Cafe*53.+Lift*33.;
                Field+=Large*(IsTryvann() && !Down?(MatchCamera49?12.:14.):19.)+Chapel*4.+NormalHill*6.+Cafe*11.+Lift*6.;
            }
        }
        if (bValley && CameraMode==0 && Metres<Valley.Camp)
        {
            // Open a view to the left across the fairways and the lake.
            // Keep the rider and the upcoming turn in the shot at all times.
            const bool Homeward=Metres>Valley.Skanse;
            const double D=Homeward ? Valley.Camp-Metres : Metres;
            const double Pan=FMath::SmoothStep(176.,237.,D)*(1.-FMath::SmoothStep(365.,451.,D))+
                FMath::SmoothStep(592.,710.,D)*(1.-FMath::SmoothStep(1100.,1210.,D))+
                .77*FMath::SmoothStep(1250.,1350.,D)*(1.-FMath::SmoothStep(1480.,1575.,D));
            const FVector Y=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal()*(Homeward?-1.:1.);
            Rig+=(Y*243.+FVector::UpVector*92.)*Pan;
            Aim+=(-Y*104.+FVector::UpVector*24.)*Pan;
            Field+=15.*Pan;
            const double Lake=FMath::SmoothStep(644.,735.,D)*(1.-FMath::SmoothStep(855.,943.,D));
            Rig+=(Y*138.+FVector::UpVector*106.)*Lake;
            Aim-=Y*(98.*Lake);
        }
        if(Tour.Active && CameraMode==0){
            const double D=Tour.RingAt(Metres,bReturning);
            const FVector Side=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
            const double Ring=FMath::SmoothStep(4860.,5020.,D)*(1.-FMath::SmoothStep(13870.,14000.,D));
            const double Stand=FMath::SmoothStep(9620.,9755.,D)*(1.-FMath::SmoothStep(9950.,10090.,D));
            const double Pitch=FMath::SmoothStep(14260.,14325.,D)*(1.-FMath::SmoothStep(14382.,14468.,D));
            const double Restaurant=FMath::SmoothStep(18765.,18855.,D);
            const double Facing=bReturning || (Tour.Special && Metres>Tour.Peak())?-1.:1.;
            const double Look=(Stand+Pitch-Restaurant*.65)*Facing;
            Rig+=Side*(Ring*35.-Look*133.)+FVector::UpVector*(Ring*33.+FMath::Abs(Look)*112.);
            Aim+=Side*(-Ring*58.+Look*154.)+FVector::UpVector*(Ring*27.+FMath::Abs(Look)*56.);
            Field+=10.*Ring+13.*FMath::Abs(Look);
        }
        else if (IsOsloNorth() && CameraMode==0)
        {
            auto Window=[&](double A,double B,double Ramp){
                return FMath::SmoothStep(A-Ramp,A,Metres)*(1.-FMath::SmoothStep(B,B+Ramp,Metres));
            };
            const FVector Side=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
            // Leave room for overtaking vehicles. Turn the lens towards the lakeside ruins and the stands.
            const double Ring=bRing3?Window(5010.,11640.,80.):0.;
            const double Focus=bDawn?Window(674.,742.,52.):bRing3?Window(9755.,9950.,140.):Window(11920.,11998.,55.)+Window(12494.,12568.,52.);
            const double Lake=bMaridalen?Window(2820.,3540.,184.)-Window(14080.,14760.,156.):0.;
            Rig+=Side*(Ring*35.-Focus*151.-Lake*86.)+FVector::UpVector*(Ring*33.+Focus*103.+FMath::Abs(Lake)*111.);
            Aim+=Side*(-Ring*58.+Focus*167.+Lake*104.)+FVector::UpVector*(Ring*27.+Focus*77.+FMath::Abs(Lake)*45.);
            Field+=10.*Ring+12.*Focus+13.*FMath::Abs(Lake);
            if(bDawn){
                // A left glance over the coast, eased back before the bend.
                const double Glance=Window(23183.,23208.,62.)+.45*(Window(20136.,20178.,75.)+Window(21685.,21732.,80.));
                Rig+=(Side*236.+FVector::UpVector*153.)*Glance;
                Aim+=(-Side*185.+FVector::UpVector*62.)*Glance;
                Field+=14.*Glance;
            }
        }
        if(CameraMode==0 && (bHamar || InSpain())){
            // Ease into the arena and seafront views. Stay inside the lane
            // through tight corners, with the rider in the lower third.
            const FVector Across=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
            const double Straight=1.-FMath::SmoothStep(.008,.055,FMath::Abs(Bend));
            auto ViewBand=[&](double From,double To,double Ramp){
                return FMath::SmoothStep(From-Ramp,From,Metres)*(1.-FMath::SmoothStep(To,To+Ramp,Metres));
            };
            if(bHamar){
                const double Arena=1.-FMath::SmoothStep(30.,71.,FMath::Min(Metres,RouteLength()-Metres));
                const double Banner=ViewBand((bHamarLong?61944.:DrivGasbu::Gate)-88.,bHamarLong?61944.:DrivGasbu::Gate,46.);
                Rig.Z+=Arena*48.+Banner*51.;
                Aim+=FVector::UpVector*(Arena*44.+Banner*52.)-Across*(Arena*156.);
                Field+=Arena*17.+Banner*6.;
            }else{
                const bool West=AxarquiaId==TEXT("torrox-competa");
                double Coast=West?-ViewBand(1460.,11440.,230.):ViewBand(1470.,6450.,220.);
                if(AxarquiaId==TEXT("torrox-gran-vuelta"))Coast+=ViewBand(57120.,65700.,250.);
                if(InCalpe()){
                    Coast=ViewBand(1460.,CalpeId==TEXT("calpevall")?12450.:7450.,220.);
                    if(OnRates())Coast+=ViewBand(66600.,72900.,200.)-.92*ViewBand(33960.,36170.,160.);
                }
                const double Pan=Coast*Straight;
                Rig+=FVector::UpVector*(29.+FMath::Abs(Pan)*59.)-Across*(Pan*63.);
                Aim+=Across*(Pan*97.)+FVector::UpVector*(22.+FMath::Abs(Pan)*15.);
                Field+=4.+FMath::Abs(Pan)*9.;
                // Look into El Pino from the road. Blend across the timing
                // line so an uninterrupted second lap has no camera cut.
                const double Gate=InCalpe()?0.:1.-FMath::SmoothStep(2.,23.,FMath::Min(Metres,RouteLength()-Metres));
                Rig+=Gate*(Across*92.+FVector::UpVector*88.-Tangent*135.);
                Aim+=Gate*(FVector::UpVector*54.-Across*164.);
                Field+=Gate*11.;
            }
        }
        if(bKopparen && CameraMode==0 && Metres<235.)
        {
            const double Ice=1.-FMath::SmoothStep(73.,106.,Metres);
            const double Gate=FMath::SmoothStep(90.,109.,Metres)*(1.-FMath::SmoothStep(164.,185.,Metres));
            const double Kiosk=FMath::SmoothStep(170.,198.,Metres)*(1.-FMath::SmoothStep(207.,231.,Metres));
            const FVector Right=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
            // Pan gently from the ice back to the exit. Follow the arc through the portal.
            Aim+=Right*(Dir*(Kiosk*194.-Ice*231.));
            Rig+=FVector::UpVector*(Ice*73.+Kiosk*36.);
            Field+=Ice*10.+Kiosk*9.+Gate*6.;
            Rig=FMath::Lerp(Rig,VisualAt(Metres-Dir*4.65)+FVector::UpVector*206.,Gate);
            Aim=FMath::Lerp(Aim,VisualAt(Metres+Dir*3.2)+FVector::UpVector*115.,Gate);
        }
    }
    // Ease up over the last crest, keeping the cyclist in the lower
    // half of the picture. The eyes and side views retain their own rigs.
    if(bKopparen && !IsPhotoTour() && !bSideShot && (CameraMode==0 || CameraMode==2) && Metres>8950.)
    {
        const double Ridge=FMath::SmoothStep(8950.,9180.,Metres);
        const double Summit=FMath::SmoothStep(9585.,9718.,Metres);
        const double Panorama=CameraMode==2?1.:.62;
        const double Lift=(Ridge*78.+Summit*272.)*Panorama;
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
        const double West=FMath::SmoothStep(9100.,9190.,Metres)*(1.-FMath::SmoothStep(9400.,9480.,Metres));
        Rig.Z+=Lift;
        Aim.Z+=Lift*.38;
        Aim-=Right*(Dir*West*138.);
        Field+=5.*Ridge+6.*Summit;
    }
    // Editorial stills. A lens and a rider-relative dolly position per take.
    // All distances are centimetres, with the tyres still on the live course.
    if (bQuickShots && FParse::Param(FCommandLine::Get(),TEXT("DrivHero")))
    {
        const FString Key=FString::Printf(TEXT("DrivCam%d="),CaptureN);
        FString Lens;
        TArray<FString> V;
        if (FParse::Value(FCommandLine::Get(),*Key,Lens,false) &&
            Lens.ParseIntoArray(V,TEXT(","),false)==6)
        {
            const FVector Across=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
            Rig=Base-Tangent*FCString::Atod(*V[0])+Across*FCString::Atod(*V[1])
                +FVector::UpVector*FCString::Atod(*V[2]);
            const FVector ScreenX=FVector::CrossProduct(FVector::UpVector,Base-Rig).GetSafeNormal();
            Aim=Base+ScreenX*FCString::Atod(*V[3])+FVector::UpVector*FCString::Atod(*V[4]);
            Field=FMath::Clamp(FCString::Atod(*V[5]),26.,92.);
        }
    }
    const int32 Outlook=Lookout();
    if(!Outlook)VistaMode=0;
    // Ride camera retains a clear view of the road. U lets the player
    // look out across the city without rotating the physics or rider.
    if(Outlook && !IsPhotoTour()){
        const FVector Up=FVector::UpVector;
        const double Datum=IsTryvann()?139.5:0.;
        if(!VistaMode && (CameraMode==0 || CameraMode==2) && !bSideShot){
            const double Peak=Outlook==2 ? FMath::SmoothStep(320.,368.,Base.Z*.01) :
                FMath::SmoothStep(3420.,3780.,Base.X*.01);
            const double Lift=Peak*(CameraMode==2?650.:154.);
            Rig+=Up*Lift;
            Aim+=Up*(Lift*.76);
            Field+=4.*Peak;
        }
        if(VistaMode){
            const FVector Target=VistaMode==3 ? (Outlook==2 ? FVector(4014.,-320.,599.) : FVector(696.,7294.,374.)) :
                VistaMode==2 ? FVector(-4940.,4400.,20.) : FVector(-9850.,1910.,0.);
            Rig=Base+Up*(VistaMode==1?3050.:4680.);
            const FVector Ray=(Target-Up*Datum)*100.-Rig;
            Rig+=Ray.GetSafeNormal2D()*3400.;
            Aim=Rig+Ray;
            if(VistaMode==1)Aim.Z-=Ray.Size2D()*.042;
            Field=VistaMode==1?57.:VistaMode==2?12.:(Outlook==2?8.5:12.);
        }
    }
    if(bHamar){
        const double NearDoor=FMath::Min(Metres,RouteLength()-Metres);
        const double Indoor=1.-FMath::SmoothStep(63.,125.,NearDoor);
        Cam->PostProcessSettings.AutoExposureBias=float(.18-.8*Indoor);
    }
    if(Visuals)Visuals->Camera(*this,Base,Tangent,Rig,Aim,Field);
    if((InFlanders() || InNetwork()) && !IsPhotoTour()){
        const double Near=1.-FMath::SmoothStep(10.,62.,FMath::Min(Metres,RouteLength()-Metres));
        if(CameraMode==0){Rig.Z+=Near*94.;Aim.Z+=Near*61.;Field+=Near*10.;}
        const double Energy=Graphics.Motion && !(InNetwork() && Network->FrSteady)?CobblesMotion():0.;
        if(Energy>0.){
            // A short, damped fork response drives pitch rather than zoom
            // or roll. Limit angular movement regardless of camera distance.
            const double P=Seconds*18.7+.82*Distance;
            const double Vibration=.69*FMath::Sin(P)+.31*FMath::Sin(1.61*P+.41)
                                   +.19*FMath::Sin(2.07*P+.74*FMath::Sin(.31*P));
            const FVector RoadSide=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
            const double YawJitter=.33*FMath::Sin(.79*P+.5);
            const FVector Pulse=Energy*(FVector::UpVector*Vibration+RoadSide*YawJitter);
            const double Separation=(Aim-Rig).Size();
            Rig+=Pulse*1.33;
            Aim+=Pulse*(1.33-.0022*Separation);
        }
    }
    if(InNetwork() && bPausedRide && !IsPhotoTour() && Metres>=RouteLength()-.1 && !Network->City){
        Rig=Base+Tangent*660.+FVector::UpVector*337.;Aim=Base-Tangent*330.+FVector::UpVector*126.;Field=74.;
    }
    if(InNetwork() && Network->Ferry){
        const FVector From47(-12032.,5070.,3.),To47(-12859.,7528.,3.);
        FVector Across47=(To47-From47).GetSafeNormal();
        FVector Boat47=FMath::Lerp(From47+Across47*57.,To47-Across47*57.,FMath::Clamp(Network->FerryTime/8.,0.,1.))*100.;
        Aim=Boat47+FVector::UpVector*320.;
        Rig=Aim-Across47*8400.+FVector::CrossProduct(FVector::UpVector,Across47)*4600.+FVector::UpVector*2900.;
        Field=66.;
    }
    Cam->SetWorldLocationAndRotation(Rig, (Aim-Rig).Rotation());
    Cam->SetFieldOfView(float(Field));
    if(IsTryvann() && !CityEvent) Traffic.Pose(*this);
}
