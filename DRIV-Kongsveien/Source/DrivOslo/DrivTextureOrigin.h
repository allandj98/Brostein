#pragma once

#include "CoreMinimal.h"
#include <cmath>

// UE's procedural sections can upload UVs in half precision. At kilometre
// coordinates neighbouring verge vertices could collapse onto one texture
// coordinate. Translate each triangle by a whole number of texture repeats.
// A vertex is shared unless triangles on opposite sides need distinct
// origins. World positions, colours, normals and face order are preserved.
static inline void DrivLocalTextureOrigins(TArray<FVector>& Points,TArray<FVector>& Normals,
    TArray<FColor>& Colours,TArray<int32>& Faces,TArray<FVector2D>& UV)
{
    struct FOrigin { int32 U=0,V=0,Next=-2; };
    TArray<FOrigin> Origins;
    Origins.Init(FOrigin{},Points.Num());
    const auto Source=[&](int32 I)
    {
        return FVector2D(UV[I].X+Origins[I].U,UV[I].Y+Origins[I].V);
    };
    for (int32 I=0;I<Faces.Num();I+=3)
    {
        const FVector2D A=Source(Faces[I]), B=Source(Faces[I+1]), C=Source(Faces[I+2]);
        const int32 U=8*FMath::RoundToInt32((A.X+B.X+C.X)/24.);
        const int32 V=8*FMath::RoundToInt32((A.Y+B.Y+C.Y)/24.);
        for (int32 J=0;J<3;++J)
        {
            int32 K=Faces[I+J];
            if (Origins[K].Next==-2)
            {
                Origins[K]=FOrigin{U,V,-1};
                UV[K]=FVector2D(UV[K].X-U,UV[K].Y-V);
                continue;
            }
            while (Origins[K].U!=U || Origins[K].V!=V)
            {
                if (Origins[K].Next>=0)
                {
                    K=Origins[K].Next;
                    continue;
                }
                const FVector2D Original=Source(K);
                const FVector P=Points[K], N=Normals[K];
                const FColor C1=Colours[K];
                const int32 Duplicate=Points.Add(P);
                Normals.Add(N); Colours.Add(C1);
                UV.Emplace(Original.X-U,Original.Y-V);
                Origins[K].Next=Duplicate;
                Origins.Add(FOrigin{U,V,-1});
                K=Duplicate;
                break;
            }
            Faces[I+J]=K;
        }
    }
}
