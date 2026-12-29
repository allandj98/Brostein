#pragma once
#include "CoreMinimal.h"
class ADrivPawn;
struct FOsloRoam{
    struct Edge{int A,B,First,Count; FString Tag;};
    TArray<FVector> Roads;
    TArray<Edge> Edges;
    TArray<FString> Names;
    TArray<int32> Exits;
    FString Target, Choice;
    int32 Current=0, Next=0, Pick=0, Origin=0, Turns=0;
    bool Kongsveien=false,Reverse=false;
    double LastChoice=-1.,TurnSpeed=8.,LastStation=0.;
    bool Load(const FString& Dir);
    void Enter(ADrivPawn& P,int Node,int Index);
    void Select(ADrivPawn& P,int Delta);
    void Continue(ADrivPawn& P);
    void Join(ADrivPawn& P);
    int Other(int Index,int Node)const{return Edges[Index].A==Node?Edges[Index].B:Edges[Index].A;}
};
