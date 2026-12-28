#include "DrivGameMode.h"
#include "DrivScenery.h"
#include "DrivAutumn.h"
#include "DrivRoadFrame.h"
#include "SolaraMesh.h"
#include "SolaraTerrain.h"
#include "SolaraRoad.h"
#include "SolaraLandmarks.h"
#include "FtpLandmarks.h"
#include "FtpLandscape.h"
#include "Async/Async.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace SolaraWorld
{
    constexpr int32 Count=9, N=256, Ahead=5, Pad=64;
    struct FSection
    {
        FSolaraMesh Ground,Objects;
        int32 Tile=-1;
    };
    using FRoad=TSharedPtr<TArray<FVector>,ESPMode::ThreadSafe>;
    static FSection Make(FRoad Points,int32 Route,int32 Tile,bool bVista,bool bGravel=false)
    {
        FSection Result;
        Result.Tile=Tile;
        const int32 First=Tile*N,Last=FMath::Min(First+N,Points->Num()-1);
        if(Route==FtpHill::Id)
        {
            if(bVista) BuildFtpVista(Result.Objects,*Points,First);
            else
            {
                BuildFtpTerrain(Result.Ground,*Points,First,Last);
                SolaraRoad::Build(Result.Ground,Route,*Points,First,Last,bGravel);
                BuildFtpLandmarks(Result.Objects,*Points,First,Last);
            }
        }
        else if(bVista) BuildSolaraVista(Result.Objects,Route,*Points,First);
        else
        {
            BuildSolaraTerrain(Result.Ground,Route,*Points,First,Last);
            SolaraRoad::Build(Result.Ground,Route,*Points,First,Last,bGravel);
            BuildSolaraLandmarks(Result.Objects,Route,*Points,First,Last);
        }
        return Result;
    }
}

struct FSolaraStream
{
    SolaraWorld::FRoad Extended;
    int32 Current=-999;
    int32 Loaded[SolaraWorld::Count];
    TFuture<SolaraWorld::FSection> Distant,Near;
    FSolaraStream(){for(int32& K:Loaded) K=-1;}
};

void ADrivPawn::LoadCatalog()
{
    Tours.SetNum(FtpHill::Id+1);
    Tours[FtpHill::Id]={TEXT("FTP Hill"),1,FtpHill::Finish,FtpHill::Gain};
    Tours[0].Title=TEXT("Tryvann");
    Tours[0].Length=5590.;
    TArray<FString> Data;
    FFileHelper::LoadFileToStringArray(Data,*(FPaths::ProjectContentDir()/TEXT("DrivData/Solara/index.csv")));
    for(const FString& Line:Data)
    {
        TArray<FString> F;
        if(Line.ParseIntoArray(F,TEXT(","),false)!=6) continue;
        const int32 Id=FCString::Atoi(*F[0]);
        if(Id<1 || Id>9) continue;
        auto& Item=Tours[Id];
        Item.Title=F[1]; Item.Hours=FCString::Atoi(*F[2]);
        Item.Length=FCString::Atod(*F[3]); Item.Ascent=FCString::Atod(*F[4]);
    }
    auto Map=MakeShared<FSolernaGraph,ESPMode::ThreadSafe>();
    if(Map->Load())
    {
        IslandMap=Map;
        for(const auto& Tour:Map->Tours)
            Tours.Add(FSolaraTour{Tour.Title,0,double(Tour.Length),double(Tour.Ascent)});
    }
    FString Saved;
    const bool NewKit=FFileHelper::LoadFileToString(Saved,*(FPaths::ProjectSavedDir()/TEXT("SolaraKit2.txt")));
    if(NewKit || FFileHelper::LoadFileToString(Saved,*(FPaths::ProjectSavedDir()/TEXT("SolaraLook.txt"))))
    {
        TArray<FString> Bits;
        if(Saved.ParseIntoArray(Bits,TEXT(","),false)==4)
        {
            Kit=FMath::Clamp(FCString::Atoi(*Bits[0]),0,5);
            Helmet=FMath::Clamp(FCString::Atoi(*Bits[1]),0,3);
            BikePaint=NewKit ? FMath::Clamp(FCString::Atoi(*Bits[2]),0,2) : 0;
            Complexion=FMath::Clamp(FCString::Atoi(*Bits[3]),0,4);
        }
    }
}

