#pragma once
#include "CoreMinimal.h"

// Canonical directions are positive, one-based. A negative sign travels
// the exact same centreline in reverse. All distances are road stations.
struct FSolernaEdge
{
    int32 A=0,B=0,Kind=0;
    FString Name;
    TArray<FVector> P; // cm
    TArray<FIntPoint> Tunnels;
    double Length() const { return (P.Num()-1)*2.; }
};
struct FSolernaChoice
{
    int32 Id;
    double Angle;
};
struct FSolernaTour
{
    FString Title;
    int32 Length=0,Ascent=0;
    TArray<int32> Way;
};
struct FSolernaTile
{
    int32 Index,First,Last;
    FVector Centre;
};
struct FSolernaGraph
{
    static constexpr int32 Free=11;
    TArray<FString> Names;
    TArray<FSolernaEdge> Edges;
    TArray<FSolernaTour> Tours;
    TArray<TArray<int32>> Exits;
    TArray<FSolernaTile> Tiles;
    TArray<double> Rim;
    struct FSpan { FVector A,D; double Inv,BoreA,BoreB; };
    TMap<FIntPoint,TArray<FSpan>> Nearby;
    bool Load();
    const FSolernaEdge& Edge(int32 Id) const {return Edges[FMath::Abs(Id)-1];}
    int32 From(int32 Id) const {return Id>0?Edge(Id).A:Edge(Id).B;}
    int32 To(int32 Id) const {return From(-Id);}
    FVector Point(int32 Id,int32 I) const
    {
        const auto& P=Edge(Id).P;
        return P[Id>0?I:P.Num()-1-I];
    }
    int32 Options(int32 Incoming,TArray<FSolernaChoice>& List) const;
    void IndexTerrain();
    double Height(double X,double Y) const;
};
struct FSolernaView;
struct FSolernaRide
{
    TSharedPtr<FSolernaGraph,ESPMode::ThreadSafe> Map;
    TSharedPtr<FSolernaView> View;
    TArray<FSolernaChoice> Choices;
    int32 Current=1,Chosen=1,First=1;
    bool Open=false,Launch=false,Manual=false;
    double StartStation=0.,LastGate=-100.;
    int32 LastNode=-1;
    FVector Marker=FVector::ZeroVector;
};
