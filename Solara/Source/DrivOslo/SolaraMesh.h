#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

// Authoring space in metres. M_DrivColour and M_DrivGround perform the
// display RGB to linear conversion. Reverse the winding once at submission.
struct FSolaraMesh
{
    TArray<FVector> Positions, Normals;
    TArray<FColor> Colours;
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    FVector2D UVBase=FVector2D::ZeroVector;

    int32 Vertex(const FVector& P,FColor C,const FVector& N=FVector::UpVector)
    {
        Normals.Add(N);
        Colours.Add(C);
        // The procedural renderer stores half UVs. A global 135 km unwrap
        // quantizes entire lanes into a single texel. Shift by whole repeats
        // per tile to keep detail and a continuous phase across the seam.
        const FVector2D Coord((P.X+.36*P.Z)/5.12,(P.Y+.59*P.Z)/5.12);
        if(Positions.IsEmpty()) UVBase=FVector2D(FMath::FloorToInt32(Coord.X),FMath::FloorToInt32(Coord.Y));
        UV.Add(Coord-UVBase);
        return Positions.Add(P*100.);
    }
    void Face(int32 A,int32 B,int32 C)
    {
        Indices.Add(A); Indices.Add(C); Indices.Add(B);
    }
    void Tri(const FVector& A,const FVector& B,const FVector& C,FColor Colour)
    {
        const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        const int32 I=Vertex(A,Colour,N);
        Vertex(B,Colour,N); Vertex(C,Colour,N); Face(I,I+1,I+2);
    }
    void Quad(const FVector& A,const FVector& B,const FVector& C,const FVector& D,FColor Colour)
    {
        const FVector N=FVector::CrossProduct(C-A,D-B).GetSafeNormal();
        const int32 I=Vertex(A,Colour,N);
        Vertex(B,Colour,N); Vertex(C,Colour,N); Vertex(D,Colour,N);
        Face(I,I+1,I+2); Face(I,I+2,I+3);
    }
    void Box(const FVector& Centre,const FVector& HalfSize,FColor Colour,double Yaw=0.)
    {
        const FVector X=FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.)*HalfSize.X;
        const FVector Y=FVector(-FMath::Sin(Yaw),FMath::Cos(Yaw),0.)*HalfSize.Y;
        const FVector Z=FVector::UpVector*HalfSize.Z;
        auto Pair=[&](FVector Axis,FVector U,FVector V)
        {
            const FVector A=Centre+Axis, B=Centre-Axis;
            Quad(A-U-V,A+U-V,A+U+V,A-U+V,Colour);
            Quad(B-U+V,B+U+V,B+U-V,B-U-V,Colour);
        };
        Pair(X,Y,Z); Pair(Y,Z,X); Pair(Z,X,Y);
    }
    void Tube(const FVector& A,const FVector& B,double R1,double R2,FColor Colour,int32 Sides=7)
    {
        if(Sides<3 || (B-A).IsNearlyZero()) return;
        const FVector D=(B-A).GetSafeNormal();
        const FVector X=FVector::CrossProduct(FMath::Abs(D.Z)<.92?FVector::UpVector:FVector::ForwardVector,D).GetSafeNormal();
        const FVector Y=FVector::CrossProduct(D,X);
        const int32 Start=Positions.Num();
        const FVector Taper=D*((R1-R2)/(B-A).Size());
        for(int32 I=0;I<Sides;++I)
        {
            const double Angle=I*2.*UE_PI/Sides;
            const FVector R=X*FMath::Cos(Angle)+Y*FMath::Sin(Angle);
            const FVector N=(R+Taper).GetSafeNormal();
            Vertex(A+R*R1,Colour,N); Vertex(B+R*R2,Colour,N);
        }
        for(int32 I=0;I<Sides;++I)
        {
            const int32 P=Start+2*I,Q=Start+2*((I+1)%Sides);
            if(R1>0.) Face(P,Q,P+1);
            if(R2>0.) Face(Q,Q+1,P+1);
            if(I>0 && I+1<Sides)
            {
                if(R1>0.) Face(Start,Q,P);
                if(R2>0.) Face(Start+1,P+1,Q+1);
            }
        }
    }
    void Submit(UProceduralMeshComponent* Target,int32 Section,UMaterialInterface* Material) const
    {
        Target->CreateMeshSection(Section,Positions,Indices,Normals,UV,Colours,TArray<FProcMeshTangent>(),false);
        if(Material) Target->SetMaterial(Section,Material);
    }
};
