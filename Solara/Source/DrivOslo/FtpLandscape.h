#pragma once
#include "CoreMinimal.h"

struct FSolaraMesh;

// Coordinates in metres except for the streamed path, which uses UE units.
// AlongM is the index in the *extended* path times two. Positive offsets
// point towards the sea, negative ones towards the island interior.
double FtpHeight(const FVector& RoadM, const FVector& Right, double AlongM, double OffsetM);
void BuildFtpTerrain(FSolaraMesh& Mesh, const TArray<FVector>& PathCm, int32 First, int32 Last);
void BuildFtpVista(FSolaraMesh& Mesh, const TArray<FVector>& PathCm, int32 First);
