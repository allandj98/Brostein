#pragma once

#include "CoreMinimal.h"

struct FSolaraMesh;

// The mesh and props share a single verge profile. AlongM is the station
// (twice the sample index) in the same extended array used to build the road.
double SolaraHeight(int32 Route, const FVector& RoadM, const FVector& Right,
    double AlongM, double OffsetM);

void BuildSolaraTerrain(FSolaraMesh& Mesh, int32 Route, const TArray<FVector>& PathCm,
    int32 First, int32 Last);

void BuildSolaraVista(FSolaraMesh& Mesh, int32 Route, const TArray<FVector>& PathCm,
    int32 Centre);
