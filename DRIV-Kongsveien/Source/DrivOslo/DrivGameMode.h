#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "DrivSegment.h"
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

 double Metres = 0, Seconds = 0, Climbing = 0, Power = 300, Speed = 0, Grade = 0;
 double Rpm = 0, Bpm = 0, Work = 0, Mass = 90;
 bool bPausedRide = true, bLive = false, bDropped = false, bDataReady = false;
 double Distance = 0, NPower = 0, HeartSeconds = 0, HeartSum = 0, Difficulty = 1;
 bool bReturning = false, bHideHUD = false, bMaterialReady = false, bMuted = false;
 bool MapIsVisible() const {return StreetMapMode!=0;}
 bool bHeadlamp = false;
 TWeakObjectPtr<class USpotLightComponent> HelmetBeam;
 void UpdateHeadlamp(const FVector& Base,const FRotator& Lean);
 friend struct FDrivTraffic;
 FDrivTraffic Traffic;
 int32 StreetFrame=0;
 double StreetElapsed=0.;
 FDrivSession Session;
 void SetupTraining();
 void MakePacer();
 void TrainingFrame();
 void PoseRival();
 bool ResumeRide();
 bool WriteSnapshot();
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> RivalMesh;
 TArray<FColor> RivalKit[2];

 FDrivGroupRide GroupRide;
 FDrivDock Dock;
 FDrivSegment ClimbTimer;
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
 int32 StreetMapMode = 0;
 FVector MapPoint(double D) const { return LaneAt(D); }
 bool IsPhotoTour() const { return PhotoIndex >= 0; }
 double TargetGrade() const { return Grade * Difficulty; }
 double Circuit() const {return (Path.Num()-1)*2.;}
 double ElevationAt(double D) const { return Path.IsEmpty() ? 0.0 : At(D).Z * .01; }
private:
 UPROPERTY() TObjectPtr<USoundWaveProcedural> ForestWave;
 UPROPERTY() TObjectPtr<UAudioComponent> ForestAudio;
 TSharedPtr<struct FU3Mix> U3Mix;
 TArray<uint8> ForestPCM;
 int32 ForestCursor=0;
 bool bForestStarted=false, bForestPaused=false;
 void StartForest(); void U3TrainingCue(bool End);
 void UpdateForest();
 void StopForest();
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Land;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> OsloSanta;
 double LastWave=-1.;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Autumn;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Leaves;
 TArray<FVector> LeafPoints, LeafNormals;
 TArray<FColor> LeafColours;
 double LeafStation=-1., LeafTime=-1.;
 void UpdateLeaves(bool bInitial);
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Rider;
 UPROPERTY() TObjectPtr<UCameraComponent> Cam;
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Pacers;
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
 void Animate(bool bFirst);
 void Pose();
 void PoseGroup();
 void ReadDevice(int32 Shift=0);
 void AddLighting();
};

