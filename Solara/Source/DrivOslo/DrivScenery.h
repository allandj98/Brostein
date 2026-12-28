#pragma once

#include "CoreMinimal.h"

class UProceduralMeshComponent;

// Path is an ordered list of world points, in cm, sampled every two metres.
// StartDistance is the distance along the route at Path[0], in metres.
void BuildDrivScenery(UProceduralMeshComponent* Mesh, const TArray<FVector>& Path, double StartDistance, bool bGravel);
