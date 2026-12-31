#include "DrivGameMode.h"
#include "DrivLeaf.h"
#include "ProceduralMeshComponent.h"

// A small moving patch of dry birch leaves above the edges of the asphalt.
// The road is cropped out of the particle simulation: no collisions, no tyre
// spray and no accumulated state. The rendered timeline stops on pause.
void ADrivPawn::UpdateLeaves(bool bInitial)
{
    LeafStation=Metres;
    LeafTime=Seconds;
    constexpr int32 N=DrivLeaf::Count;
    if (bInitial)
    {
        LeafPoints.SetNumUninitialized(4*N);
        LeafNormals.SetNumUninitialized(4*N);
        LeafColours.Reserve(4*N);
    }
    for (int32 I=0; I<N; ++I)
    {
        const DrivLeaf::Sample Leaf=DrivLeaf::At(I,Metres,Seconds,2.*(Path.Num()-1));
        const double D=FMath::Clamp(Leaf.Station,1.,2.*(Path.Num()-1)-1.);
        const FVector Across=FVector::CrossProduct(FVector::UpVector,At(D+1.)-At(D-1.)).GetSafeNormal();
        const FVector P=At(D)+Across*(100.*Leaf.Side)+FVector::UpVector*(100.*Leaf.Height-2.);
        const FVector Axis(std::cos(Leaf.Yaw),std::sin(Leaf.Yaw),0.);
        const FVector Wing=FVector::CrossProduct(FVector::UpVector,Axis)*std::cos(Leaf.Tilt)
            + FVector::UpVector*std::sin(Leaf.Tilt);
        const FVector Normal=FVector::CrossProduct(Axis,Wing);
        const int32 J=I*4;
        const double R=50.*Leaf.Length*(1.-FMath::SmoothStep(1780.,1910.,Metres));
        LeafPoints[J]=P-Axis*R;
        LeafPoints[J+1]=P+Wing*(.52*R);
        LeafPoints[J+2]=P+Axis*R;
        LeafPoints[J+3]=P-Wing*(.52*R);
        for (int32 K=J; K<J+4; ++K) LeafNormals[K]=Normal;
        if (bInitial)
        {
            const FColor C=I%3==0 ? FColor(177,83,22) : (I%3==1 ? FColor(222,149,42) : FColor(184,138,44));
            LeafColours.Add(C); LeafColours.Add(C);
            LeafColours.Add(FColor(C.R+21,C.G+18,C.B+6)); LeafColours.Add(C);
        }
    }
    const TArray<FVector2D> UV;
    const TArray<FProcMeshTangent> Tangents;
    if (bInitial)
    {
        TArray<int32> Faces;
        Faces.Reserve(N*6);
        for (int32 J=0; J<N*4; J+=4)
        {
            Faces.Add(J); Faces.Add(J+1); Faces.Add(J+2);
            Faces.Add(J); Faces.Add(J+2); Faces.Add(J+3);
        }
        Leaves->CreateMeshSection(0,LeafPoints,Faces,LeafNormals,UV,LeafColours,Tangents,false);
    }
    else Leaves->UpdateMeshSection(0,LeafPoints,LeafNormals,UV,LeafColours,Tangents);
}
