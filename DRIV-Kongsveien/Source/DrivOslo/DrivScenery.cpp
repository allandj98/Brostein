#include "DrivScenery.h"
#include "DrivRoadFrame.h"
#include "DrivLots.h"
#include "DrivStone.h"
#include "DrivTextureOrigin.h"

#include "Math/RandomStream.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"
#include "ProceduralMeshComponent.h"
#include <cmath>

namespace DrivScenery
{
constexpr double Turn = 6.283185307179586;
constexpr int32 MaxTriangles = 1500000;
constexpr double RoadRadius = FDrivRoadFrame::RoadEdge;
constexpr double SkiJumpDistance = FDrivRoadFrame::JumpStation;
static const FVector Up(0., 0., 1.);

static double Clamp01(double X)
{
    return FMath::Clamp(X, 0., 1.);
}

static double Ease(double X)
{
    X = Clamp01(X);
    return X * X * (3. - 2. * X);
}

static uint8 Channel(double X)
{
    return static_cast<uint8>(FMath::Clamp(X + 0.5, 0., 255.));
}

static FColor Paint(uint32 Hex, double Gain = 1.)
{
    return FColor(Channel(((Hex >> 16) & 255u) * Gain),
                  Channel(((Hex >> 8) & 255u) * Gain),
                  Channel((Hex & 255u) * Gain), 255);
}

static FColor Shade(FColor C, double K)
{
    return FColor(Channel(C.R * K), Channel(C.G * K), Channel(C.B * K), 255);
}

static FColor Mix(FColor A, FColor B, double Weight)
{
    const double W = Clamp01(Weight);
    return FColor(Channel(A.R + (B.R - A.R) * W), Channel(A.G + (B.G - A.G) * W),
                  Channel(A.B + (B.B - A.B) * W), 255);
}

static FVector Radial(double Angle)
{
    return FVector(std::cos(Angle), std::sin(Angle), 0.);
}

// All geometry goes into one static, non-colliding section. The surface grid
// shares vertices. Individual props have flat normals on their hard edges.
struct FBatch
{
    TArray<FVector> Points;
    TArray<FVector> Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    int32 PavedTriangles=0;
    // Sparse overrides for the almost vertical cuts by the upper road.
    TArray<int32> CutIndices;
    TArray<FVector2D> CutUV;

    FBatch()
    {
        Points.Reserve(125000);
        Normals.Reserve(125000);
        Colors.Reserve(125000);
        Indices.Reserve(3 * MaxTriangles);
    }

    bool Fits(int32 Triangles) const
    {
        return Indices.Num() + 3 * (PavedTriangles + Triangles) <= 3 * MaxTriangles;
    }

    int32 Vertex(const FVector& P, const FVector& N, FColor C)
    {
        Normals.Add(N);
        Colors.Add(C);
        return Points.Add(P);
    }

    void Face(int32 A, int32 B, int32 C)
    {
        // UE uses clockwise winding for a face seen from its normal side.
        Indices.Add(A);
        Indices.Add(C);
        Indices.Add(B);
    }

    void Tri(const FVector& A, const FVector& B, const FVector& C, FColor Color)
    {
        if (!Fits(1)) return;
        const FVector N = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
        if (N.IsNearlyZero()) return;
        const int32 I = Vertex(A, N, Color);
        Vertex(B, N, Color);
        Vertex(C, N, Color);
        Face(I, I+1, I+2);
    }

    void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, FColor Color)
    {
        if (!Fits(2)) return;
        const FVector N = FVector::CrossProduct(C - A, D - B).GetSafeNormal();
        if (N.IsNearlyZero()) return;
        const int32 I = Vertex(A, N, Color);
        Vertex(B, N, Color);
        Vertex(C, N, Color);
        Vertex(D, N, Color);
        Face(I, I+1, I+2);
        Face(I, I+2, I+3);
    }

    void Pole(const FVector& A, const FVector& B, double Base, double Top, FColor Color,
              int32 Sides = 5, bool bCap = false)
    {
        const FVector Axis = (B - A).GetSafeNormal();
        if (Axis.IsNearlyZero()) return;
        const FVector U = FVector::CrossProduct(Axis, std::abs(Axis.Z) > .95 ? FVector(0,1,0) : Up).GetSafeNormal();
        const FVector V = FVector::CrossProduct(Axis, U);
        FVector P = U;
        for (int32 I = 1; I <= Sides; ++I)
        {
            const double T = Turn * I / Sides;
            const FVector Q = U * std::cos(T) + V * std::sin(T);
            Quad(A + P * Base, A + Q * Base, B + Q * Top, B + P * Top, Color);
            if (bCap) Tri(B, B + P * Top, B + Q * Top, Color);
            P = Q;
        }
    }

    void Box(const FVector& Centre, const FVector& Size, FColor Color,
             const FVector& Heading = FVector::ForwardVector)
    {
        const FVector X=Heading*(Size.X*.5), Y=FVector::CrossProduct(Up,Heading)*(Size.Y*.5);
        const FVector Z=Up*(Size.Z*.5);
        const FVector A = Centre-X-Y-Z, B = A+X*2., C = B+Y*2., D = A+Y*2.;
        const FVector E = A+Z*2., F = B+Z*2., G = C+Z*2., H = D+Z*2.;
        Quad(A,B,F,E,Color); Quad(B,C,G,F,Color); Quad(C,D,H,G,Color); Quad(D,A,E,H,Color);
        Quad(E,F,G,H,Color); Quad(A,D,C,B,Color);
    }
};

} // namespace DrivScenery
#include "Kongshavn.inl"
#include "OsloCity.inl"
#include "OsloTraffic.inl"
#include "DrivNisse.inl"
void WaveAtRider(UProceduralMeshComponent* Mesh,double Phase,bool First)
{
    if (!Mesh)return;
    static DrivScenery::FBatch B;
    B.Points.Reset();B.Colors.Reset();B.Normals.Reset();B.Indices.Reset();
    MakeOsloSanta(B,Phase);
    const TArray<FVector2D> UV;
    const TArray<FProcMeshTangent> T;
    if(First)Mesh->CreateMeshSection(0,B.Points,B.Indices,B.Normals,UV,B.Colors,T,false);
    else Mesh->UpdateMeshSection(0,B.Points,B.Normals,UV,B.Colors,T);
}
