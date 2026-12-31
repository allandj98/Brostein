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
#if __has_include("Components/HierarchicalInstancedStaticMeshComponent.h")
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#endif
#include <cmath>

namespace DrivAutumn
{
constexpr int32 MaxFaces = 449000;
constexpr double Circle = 6.283185307179586;
static const FVector ZAxis(0.,0.,1.);

// Signed offsets in metres on the shared Tryvann road frame. Test the prop
// footprint, so stones and branches cannot protrude into the parking areas.
// Keep the random draws for suppressed geometry in the surrounding forest.
static bool ArenaPaving50(double D,double Y,double Radius)
{
    if(Y<0.){
        if(D+Radius>=2920. && D-Radius<=2999. && Y-Radius<=-7. && Y+Radius>=-46.)return true;
        if(D+Radius>=2847. && D-Radius<=2869. && Y-Radius<=-5.5 && Y+Radius>=-54.)return true;
        return D+Radius>=2620. && D-Radius<=2800. && Y-Radius<=-5. && Y+Radius>=-60.;
    }
    if(D+Radius>=2928. && D-Radius<=2990. && Y+Radius>=5.7 && Y-Radius<=28.)return true;
    return D+Radius>=2570. && D-Radius<=2610. && Y+Radius>=8. && Y-Radius<=60.;
}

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

#include "DrivForestModels.inl"

struct FAutumn
{
    FForestModels Models;
    FDrivRoadFrame Bank;
    const FDrivLots& Sites;
    bool bOmit=false;
    FRandomStream Stream;
    TArray<FVector> Positions,Normals;
    TArray<FColor> Colours;
    TArray<int32> Faces;

    explicit FAutumn(const TArray<FVector>& Route,const FDrivLots& Lots) : Bank(Route),Sites(Lots),Stream(845529)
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

