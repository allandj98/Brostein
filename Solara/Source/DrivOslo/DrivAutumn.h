#pragma once

#include "CoreMinimal.h"

class UProceduralMeshComponent;

// A second, non-colliding mesh at identity, using the same vertex-colour
// material as the road. Path contains the full climb at 2 m intervals, in cm.
void BuildDrivAutumn(UProceduralMeshComponent* Mesh, const TArray<FVector>& Path);
