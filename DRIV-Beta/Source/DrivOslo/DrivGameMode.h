#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "CalpeRatesBoard.h"
#include "Kopparen.h"
#include "DrivValley.h"
#include "OsloTour.h"
#include "DrivRiders.h"
#include "DrivShowcase.h"
#include "DrivCadence.h"
#include "DrivGroupCycle.h"
#include "DrivGroupRide.h"
#include "DrivPackPath.h"
#include "DrivPackTravel.h"
#include "DrivEffort.h"
#include "DrivSession.h"
#include "DrivTraffic.h"
#include "OsloRoam.h"
#include "OsloWeather.h"
#include "LiveDraft5A.h"
#include "OsloJournal.h"
#include "OsloGestures.h"
#include "Network47.h"
#include "DrivGameMode.generated.h"
class UCameraComponent;
class UProceduralMeshComponent;
class FSocket;
class UTexture2D;
class USoundWaveProcedural;
class UAudioComponent;

UCLASS()
class DRIVOSLO_API ADrivGameMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 ADrivGameMode();
};

UCLASS()
class DRIVOSLO_API ADrivHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
 virtual void BeginPlay() override;
private:
 UPROPERTY() TObjectPtr<UTexture2D> Numerals;
 TSharedPtr<class FStreetAtlas> StreetAtlas;
};

UCLASS()
class DRIVOSLO_API ADrivPawn : public APawn
{
 GENERATED_BODY()
public:
 ADrivPawn();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaTime) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;

 friend struct FOsloRoam;
 friend struct FOsloWeather;
 friend struct FOsloJournal;
 friend struct FOsloGestures;
 void U3TrainingCue(bool End);
 friend struct FU3Scene;
 TSharedPtr<struct FU3Scene> Visuals;
 TSharedPtr<struct FU3Mix> U3Mix;
 FOsloRoam Roam;
 FOsloWeather Atmos;
 int32 CityEvent=0; // Route/lighting choice only. No synthetic field.
 FOsloJournal Journal;
 FOsloGestures Gestures;
 bool bFree=false;
 bool InOslo()const {return IsTryvann() || IsOsloNorth() || bValley;}
 FVector MapPoint(double S)const{return At(S);}
 FDrivValley Valley;
 FOsloTour Tour;
 bool bMaridalen=false, bRing3=false, bDawn=false, bEnebakk=false;
 // Only exposed when the launcher has requested live progress.
 int32 StreamGroup=0,StreamCount=0,StreamReady=0;
 bool bStreamLite=false;
 bool BuildHamar();
 void UpdateHamar();
 FDrivValley::Marker ScenicTarget() const;
 const double* SpainViews() const;
 TSharedPtr<FNetwork47> Network;
 bool InNetwork()const{return Network.IsValid();}
 bool LoadNetwork();
 void NetworkTile(int32 Tile,UProceduralMeshComponent* Dest);
 void NetworkMotion();
 bool NetworkContinue(const FString& Next);
 FString FlandersId;
 TSharedPtr<struct FFlandersCourse> Ronde;
 bool InFlanders() const {return !FlandersId.IsEmpty();}
 bool OnCobbles() const;
 double CobblesMotion() const;
 double FlandersCrowd() const;
 const double* RondeViews() const;
 bool LoadFlanders();
 void BuildFlanders(int32 Tile, UProceduralMeshComponent* Dest);
 FString CalpeId;
 bool InCalpe() const {return !CalpeId.IsEmpty();}
 bool InSpain() const {return !AxarquiaId.IsEmpty();}
 bool IsOsloLoop() const {return InFlanders() || InSpain() || bMaridalen || bDawn;}
 bool bPanoramaReady=false;
 int32 VistaMode=0;
 // The short climb uses Gressbanen as its height datum. Other Oslo routes use sea level.
 int32 Lookout() const {
    if(!bPanoramaReady || Path.IsEmpty())return 0;
    const FVector Point=At(Metres)*.01;
    if((Tour.Active || bFree) && FVector::DistSquared2D(Point,FVector(696.,7294.,0.))<850.*850. && Point.Z>295.)return 2;
    if((bFree || Tour.Active || bValley || IsTryvann()) && Point.X>2360. && FMath::Abs(Point.Y)<770.)return 1;
    return 0;
 }
 bool IsOsloNorth() const {return bFree || bEnebakk || bMaridalen || bDawn || bRing3 || Tour.Active;}
 bool bHamar=false,bHamarLong=false,bHamarAgain=false,bHamarFriend=false;
 double HamarMeet=-100., HamarNext=86.;
 FVector HamarTag=FVector::ZeroVector;
 bool bValley=false, bKopparen=false, bTrack=false, bLyse=false, bReverse=false, bLyseOpp=false;
 double LastLapTime=0., LapStartTime=0., BestLapTime=0., AltMin=0., AltMax=0.;
 bool IsTryvann() const { return !InNetwork() && !InFlanders() && !bHamar && !InSpain() && !bTrack && !bLyse && !bKopparen && !bValley && !IsOsloNorth(); }
 bool OnGravel() const { return InNetwork()?Network->At(Metres).Gravel:bKopparen ? Kopparen::IsGravel(Metres) : Session.bGravel; }
 double RouteLength() const { return (Path.Num()-1)*2.; }
 double Metres = 0, Seconds = 0, Climbing = 0, Power = 300, Speed = 0, Grade = 0;
 double Rpm = 0, Bpm = 0, Work = 0, Mass = 90;
 bool bPausedRide = true, bLive = false, bDropped = false, bDataReady = false;
 double Distance = 0, NPower = 0, HeartSeconds = 0, HeartSum = 0, Difficulty = 1;
 bool bReturning = false, bHideHUD = false, bMaterialReady = false, bMuted = false;
 bool MapIsVisible() const {return Journal.Map!=0;}
 bool bHeadlamp = false;
 TWeakObjectPtr<class USpotLightComponent> HelmetBeam;
 void UpdateHeadlamp(const FVector& Base,const FRotator& Lean);
 friend struct FDrivTraffic;
 FDrivTraffic Traffic;
 int32 StreetFrame=0;
 double StreetElapsed=0.;
 const TCHAR* SpainMapId() const {return *AxarquiaId;}
 FDrivSession Session;
 void SetupTraining();
 void MakePacer();
 void TrainingFrame();
 void PoseRival();
 void PoseCalpeCamp();
 bool SpainTeamOnRoad() const;
 TSharedPtr<struct FCalpeCamp> CalpeCamp;
 bool ResumeRide();
 bool WriteSnapshot();
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> RivalMesh;
 TArray<FColor> RivalKit[2];
 FDrivGroupRide GroupRide;
 FDrivDock Dock;
 FDrivSegment ClimbTimer;
 FCalpeBoard Rates;
 bool OnRates() const {return CalpeId==TEXT("calperates");}
 int32 Style=0;
 bool bSensorCheck=false, bSensorOnly=false;
 int32 SensorPhase=0;
 double SensorCheckStart=0.;
 bool bShowcase=false, bSideShot=false;
 int32 CaptureLimit=0, CaptureN=0, CaptureWarm=60, CaptureHz=30;
 bool bQuickShots=false, bBench=false;
 double BenchTime=0.;
 int32 BenchFrames=0;
 TArray<float> BenchSamples;
 DrivShowcase::Timeline Showcase;
 FDrivCadence Drive;
 FDrivGroupCycle GroupCycle;
 FDrivEffort Effort;
 int32 PanelMode = 0, Lap = 1;
 bool IsPhotoTour() const { return PhotoIndex >= 0; }
 double TargetGrade() const { return Grade * Difficulty; }
 double ElevationAt(double D) const { return Path.IsEmpty() ? 0.0 : At(D).Z * .01; }
