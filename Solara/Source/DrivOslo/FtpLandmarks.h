#pragma once
#include "CoreMinimal.h"

struct FSolaraMesh;

// Streamed on the same inclusive / exclusive index interval as the road.
void BuildFtpLandmarks(FSolaraMesh& Mesh, const TArray<FVector>& PathCm,
                       int32 First, int32 Last);
