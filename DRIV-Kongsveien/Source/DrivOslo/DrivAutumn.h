#pragma once

#include "CoreMinimal.h"
#include "DrivLots.h"

class UProceduralMeshComponent;

// Trunk and undergrowth mesh plus culled child sections with a masked
// wind material. Path contains the full climb at 2 m intervals, in cm.
void BuildDrivAutumn(UProceduralMeshComponent* Mesh, const TArray<FVector>& Path, const FDrivLots& Lots);
