#pragma once

#include "CoreMinimal.h"

struct FSolaraMesh;

// Each roadside station is owned by exactly one [First, Last) stream tile.
void BuildSolaraLandmarks(FSolaraMesh& Mesh, int32 Route, const TArray<FVector>& PathCm,
                          int32 First, int32 Last);