    void Granite(const FVector& Base,double Radius,double H,double Angle);
    void Outcrops();
    void Fern(const FVector& Base,double Height);
    void Understorey();
    void Meadow();
    void Litter();


};

#include "DrivCanopy.inl"
#include "DrivUnderstory.inl"
#include "Try50BowlPlanting.inl"

// The large lower stones merge into the bank, the smaller ones sit at its edge.
void FAutumn::Granite(const FVector& Base,double Radius,double H,double Angle)
{
    if (Remaining()<198) return;
    DrivStone(*this,Base,Radius,H,Angle,18,Tone(Colour(0x777675),.80+.29*Random()));
}

void FAutumn::Outcrops()
{
    for (double D=Bank.Length-87.; D>2000.; D-=25.+Random()*36.)
    {
        const double Side=Random()<.58?1.:-1.;
        if (FDrivRoadFrame::Clearing(D,Side)) continue;
        const double Size=.68+Random()*.65;
        for (int32 J=0; J<5; ++J)
        {
            const double U=D+J*1.41;
            const double Offset=Side*(6.15+.49*std::abs(J-2)+Random()*1.75);
            const double H=Size*(26.+Random()*68.);
            const FVector Forward=Bank.ForwardAt(U);
            const double A=std::atan2(Forward.Y,Forward.X);
            const double Radius=Size*(81.+Random()*50.);
            if (!Bank.Fits(U,Offset,Radius*.011)) continue;
            if (FDrivJunctions::Blocks(Bank.Start+U,Offset,Radius*.011) || ArenaPaving50(Bank.Start+U,Offset,Radius*.012)) { Random(); continue; }
            Granite(Bank.Ground(U,Offset),Radius,H,A);
        }
    }
}

void FAutumn::Fern(const FVector& Base,double Height)
{
    const double Start=Random()*Circle;
    const FColor Main=Colour(Random()<.58?0x667f49:0x948046);
    for (int32 I=0; I<5; ++I)
    {
        const double A=Start+I*2.4;
        const FVector Axis=Direction(A), Cross=Direction(A+Circle*.25);
        const double H=Height*(.79+.35*Random());
        const FVector Stem=Base+Axis*(.25*H)+ZAxis*(.74*H);
        const FVector End=Base+Axis*(.98*H)+ZAxis*(H*(.71+.18*std::sin(A*2.1)));
        Tri(Base-Cross*.66,Base+Cross*.66,Stem,Tone(Main,.52),Main);
        Tri(Stem-Cross*(.054*H),Stem+Cross*(.054*H),End,Main,Tone(Main,1.19));
        for (int32 J=0; J<3; ++J)
        {
            const FVector V=Stem+(End-Stem)*(.29*J);
            const FVector Tip=V+Axis*(H*(.225-.027*J))-ZAxis*(H*(.043+.025*J));
            const FVector Spread=Cross*(H*(.26-.051*J));
            Tri(V,V+(End-Stem)*.205,Tip+Spread,Main,Tone(Main,1.13));
            Tri(V+(End-Stem)*.212,V,Tip-Spread+Axis*(.044*H),Main,Tone(Main,.93));
        }
    }
}

void FAutumn::Understorey()
{
    for (double D=Bank.Length-24.; D>0.; D-=4.4+Random()*8.)
    {
        if (ScatterBudget()<86000) break;
        const double Side=Random()<.5?1.:-1.;
        if (FDrivRoadFrame::Clearing(D,Side)) continue;
        if (D<3460. && Side>0.) continue;
        const double Offset=4.84+Random()*1.43;
        if (!Bank.Fits(D,Offset*Side,.85)) continue;
        bOmit=ArenaPaving50(Bank.Start+D,Offset*Side,.50) || FDrivJunctions::Blocks(Bank.Start+D,Offset*Side,.5) || Sites.Occupied(D,Offset*Side,.50) || FDrivRoadFrame::InRockCut(D,Side);
        Fern(Bank.Ground(D,Offset*Side)-ZAxis*4.,27.+Random()*32.);
        bOmit=false;
    }
}

void FAutumn::Meadow()
{
    // Stratify tufts along both verges. Reserve room for broad fallen leaves
    // even when many of the larger shrubs were selected in this seed.
    const int32 Count=FMath::Clamp((ScatterBudget()-17400)/8,0,10700);
    for (int32 J=0; J<Count; ++J)
    {
        const double D=(J+Random())*Bank.Length/Count;
        const double Side=(J%2)?1.:-1.;
        if (D<3460. && Side>0.) continue;
        const double A=Random(), Offset=Side*(3.83+1.79*A*A);
        if (!Bank.Fits(D,Offset,.33)) continue;
        const FVector P=Bank.Ground(D,Offset)-ZAxis*4.;
        bOmit=ArenaPaving50(Bank.Start+D,Offset,.23) || FDrivJunctions::Blocks(Bank.Start+D,Offset,.23) || Sites.Occupied(D,Offset,.3) || (FDrivRoadFrame::InRockCut(D,Side) && std::abs(Offset)>3.90);
        const double Phase=Random()*Circle;
        const bool bOat=Random()<.17;
        const FColor ColourTip=Colour(bOat?0xba9e63:(std::sin(.078*D+Side)>.17?0x8d963d:0x728c42));
        const FColor Root=Tone(ColourTip,.43);
        const double H=14.+Random()*29.;
        for (int32 K=0; K<6; ++K)
        {
            const double T=Phase+K*2.4;
            const FVector Axis=Direction(T), Span=Direction(T+Circle*.25)*(.49+.36*Random());
            const FVector A0=P+Axis*(1.7*K);
            const FVector End=A0+Axis*(H*(.14+K*.054))+ZAxis*(H*(1.05-.096*K));
            Tri(A0-Span,A0+Span,End,Root,Tone(ColourTip,.85+.29*Random()));
            if (K==0 && bOat)
            {
                const FVector Top=End+Axis*4.6+ZAxis*10.;
                const FColor Seed=Colour(0xecd096);
                Tri(End-Span*.54,End+Span*.54,Top,ColourTip,Seed);
                Tri(End+ZAxis*3.,Top,Top+Axis*3.4,Seed,Tone(Seed,.87));
            }
        }
        bOmit=false;
    }
}

void FAutumn::Litter()
{
    static constexpr uint32 LeafColour[]={0xa8491f,0xac6025,0xd5852d,0xd8a63c,0xbe842e,0xd3b161};
    const int32 Groups=FMath::Min(1800,ScatterBudget()/20);
    for (int32 J=0; J<Groups; ++J)
    {
        const double D=(J+Random())*Bank.Length/Groups;
        const double Side=J%2?1.:-1.;
        for (int32 I=0; I<10; ++I)
        {
            const double LocalD=D+Random()*1.8;
            const double A=Random();
            const FVector P=Bank.Ground(LocalD,Side*(3.51+.92*A*A))+ZAxis*1.35;
            const double Angle=Circle*Random(), Size=3.25+Random()*4.2;
            const FVector Axis=Direction(Angle)*Size, Width=Direction(Angle+Circle*.25)*(Size*.6);
            const FColor C=Colour(LeafColour[Stream.RandRange(0,5)]);
            const FVector Tip=P+Axis+ZAxis*1.9;
            Tri(P-Axis,Tip,P+Width+ZAxis*.9,C,Tone(C,1.15));
            Tri(Tip,P-Axis,P-Width+ZAxis*1.25,Tone(C,.77),C);
        }
    }
}

} // namespace DrivAutumn

void BuildDrivAutumn(UProceduralMeshComponent* Mesh,const TArray<FVector>& Path, const FDrivLots& Lots)
{
    if (!IsValid(Mesh) || !FDrivRoadFrame::IsUsable(Path)) return;

    DrivAutumn::FAutumn Grove(Path,Lots);
    if (Grove.Bank.Length>100.)
    {
        DrivAutumn::Plant(Grove,Mesh);
        DrivAutumn::PlantUnderstory(Grove,Mesh);
        Grove.Outcrops();
    }
    Grove.Understorey();
    Grove.Meadow();
    Grove.Litter();
    DrivAutumn::ArenaWestFlora50(Grove,Mesh);
    TArray<FVector2D> UV;
    UV.Reserve(Grove.Positions.Num());
    for (int32 I=0; I<Grove.Positions.Num(); ++I)
        UV.Add(DrivLandscapeUV(Grove.Positions[I],Grove.Colours[I]));
    const TArray<FProcMeshTangent> Tangents;
    DrivLocalTextureOrigins(Grove.Positions,Grove.Normals,Grove.Colours,Grove.Faces,UV);
    Mesh->CreateMeshSection(0,Grove.Positions,Grove.Faces,Grove.Normals,UV,Grove.Colours,Tangents,false);
}
