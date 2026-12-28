#pragma once
#include "CoreMinimal.h"

struct FSolaraMesh;

// Half-open sample interval in a canonical edge, never reversed by the rider.
// The callback returns metres ASL at the given sample and rightward offset (m).
void BuildSolernaDecor(FSolaraMesh& M, const TArray<FVector>& P, int32 First,
    int32 Last, int32 Kind, int32 Seed, const TArray<FIntPoint>& Tunnels,
    TFunctionRef<double(int32,double)> Ground);
