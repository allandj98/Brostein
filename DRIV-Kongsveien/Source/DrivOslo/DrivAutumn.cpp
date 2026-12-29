#include "DrivAutumn.h"
#include "DrivRoadFrame.h"
#include "DrivLots.h"
#include "DrivStone.h"
#include "DrivTextureOrigin.h"

#include "Math/RandomStream.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include <cmath>

namespace DrivAutumn
{
constexpr int32 MaxFaces = 520000;
constexpr double Circle = 6.283185307179586;
static const FVector ZAxis(0.,0.,1.);

static FVector Direction(double Angle)
{
    return FVector(std::cos(Angle),std::sin(Angle),0.);
}

static uint8 Byte(double Value)
{
    return static_cast<uint8>(FMath::Clamp(Value+.5,0.,255.));
}

static FColor Tone(FColor C,double Gain)
{
    return FColor(Byte(C.R*Gain),Byte(C.G*Gain),Byte(C.B*Gain),255);
}

static FColor Colour(uint32 RGB)
{
    return FColor(static_cast<uint8>(RGB>>16),static_cast<uint8>((RGB>>8)&255u),
                  static_cast<uint8>(RGB&255u),255);
}

struct FAutumn
{
    bool bOmit=false;
    FRandomStream Stream;
    TArray<FVector> Positions,Normals;
    TArray<FColor> Colours;
    TArray<int32> Faces;

    FAutumn() : Stream(845529)
    {
        Positions.Reserve(3*MaxFaces);
        Normals.Reserve(3*MaxFaces);
        Colours.Reserve(3*MaxFaces);
        Faces.Reserve(3*MaxFaces);
    }

    double Random() { return Stream.FRand(); }
    // Landmark trunks consume spare capacity. Keep the original scatter
    // counts, spacing and random sequence for meadow, ferns and road litter.
    // The hard cap still applies inside each geometry writer.
    int32 GroveFaces=0;
    int32 ScatterBudget() const { return Remaining()+GroveFaces; }
    int32 Remaining() const { return MaxFaces-Faces.Num()/3; }

    int32 Vertex(const FVector& P,const FVector& N,FColor C)
    {
        Normals.Add(N);
        Colours.Add(C);
        return Positions.Add(P);
    }

    void Face(int32 A,int32 B,int32 C)
    {
        Faces.Add(A);
        Faces.Add(C);
        Faces.Add(B);
    }

    void Tri(const FVector& A,const FVector& B,const FVector& C,FColor Lower,FColor Tip)
    {
        if (bOmit || Remaining()<1) return;
        const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        if (N.IsNearlyZero()) return;
        const int32 I=Vertex(A,N,Lower);
        Vertex(B,N,Lower);
        Vertex(C,N,Tip);
        Face(I,I+1,I+2);
    }

    void Limb(const FVector& A,const FVector& B,double R0,double R1,FColor C,int32 Sides)
    {
        const FVector Axis=(B-A).GetSafeNormal();
        const FVector U=FVector::CrossProduct(Axis,std::abs(Axis.Z)>.92?FVector(1.,0.,0.):ZAxis).GetSafeNormal();
        const FVector V=FVector::CrossProduct(Axis,U);
        if (bOmit || Remaining()<Sides*2) return;
        const int32 Base=Positions.Num();
        for (int32 I=0; I<Sides; ++I)
        {
            const double Angle=Circle*I/Sides;
            const FVector N=U*std::cos(Angle)+V*std::sin(Angle);
            const FColor Bark=Tone(C,.958+.095*std::sin(3.*Angle+A.X*.015)+.038*std::cos(A.Y*.03+9.*Angle));
            Vertex(A+N*R0,N,Tone(Bark,.68));
            Vertex(B+N*R1,N,Bark);
        }
        for (int32 I=0; I<Sides; ++I)
        {
            const int32 J=Base+I*2, K=Base+((I+1)%Sides)*2;
            Face(J,K,K+1);
            Face(J,K+1,J+1);
        }
    }

    // Buttressed stems for the first row. The buried foot is deliberately
    // asymmetric. Its long ribs disappear into the bank, not a flat disc.
    void Bole(const FVector& Base,const FVector& Top,double Radius,FColor Bark,double Heading)
    {
        constexpr int32 Sides=8;
        if (bOmit || Remaining()<4*Sides) return;
        const int32 Start=Positions.Num();
        const FVector Stem=Top-Base;
        const double Bend=.64*std::sin(2.5*Heading);
        const FVector Elbow=Base+Stem*.224+Direction(Heading+1.97)*(Bend*Radius);
        for (int32 J=0;J<Sides;++J)
        {
            const double A=Heading+J*Circle/Sides;
            const FVector Radial=Direction(A);
            const double Rib=.56+.28*std::sin(3.*A+.57)+.16*std::cos(5.*A+Heading);
            const FColor Strip=Tone(Bark,.81+.30*Rib+.062*std::cos(A*3.));
            Vertex(Base+Radial*(Radius*(1.55+1.14*Rib))-ZAxis*20.,
                   (Radial+ZAxis*.22).GetSafeNormal(),Tone(Strip,.48));
            Vertex(Elbow+Radial*(Radius*(.994+.145*Rib)),Radial,Tone(Strip,.925));
            Vertex(Top+Radial*(Radius*.828),Radial,Strip);
        }
        for (int32 J=0;J<Sides;++J)
            for (int32 K=0;K<2;++K)
            {
                const int32 A=Start+J*3+K, B=Start+((J+1)%Sides)*3+K;
                Face(A,B,B+1);
                Face(A,B+1,A+1);
            }
    }

};
#include "DrivCanopy.inl"
} 
#include "OsloPlanting.inl"
