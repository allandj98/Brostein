#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "DrivSegment.h"
#include "FtpHill.h"
#include "DrivRiders.h"
#include "DrivSession.h"
#include "DrivTraffic.h"
#include "Solerna.h"
#include "DrivGameMode.generated.h"

class UCameraComponent;
class UMaterialInterface;
struct FSolaraStream;

struct FSolaraTour
{
    FString Title;
    int32 Hours=0;
    double Length=0., Ascent=0.;
};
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
 friend struct FDrivTraffic;
 FDrivTraffic Traffic;
 int32 StreetFrame=0;
 double StreetElapsed=0.;
 FDrivSession Session;
 FDrivDock Dock;
 bool bSensorOnly=false;
 FDrivSegment ClimbTimer;
 FFtpEffort Ftp;
 int32 PanelMode = 0, Lap = 1;
 bool IsPhotoTour() const { return PhotoIndex >= 0; }
 int32 RouteId=1, Kit=0, Helmet=0, BikePaint=0, Complexion=0;
 bool bShowcase=false;
 bool bFtpPreview=false;
 bool bAtlas=false, bGarage=false, bFinished=false;
 FString TourError;
 TArray<FSolaraTour> Tours;
 TSharedPtr<FSolernaGraph,ESPMode::ThreadSafe> IslandMap;
 TSharedPtr<FSolernaRide> Island;
 bool IslandMenu=false;
 double MinHeight=0., MaxHeight=1.;
 double CourseLength() const { return (Path.Num()-1)*2.; }
 double TargetGrade() const { return RouteId==FtpHill::Id ? Grade : Grade * Difficulty; }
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
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Land;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Autumn;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Rider;
 UPROPERTY() TObjectPtr<UCameraComponent> Cam;
 TArray<FVector> Path, Positions, Normals;
 TArray<FVector> UpLane, DownLane;
 TArray<FVector3f> Animation;
 TArray<uint8> HeroMotion;
 FDrivRiders Hero;
 FDrivEffort HeroEffort;
 TArray<int32> Indices;
 TArray<double> Samples;
 double WindowSum = 0, FourthSum = 0, SampleTime = 0, SampleJoules = 0;
 int32 SampleCount = 0, WindowCount = 0;
 void ResetRide(double Start);
 void MoveRide(double Dt);
 void CheckFtp();
 void UpdateFtpPreview(float Dt,bool bStart);
 void SaveFtpResult() const;
 void RecordPower(double Dt);
 int32 PhotoIndex = -1, PreviousCamera = 0;
 double PhotoTimer = 0., PreviousMetres = 0.;
 bool bPreviousReturn = false, bBatchPhotos = false;
 void UpdatePhotos(float Delta, bool bToggle);
 void UpdateGrade();
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Tiles;
 UPROPERTY() TObjectPtr<UMaterialInterface> PaintMat;
 UPROPERTY() TObjectPtr<UMaterialInterface> RockMat;
 TSharedPtr<FSolaraStream> Stream;
 TArray<FColor> Original;
 TArray<int32> SmoothGroup;
 TArray<FVector> WeightedNormals;
 void LoadCatalog();
 bool SetRoute(int32 Id);
 void StreamRoad();
 bool SetIsland(int32 Id);
 void ResetIsland(int32 StartEdge=0);
 void AddIslandEdge(int32 Id);
 void IslandInput(APlayerController* PC);
 void ChooseIslandTurn();
 void StreamIsland();
 void CheckIsland();
 void Dress(bool bSave);
 bool HandleMenus(APlayerController* PC);
 void FrameRider(FVector Base,FVector Tangent,FVector& Rig,FVector& Aim,double& Field) const;
 TArray<FColor> Colours;
 int32 NumVerts=0, NumFrames=0, CameraMode=0;
 double Phase=0, LastPacket=-100, LastSent=-100, DemoWatts=300;
 FSocket* Socket=nullptr;
 FVector At(double Dist) const;
 FVector LaneAt(double Dist) const;
 double Curvature(double Dist) const;
 bool ReadData();
 void Animate(bool bFirst);
 void Pose();
 void ReadDevice(int32 Shift=0);
 void AddLighting();
};
