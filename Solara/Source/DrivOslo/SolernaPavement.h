#pragma once
#include "CoreMinimal.h"

struct FSolaraMesh;

// P uses centimetres at a 2 m pitch. Both tile and tunnel intervals are
// half-open in canonical edge indices. Mesh authoring units are metres.
void BuildSolernaPavement(FSolaraMesh& M, FSolaraMesh& Art,
    const TArray<FVector>& P, int32 First, int32 Last, int32 Kind,
    int32 Seed, const TArray<FIntPoint>& Tunnels, bool bGravel);