bool ADrivPawn::SetRoute(int32 Id)
{
    TourError=TEXT("Rutefilen mangler eller inneholder ugyldige punkter.");
    if(!Tours.IsValidIndex(Id) || Tours[Id].Title.IsEmpty()) return false;
    if(Id>=FSolernaGraph::Free)return SetIsland(Id);
    const FString Name=Id ? FString::Printf(TEXT("Solara/%d.csv"),Id) : FString(TEXT("tryvann.csv"));
    const FString File=FPaths::ProjectContentDir()/TEXT("DrivData")/Name;
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*File) || Lines.Num()<2 || Lines.Num()>80000 ||
       (Lines.Num()-1)*2.!=Tours[Id].Length) return false;
    TArray<FVector> Next;
    Next.Reserve(Lines.Num());
    double Lowest=1.e9, Highest=-1.e9;
    for(const FString& Line:Lines)
    {
        TArray<FString> Fields;
        if(Line.ParseIntoArray(Fields,TEXT(","),false)!=3 ||
            !Fields[0].IsNumeric() || !Fields[1].IsNumeric() || !Fields[2].IsNumeric()) return false;
        const FVector P(FCString::Atod(*Fields[0]),FCString::Atod(*Fields[1]),FCString::Atod(*Fields[2]));
        if(P.ContainsNaN() || FMath::Abs(P.X)>80000. || FMath::Abs(P.Y)>40000. || FMath::Abs(P.Z)>5000.) return false;
        if(!Next.IsEmpty())
        {
            const FVector Step=P-Next.Last()*.01;
            if(FMath::Abs(Step.Size2D()-2.)>.08 || FMath::Abs(Step.Z)>.5) return false;
        }
        Next.Add(P*100.);
        Lowest=FMath::Min(Lowest,P.Z); Highest=FMath::Max(Highest,P.Z);
    }
    if(!Id && !FDrivRoadFrame::IsUsable(Next)) return false;
    if(Id==FtpHill::Id && (!Next[0].Equals(Next.Last(),.1) || FMath::Abs(Highest-Lowest-FtpHill::Gain)>.01)) return false;
    // Commit only once every point has been validated. A failed load cannot
    // affect the current session. Old worker tasks hold only immutable data.
    Island.Reset();
    RouteId=Id; Path=MoveTemp(Next); UpLane.Reset(); DownLane.Reset();
    MinHeight=Lowest; MaxHeight=FMath::Max(Lowest+1.,Highest);
    const double Crown=2.8*FMath::Square(1.52/FDrivRoadFrame::RoadEdge);
    for(int32 I=0;I<Path.Num();++I)
    {
        const FVector Across=SolaraRoad::RightAt(Path,I);
        const FVector Contact=Path[I]-FVector::UpVector*Crown;
        UpLane.Add(Contact+Across*152.);
        DownLane.Add(Contact-Across*152.);
    }
    Land->ClearAllMeshSections(); Autumn->ClearAllMeshSections();
    for(auto& Tile:Tiles) Tile->ClearAllMeshSections();
    Stream.Reset();
    if(!Id)
    {
        BuildDrivScenery(Land,Path,0.,Session.bGravel);
        BuildDrivAutumn(Autumn,Path);
    }
    else
    {
        using namespace SolaraWorld;
        Stream=MakeShared<FSolaraStream>();
        Stream->Extended=MakeShared<TArray<FVector>,ESPMode::ThreadSafe>();
        auto& P=*Stream->Extended;
        P.Reserve(Path.Num()+Pad*2);
        for(int32 I=Pad;I>=1;--I) P.Add(Id==FtpHill::Id?Path[Path.Num()-1-I]:Path[0]-(Path[1]-Path[0])*double(I));
        P.Append(Path);
        for(int32 I=1;I<=Pad;++I) P.Add(Id==FtpHill::Id?Path[I]:Path.Last()+(Path.Last()-Path[Path.Num()-2])*double(I));
        while(Tiles.Num()<=Count)
        {
            auto* Part=NewObject<UProceduralMeshComponent>(this);
            Part->SetupAttachment(GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(Tiles.Num()!=Count);
            Part->RegisterComponent();
            Tiles.Add(Part);
        }
    }
    TourError.Reset(); DemoWatts=Id?220.:300.; PanelMode=Id?1:0;
    bGarage=bAtlas=false; CameraMode=0;
    ResetRide(0.);
    Animate(true);
    UE_LOG(LogTemp,Display,TEXT("SOLARA: Ready %s, %.0f m, %.0f to %.0f m ASL"),*Tours[Id].Title,CourseLength(),MinHeight,MaxHeight);
    return true;
}

void ADrivPawn::StreamRoad()
{
    using namespace SolaraWorld;
    if(Island){StreamIsland();return;}
    if(!Stream) return;
    auto& S=*Stream;
    const int32 Station=(int32(Metres*.5)+Pad)/N;
    auto Upload=[&](const FSection& Data,bool Far)
    {
        if(Far) Data.Objects.Submit(Tiles[Count],0,PaintMat);
        else
        {
            const int32 Slot=Data.Tile%Count;
            Data.Ground.Submit(Tiles[Slot],0,RockMat);
            Data.Objects.Submit(Tiles[Slot],1,PaintMat);
            S.Loaded[Slot]=Data.Tile;
        }
    };
    if(S.Near.IsReady()) {Upload(S.Near.Get(),false); S.Near=TFuture<FSection>();}
    if(S.Distant.IsReady()) {Upload(S.Distant.Get(),true); S.Distant=TFuture<FSection>();}
    if(Station==S.Current) return;
    const bool Running=Station==S.Current+1 && !bPausedRide;
    S.Current=Station;
    const auto P=S.Extended;
    const bool bGravel=Session.bGravel;
    const int32 Id=RouteId;
    S.Near=TFuture<FSection>(); S.Distant=TFuture<FSection>();
    for(int32 I=FMath::Max(0,Station-3);I<=Station+Ahead;++I)
    {
        if(I*N>=P->Num()-1 || S.Loaded[I%Count]==I) continue;
        if(Running && I==Station+Ahead)
            S.Near=Async(EAsyncExecution::ThreadPool,[P,Id,I,bGravel](){return Make(P,Id,I,false,bGravel);});
        else Upload(Make(P,Id,I,false,bGravel),false);
    }
    for(int32 Slot=0;Slot<Count;++Slot)
    {
        if(S.Loaded[Slot]>=0 && (S.Loaded[Slot]<Station-3 || S.Loaded[Slot]>Station+Ahead))
        { Tiles[Slot]->ClearAllMeshSections(); S.Loaded[Slot]=-1; }
    }
    if(Running) S.Distant=Async(EAsyncExecution::ThreadPool,[P,Id,Station](){return Make(P,Id,Station,true);});
    else Upload(Make(P,Id,Station,true),true);
}

