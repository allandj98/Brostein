#include "OsloRoam.h"
#include "DrivGameMode.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool FOsloRoam::Load(const FString& Directory){
    FString Dir=Directory;
    if(!FPaths::FileExists(Dir/TEXT("oslo-free.csv")))Dir=FPaths::ProjectContentDir()/TEXT("DrivData");
    TArray<FString> Lines,F;
    TArray<FVector> Nodes;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(Dir/TEXT("oslo-free-nodes.csv"))) || Lines.Num()<6 || Lines.Num()>200)return false;
    for(auto& Row:Lines){
        if(Row.ParseIntoArray(F,TEXT(","),false)!=5 || FCString::Atoi(*F[0])!=Names.Num())return false;
        Names.Add(F[1]);Nodes.Emplace(FCString::Atod(*F[2]),FCString::Atod(*F[3]),FCString::Atod(*F[4]));
    }
    if(!FFileHelper::LoadFileToStringArray(Lines,*(Dir/TEXT("oslo-free.csv"))) || Lines.Num()>160000)return false;
    Roads.Reserve(Lines.Num());
    for(auto& Row:Lines){
        if(Row.ParseIntoArray(F,TEXT(","),false)!=3 || !F[0].IsNumeric() || !F[1].IsNumeric() || !F[2].IsNumeric())return false;
        FVector V(FCString::Atod(*F[0]),FCString::Atod(*F[1]),FCString::Atod(*F[2]));
        if(V.ContainsNaN() || V.Size()>50000.)return false;
        Roads.Add(V*100.);
    }
    if(!FFileHelper::LoadFileToStringArray(Lines,*(Dir/TEXT("oslo-free-edges.csv"))) || Lines.Num()<8 || Lines.Num()>500)return false;
    for(auto& Row:Lines){
        if(Row.ParseIntoArray(F,TEXT(","),false)!=6 || FCString::Atoi(*F[0])!=Edges.Num())return false;
        Edge E{FCString::Atoi(*F[1]),FCString::Atoi(*F[2]),FCString::Atoi(*F[4]),FCString::Atoi(*F[5]),F[3]};
        if(!Names.IsValidIndex(E.A)||!Names.IsValidIndex(E.B)||E.A==E.B||E.Count<16||E.First<0||E.Count>Roads.Num()-E.First)return false;
        if(!Roads[E.First].Equals(Nodes[E.A]*100.,100.)||!Roads[E.First+E.Count-1].Equals(Nodes[E.B]*100.,100.))return false;
        Edges.Add(E);
    }
    FParse::Value(FCommandLine::Get(),TEXT("CityOrigin="),Origin);
    Origin=FMath::Clamp(Origin,0,5);
    const int First[]={0,2,3,4,5,6};
    return Edges[First[Origin]].A==Origin;
}
void FOsloRoam::Enter(ADrivPawn& P,int Node,int Index){
    Current=Index;
    auto& E=Edges[Index];
    Next=Other(Index,Node); Reverse=E.B==Node;
    Target=Names[Next].ToUpper();
    Kongsveien=Index==3;
    P.Path.Reset(E.Count);
    P.DownLane.Reset();P.UpLane.Reset();
    for(int I=0;I<E.Count;I++)P.Path.Add(Roads[E.First+(Reverse?E.Count-1-I:I)]);
    P.PrepareLanes();
    Exits.Reset();
    for(int I=0;I<Edges.Num();I++)if(I!=Index && (Edges[I].A==Next||Edges[I].B==Next))Exits.Add(I);
    Exits.Add(Index);
    Pick=0;
    // Prefer the through road or a loop, keeping a U-turn as the last option.
    const int Dest[]={22,24,18,25,26,21,11,25,15,23,11,6,3,27,27,8,8,16,20,9,5,18,9,2,1,7,13,14};
    for(int I=0;I<Exits.Num()-1;++I)if(Next<int(UE_ARRAY_COUNT(Dest)) && Other(Exits[I],Next)==Dest[Next])Pick=I;
    Select(P,0);
    P.Metres=0.;P.bReturning=false;
}
void FOsloRoam::Select(ADrivPawn& P,int Delta){
    Pick=(Pick+Delta+Exits.Num())%Exits.Num();
    const auto& E=Edges[Exits[Pick]];
    const int J=E.A==Next?E.First:E.First+E.Count-1;
    FVector In=(P.Path.Last()-P.Path.Last(5)).GetSafeNormal2D();
    FVector Out=(Roads[J+(E.A==Next?5:-5)]-Roads[J]).GetSafeNormal2D();
    const double Dot=FVector::DotProduct(In,Out);
    TurnSpeed=FMath::Lerp(2.1,11.5,FMath::Square((1.+Dot)*.5));
    const TCHAR* Dir=Exits[Pick]==Current?TEXT("Snu"):Dot>.90?TEXT("Rett frem"):FVector::CrossProduct(In,Out).Z>0.?TEXT("Høyre"):TEXT("Venstre");
    Choice=FString(Dir)+TEXT("   ·   ")+Names[Other(Exits[Pick],Next)];
    if(Delta)LastChoice=P.Seconds;
    // Approach the common node at the centre of the two lanes.
    for(int I=0;I<9;I++){
        const int K=P.Path.Num()-1-I;
        const double T=FMath::SmoothStep(0.,8.,double(I));
        const FVector Side=FVector::CrossProduct(FVector::UpVector,P.Path[K]-P.Path[K-1]).GetSafeNormal();
        P.UpLane[K]=P.Path[K]+Side*(152.*T);
    }
}
void FOsloRoam::Continue(ADrivPawn& P){
    const double Carry=P.Speed;
    const int From=Next, Via=Exits[Pick];
    Enter(P,From,Via);
    P.Speed=Carry;
    P.PackTravel.Reset();
    ++Turns;
}
