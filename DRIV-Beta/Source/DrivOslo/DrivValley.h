#pragma once
#include "CoreMinimal.h"
class UProceduralMeshComponent;
class USceneComponent;

// Stations in riding order. Both intermediate U-turns are on the continuous
// outbound path. Only the summit switches to the return lane.
struct FDrivValley
{
    double Skanse=0., Camp=0., Foot=0., Top=0., Return=0., Climb=0.;
    static constexpr double Access=5590., SummitLength=422., Finish=Access+SummitLength;
    static constexpr double DescentScale=627.475/SummitLength;
    static bool ExtendToTower(USceneComponent* Land,TArray<FVector>& Path,TArray<FVector>& Up,TArray<FVector>& Down);
    double Next(double S) const
    {
        return S<Skanse?Skanse:S<Camp?Camp:S<Foot?Foot:S<Top?Top:
               S<Return?Return:S<Climb?Climb:Climb+Finish;
    }
    const TCHAR* Name(double S) const
    {
        return S<Skanse?TEXT("SKANSEBAKKEN"):S<Camp?TEXT("BOGSTAD CAMPING"):
            S<Foot?TEXT("OLAF BULLS VEI"):S<Top?TEXT("VOKSEN SKOG"):
            S<Return?TEXT("ANKERVEIEN"):S<Climb?TEXT("GRESSBANEN"):TEXT("TRYVANN");
    }
    bool Load(const FString& Filename,const TArray<FVector>& Path);
    void Build(USceneComponent* Root,const TArray<FVector>& Path);
    void Update(double S,double Time,const FVector& Rider);
    struct FProp
    {
        int32 Kind;
        FVector P;
        double Yaw,A,B,C;
        FString Label;
    };
    TArray<FProp> Props;
    struct FSpan
    {
        int32 Index;
        double Width;
        int32 Flags;
        double Left,Right;
    };
    TArray<TArray<FSpan>> Roads;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Fans;
    TArray<TWeakObjectPtr<USceneComponent>> Summit, Dinosaurs;
    TWeakObjectPtr<USceneComponent> ValleyRoot;
    bool bAtSummit=true;
};
