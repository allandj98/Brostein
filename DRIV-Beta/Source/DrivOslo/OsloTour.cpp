#include "OsloTour.h"
#include "DrivScenery.h"
#include "DrivAutumn.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Algo/Reverse.h"

bool FOsloTour::Build(USceneComponent* Root,UProceduralMeshComponent* Land,UProceduralMeshComponent* Autumn,
                     const TArray<FVector>& Line,TArray<FVector>& Return,TArray<FTransform>& Stands)
{
    FString Dir=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData");
    if(!FPaths::FileExists(Dir/TEXT("grefsen.csv")))Dir=FPaths::ProjectContentDir()/TEXT("DrivData");
    auto Load=[&](FString Key,TArray<FVector>& Track,int Size,FDrivValley* Section){
        TArray<FString> Lines,Cols;
        if(!FFileHelper::LoadFileToStringArray(Lines,*(Dir/(Key+TEXT(".csv")))) || Lines.Num()!=Size)return false;
        Track.Reset(Size);
        for(const FString& Row:Lines){
            if(Row.ParseIntoArray(Cols,TEXT(","),false)!=3)return false;
            for(const FString& C:Cols)if(!C.IsNumeric())return false;
            FVector P(FCString::Atod(*Cols[0]),FCString::Atod(*Cols[1]),FCString::Atod(*Cols[2]));
            if(P.ContainsNaN() || P.Size()>24000. || FMath::Abs(P.Z)>1000.)return false;
            if(Track.Num()){
                const FVector T=P-Track.Last()*.01;
                if(T.Size2D()<.65 || T.Size2D()>3.5 || FMath::Abs(T.Z)>.5)return false;
            }
            Track.Add(P*100.);
        }
        if(!Section)return true;
        Section->Through=true;
        return Section->Load(Dir/(Key+TEXT("-scene.csv")),Track);
    };
    TArray<FVector> Way,Top,Up,Down;
    if(!Load(Special?TEXT("oslo-spesial-retur"):TEXT("oslo-3-kings-retur"),Return,int((Finish()-Stop())*.5)+1,nullptr)
       || !Line.Last().Equals(Return[0],.2))return false;
    Algo::Reverse(Return);
    if(!Load(TEXT("sorkedalen"),Way,14214,&West))return false;
    // Keep Bogstad and Olaf Bulls vei. Omit the distant Skansebakken valley.
    West.Roads[0].RemoveAll([](const FDrivValley::FSpan& P){return P.Index>640;});
    West.Props.RemoveAll([](const FDrivValley::FProp& P){return P.P.X>3030. || P.P.Y< -2950.;});
    Top.Append(Way.GetData()+11418,2796);
    FDrivLots Lots;
    BuildDrivScenery(Land,Top,0.,Lots,Stands,false);
    BuildDrivAutumn(Autumn,Top,Lots);
    if(!FDrivValley::ExtendToTower(Land,Top,Up,Down))return false;
    West.Summit.Add(Land);West.Summit.Add(Autumn);
    West.Build(Root,Way);
    if(!Load(TEXT("ring3"),CrossCity,7110,&East) || !Load(TEXT("grefsen"),Way,3950,&South))return false;
    if(!CrossCity[5500].Equals(Way[0],.1) || East.Roads.Num()!=1 || South.Roads.Num()!=1)return false;
    // Join two pieces in the middle of the same tunnel. Use one traffic
    // simulation and one continuous road surface, without a second portal.
    CrossCity.SetNum(5500);
    CrossCity.Append(Way);
    auto& Spans=East.Roads[0];
    Spans.RemoveAll([](const FDrivValley::FSpan& Span){return Span.Index>=5500;});
    for(auto Span:South.Roads[0]){Span.Index+=5500;Spans.Add(Span);}
    East.Top=13870.;
    // Split terrain by the normal to the common tunnel centreline. All
    // coarser cells use the same DTM. Keep both lips below the tunnel floor.
    const FVector Origin=CrossCity[5500]*.01;
    const FVector Along=(CrossCity[5501]-CrossCity[5499]).GetSafeNormal2D();
    auto IsEast=[&](const FDrivValley::FProp& P){
        const double Half=P.Kind==19?P.Yaw*.5:0.;
        return FVector::DotProduct(P.P+FVector(Half,Half,0.)-Origin,Along)>=0.;
    };
    East.Props.RemoveAll(IsEast);
    for(auto& P:South.Props)if(IsEast(P))East.Props.Add(MoveTemp(P));
    South=FDrivValley{};
    East.Build(Root,CrossCity);
    if(Special){
        if(!Load(TEXT("ekeberg"),Way,8361,&South) || !Way.Last().Equals(CrossCity[7150],.1))return false;
        South.Build(Root,Way);
    }
    return true;
}

void FOsloTour::Update(double S,bool Back,double Seconds,const FVector& Rider)
{
    const double D=RingAt(S,Back);
    const bool Start=Special && S<16720.;
    const bool City=!Start && D>=0.;
    const bool Hill=!Start && !City && !Back && S>Climb()-810. && S<Climb()+13040.;
    const int Stage=Start?0:City?1:Hill?2:3;
    if(Stage!=Current){
        Current=Stage;
        for(auto& C:West.Summit)if(C.IsValid())C->SetVisibility(Hill,true);
        if(West.ValleyRoot.IsValid())West.ValleyRoot->SetVisibility(Stage==3,true);
        if(East.ValleyRoot.IsValid())East.ValleyRoot->SetVisibility(City,true);
        if(South.ValleyRoot.IsValid())South.ValleyRoot->SetVisibility(Start,true);
        // The visibility switch propagates to lights, so re-evaluate the cell.
        East.LampCell=-999;
        West.bAtSummit=Hill;East.bAtSummit=false;South.bAtSummit=false;
    }
    if(City){
        East.Westbound=Back || (Special && S>Peak());
        East.Update(D,Seconds,Rider,CrossCity);
    }else if(Start)South.Update(S,Seconds,Rider,CrossCity);
    else if(!Hill)West.Update(20000.,Seconds,Rider,CrossCity);
}