private:
 UPROPERTY() TObjectPtr<USoundWaveProcedural> ForestWave;
 UPROPERTY() TObjectPtr<UAudioComponent> ForestAudio;
 TArray<uint8> ForestPCM;
 int32 ForestCursor=0;
 bool bForestStarted=false, bForestPaused=false;
 void StartForest();
 void UpdateForest();
 void StopForest();
 TSharedPtr<struct FDrivDetailStream> SceneryStream;
 FString AxarquiaId;
 TArray<uint8> SpainBytes, SpainTownBytes, SpainGreenBytes;
 TArray<int32> SpainLoaded;
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> SpainTiles;
 int32 SpainCenter=INDEX_NONE;
 bool LoadSpain();
 bool BuildSpainTile(int32 TileIndex, UProceduralMeshComponent* Destination);
 bool StreamSpain();
 TArray<uint8> HamarRoad,HamarFlora;
 TArray<int32> HamarOffsets,HamarModels,HamarSlots;
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> HamarActors;
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> HamarTiles;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Land;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Autumn;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Leaves;
 TArray<FVector> LeafPoints, LeafNormals;
 TArray<FColor> LeafColours;
 double LeafStation=-1., LeafTime=-1.;
 void UpdateLeaves(bool bInitial);
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Rider;
 UPROPERTY() TObjectPtr<UCameraComponent> Cam;
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Pacers;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> SignHolders;
 TArray<FVector> Path;
 TArray<uint8> MotionBytes, PackBytes;
 FDrivRiders HeroBuffers, PackBuffers;
 FDrivPackTravel PackTravel;
 DrivPackPath::Cache GroupPoses[FDrivRiders::Count+1];
 const DrivPackPath::Pose& PacerAt(int32 K,double S);
 TArray<FVector> UpLane, DownLane;
 TArray<double> Samples;
 double WindowSum = 0, FourthSum = 0, SampleTime = 0, SampleJoules = 0;
 int32 SampleCount = 0, WindowCount = 0;
 void ResetRide(double Start);
 void MoveRide(double Dt);
 void RecordPower(double Dt);
 int32 PhotoIndex = -1, PreviousCamera = 0;
 double PhotoTimer = 0., PreviousMetres = 0.;
 bool bPreviousReturn = false, bBatchPhotos = false;
 void UpdatePhotos(float Delta, bool bToggle);
 void UpdateGrade();
 double Rise=0., LoadBlend=0., Support=0.;



 int32 CameraMode=0;
 double Phase=0, LastPacket=-100, LastSent=-100, DemoWatts=300;
 FSocket* Socket=nullptr;
 FVector At(double Dist) const;
 FVector LaneAt(double Dist) const;
 FVector VisualAt(double Dist) const;
 double Curvature(double Dist) const;
 bool ReadData();
 void PrepareLanes();
 void Animate(bool bFirst);
 void Pose();
 void PoseGroup();
 void ReadDevice(int32 Shift=0);
 void AddLighting();
};