bool ADrivPawn::HandleMenus(APlayerController* PC)
{
    auto Key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Key(EKeys::G)) { if(bGarage) { bGarage=false; Animate(false); } bAtlas=!bAtlas; TourError.Reset(); return true; }
    if(bLocalKit && Key(EKeys::K)) { bAtlas=false; bGarage=!bGarage; CameraMode=0; Animate(false); return true; }
    if(bAtlas)
    {
        if(Key(EKeys::I)&&IslandMap){ IslandMenu=!IslandMenu;return true; }
        if(IslandMenu&&IslandMap)
        {
            const FKey Numbers[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            for(int32 I=0;I<10;++I) if(Key(Numbers[I])){SetRoute(FSolernaGraph::Free+I);return true;}
            if(Key(EKeys::Enter)||Key(EKeys::SpaceBar))bAtlas=false;
            return true;
        }
        if(Key(EKeys::F)) { SetRoute(FtpHill::Id); return true; }
        const FKey Keys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        for(int32 Id=0;Id<10;++Id) if(Key(Keys[Id])) { SetRoute(Id); return true; }
        if(Key(EKeys::Enter) || Key(EKeys::SpaceBar)) bAtlas=false;
        return true;
    }
    if(!bGarage) return false;
    if(Key(EKeys::Enter) || Key(EKeys::SpaceBar)) {bGarage=false; CameraMode=0;}
    else if(Key(EKeys::One)) Kit=(Kit+1)%6;
    else if(Key(EKeys::Two)) Helmet=(Helmet+1)%4;
    else if(Key(EKeys::Three)) BikePaint=(BikePaint+1)%3;
    else if(Key(EKeys::Four)) Complexion=(Complexion+1)%5;
    else if(Key(EKeys::C)) CameraMode=(CameraMode+1)%3;
    else return true;
    Dress(true);
    return true;
}

void ADrivPawn::FrameRider(FVector Base,FVector Tangent,FVector& Rig,FVector& Aim,double& Field) const
{
    const FVector Z=FVector::UpVector;
    const FVector R=FVector::CrossProduct(Z,Tangent).GetSafeNormal();
    if(bGarage)
    {
        const double A=CameraMode==0?-.18:(CameraMode==1?.92:-1.20);
        const FVector Side=Tangent*FMath::Sin(A)+R*FMath::Cos(A);
        Rig=Base+Side*323.+Z*96.;
        const FVector ScreenRight=FVector::CrossProduct(Z,-Side).GetSafeNormal();
        Aim=Base+Z*88.-ScreenRight*65.;
        Field=59.;
    }
    else if(bShowcase && (PhotoIndex==2 || PhotoIndex==10))
    {
        Rig=Base-Tangent*49.+R*309.+Z*93.;
        Aim=Base+Z*85.; Field=58.;
    }
    else if(bShowcase && (PhotoIndex==3 || PhotoIndex==7 || PhotoIndex==15 || PhotoIndex==19))
    {
        Rig=LaneAt(Metres-5.1)+Z*193.-R*24.;
        Aim=LaneAt(Metres+3.15)+Z*122.; Field=68.;
    }
    else if(bShowcase && (PhotoIndex==5 || PhotoIndex==9 || PhotoIndex==12 || PhotoIndex==14 || PhotoIndex==18))
    {
        Rig=Base-Tangent*865.-R*125.+Z*445.;
        Aim=Base+Tangent*610.+Z*183.; Field=74.;
    }
    else if(IsPhotoTour() && !bFtpPreview && PhotoIndex%4==2)
    {
        Rig=Base-Tangent*216.+R*319.+Z*136.;
        Aim=Base+Z*100.; Field=63.;
    }
    else if(IsPhotoTour() && !bFtpPreview && PhotoIndex%4==3)
    {
        Rig=Base-Tangent*949.-R*174.+Z*586.;
        Aim=Base+Tangent*1200.+Z*145.; Field=74.;
    }
    else if(CameraMode==0)
    {
        const double Dir=bReturning?-1.:1.;
        Rig=LaneAt(Metres-Dir*5.10)+Z*192.-R*27.;
        Aim=LaneAt(Metres+Dir*3.15)+Z*120.;
        Field=68.;
    }
}

