#pragma once

#include "CoreMinimal.h"
#include "DrivLots.h"

class UProceduralMeshComponent;
namespace DrivScenery::Fosen
{
    bool Build(UProceduralMeshComponent* Mesh,const TArray<FVector>& Course);
    void Race(UProceduralMeshComponent* Mesh,const TArray<FVector>& Course,double Time,double Station);
}
void BuildVelodrome(UProceduralMeshComponent* Mesh);
void BuildLyseScenery(UProceduralMeshComponent* Mesh, const TArray<FVector>& Path, bool bGravel);

// Path is an ordered list of world points, in cm, sampled every two metres.
// StartDistance is the distance along the route at Path[0], in metres.
void BuildDrivScenery(UProceduralMeshComponent* Mesh, const TArray<FVector>& Path, double StartDistance,
                      FDrivLots& Lots, TArray<FTransform>& Stands, bool bGravel);
