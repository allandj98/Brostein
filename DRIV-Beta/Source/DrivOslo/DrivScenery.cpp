#include "DrivScenery.h"
#include "DrivCountdown.h"
#include "DrivRoadFrame.h"
#include "DrivLots.h"
#include "DrivStone.h"
#include "DrivTextureOrigin.h"
#include "GameFramework/Actor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "Components/PointLightComponent.h"

#include "Math/RandomStream.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"
#include "ProceduralMeshComponent.h"
#if __has_include("Misc/FileHelper.h")
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#endif
#include <cmath>

namespace DrivScenery
{
constexpr double Turn = 6.283185307179586;
constexpr int32 MaxTriangles = 697000;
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

// Interpolate stable, irregular pockets of exposed soil and dry grass.
// Evaluation happens once, only at unpaved terrain vertices. It does not
// advance the route's random stream or depend on the visible road chunk.
static double GroundPatch(double X,double Y)
{
    const auto Sample=[](int32 U,int32 V)
    {
        uint32 Value=uint32(U)*73856093u ^ uint32(V)*19349663u ^ 0x9e3779b9u;
        Value=(Value^(Value>>16))*0x7feb352du;
        Value=(Value^(Value>>15))*0x846ca68bu;
        return double(Value^(Value>>16))/4294967295.;
    };
    const int32 I=int32(std::floor(X)), J=int32(std::floor(Y));
    const double A=Ease(X-I), B=Ease(Y-J);
    const double Low=(1.-A)*Sample(I,J)+A*Sample(I+1,J);
    const double High=(1.-A)*Sample(I,J+1)+A*Sample(I+1,J+1);
    return Low+(High-Low)*B;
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

    explicit FBatch(int32 Capacity=1220000)
    {
        Points.Reserve(Capacity);
        Normals.Reserve(Capacity);
        Colors.Reserve(Capacity);
        Indices.Reserve(FMath::Min(Capacity*2,3*MaxTriangles));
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

#include "DrivPaintArc.inl"

struct FWorld
{
    const TArray<FVector>& Path;
    bool bGravel=false;
    const double Start;
    const double Length;
    FDrivRoadFrame Frame;
    FRandomStream Stream;
    FBatch Batch;
    FDrivLots Lots;
    struct FBranchPoint { FVector P,N; FVector2D UV; FColor Tint; };
    TArray<FBranchPoint> BranchPoints;

    FWorld(const TArray<FVector>& InPath, double InStart)
        : Path(InPath), Start(InStart), Length((Path.Num()-1) * 2.),
          Frame(InPath,InStart), Stream(174731 + FMath::RoundToInt32(InStart * 3.)) {}

    double R() { return Stream.FRand(); }

    FVector Centre(double S) const { return Frame.Centre(S); }
    FVector ForwardAt(double S) const { return Frame.ForwardAt(S); }
    FVector Right(double S) const { return Frame.Right(S); }
    FVector Ground(double S,double Side) const { return Frame.Ground(S,Side); }

    FColor Soil(double S, double Side)
    {
        const double A = std::abs(Side), D = S + Start;
        const double Warm = .49 + .29*std::sin(D*.164+Side*.64) + .22*std::cos(D*.054-Side*.92);
        const double Irregular = .935 + R()*.13;
        if (A <= 3.68 && S<=Length+12.)
        {
            // Long patches of different aggregate, with independent wear on
            // each half of the road. Keep this deterministic and stationary.
            const double Patch=.5+.30*std::sin(D*.073+Side*.38)+.20*std::cos(D*.019-Side*.16);
            const double Drift=.085*std::sin(D*.171+Side)+.055*std::cos(D*.056);
            const double Tracks=std::abs(std::abs(A-1.68-Drift)-.75);
            const double Wear=(1.-Ease(Tracks/.48))*(.65+.35*Warm);
            const double Edge=Ease((A-RoadRadius+.53+.10*std::sin(D*.73+Side))/.86)*
                Ease((FDrivJunctions::Clearance(D,Side)+.5)/2.);
            const double Resurface=Ease((std::sin(.034*D+.09*Side)+.26*std::cos(.129*D-.25*Side)-.70)*9.);
            const double MixAge=.11*(GroundPatch(D*.18,Side*1.4)-.5);
            const FColor Tar=Mix(Paint(0x2c3340),Paint(0x727271),.52*Patch+.31*Warm-.25*Resurface+MixAge);
            const FColor Gravel=Mix(Paint(0x7f735f),Paint(0xa4967e),.67*Warm);
            if (bGravel)
            {
                const double Speckle=GroundPatch(D*.71,Side*1.8);
                FColor Stone=Shade(Mix(Gravel,Paint(0xc8aa82),.17+.38*Patch+.19*Speckle),
                    Irregular*(1.-.14*Wear-.07*Edge));
                Stone.A=238;
                return Stone;
            }
            FColor C=Shade(Mix(Tar,Gravel,.92*Edge),(.52+.48*Irregular)*(1.-.151*Wear));
            // Temporary roughness channel transferred to UV1 by Pavement().
            C.A=Channel(255.*(.837+.040*Patch-.142*Wear+.069*Edge));
            return C;
        }
        // Dry hummocks, damp dark pockets and a ragged shoulder of grit.
        // The field follows the stations through bends and across chunk joins.
        const double Hollow=GroundPatch(.054*D-.037*Side,.105*Side+.019*D);
        const double Duff=GroundPatch(.133*D+.175*Side,.23*Side-.046*D);
        const double Damp=Clamp01(.59*Hollow+.41*Duff+.086*std::sin(D*.067+Side*.23));
        const double Woods=Ease((A-7.)/19.)*(FDrivRoadFrame::Clearing(D,Side)?.29:1.);
        const double Edge=A-(Side>0. && D<3460.?5.88:3.76);
        const double Peat=Ease((.18+.89*Duff-Edge)/.79);
        const double Lichen=GroundPatch(.216*D-.41*Side,.29*Side+.067*D);
        const double Meadow=.29*Warm+.40*Duff+.31*Lichen;
        FColor Grass=Mix(Paint(0x2c644c),Paint(0x8eae42),Meadow);
        Grass=Mix(Grass,Paint(0xb7a14c),Ease((.48-Damp)*2.48)*.62);
        Grass=Mix(Grass,Paint(0x23493e),Woods*(.37+.47*Damp));
        const double Needles=Ease((.61*Duff+.39*Lichen-.48)*2.87);
        Grass=Mix(Grass,Paint(0x635039),Needles*(.31+.55*Woods));
        Grass=Mix(Grass,Paint(0x867359),Peat*.91);
        FColor SoilTint=Shade(Grass,(1.07-.16*Damp-.08*Woods)*(.71+.16*Lichen+.21*Irregular));
        SoilTint.A=0;
        return SoilTint;
    }

    // +/-3.68 m includes the strip of loose gravel. Keep the same triangles
    // and normals at the shoulder seam, without a second layer or a Z bias.
    static constexpr int32 PavedHalf=5;
    int32 LastPavedRow() const { return FDrivRoadFrame::Before+Path.Num()-1+6; }
    void Pavement(UProceduralMeshComponent* Mesh) const;

    void Surface(bool bPavedSection=false)
    {
        constexpr int32 Half = FDrivRoadFrame::Half;
        constexpr int32 Columns = Half*2+1;
        const int32 Rows = Frame.Rows.Num();
        for (int32 I=0; I<Rows; ++I)
        {
            const double S = (I-FDrivRoadFrame::Before)*2.;
            for (int32 J=-Half; J<=Half; ++J)
            {
                const double Nominal=J<0 ? -FDrivRoadFrame::Profile[-J] : FDrivRoadFrame::Profile[J];
                const double Side=Frame.Offset(I,Nominal);
                FVector Site=Frame.Grid(I,Side);
                // Roll the edge of the parking hillside down into the
                // surveyed terrain. Otherwise its vertical skirt is visible
                // from the high lookout camera over the eastern tree line.
                if(S>Length-540. && Length>=5500. && std::abs(Side)>178.)
                    Site.Z-=10600.*Ease((std::abs(Side)-178.)/114.)*Ease((S-Length+540.)/330.);
                Batch.Vertex(Site,Up,Soil(S,Side));
            }
        }
        // Shared slope normals eliminate the crosswise bands of a flat grid.
        for (int32 I=0; I<Rows; ++I)
        {
            for (int32 J=0; J<Columns; ++J)
            {
                const int32 K = I*Columns+J;
                const FVector Along = Batch.Points[I+1<Rows ? K+Columns : K] - Batch.Points[I ? K-Columns : K];
                const FVector Across = Batch.Points[J+1<Columns ? K+1 : K] - Batch.Points[J ? K-1 : K];
                const FVector N=FVector::CrossProduct(Along,Across).GetSafeNormal();
                Batch.Normals[K] = N.Z>0. ? N : Up;
                if (I+1 < Rows && J+1 < Columns)
                {
                    if (bPavedSection && I<LastPavedRow() && J>=Half-PavedHalf && J<Half+PavedHalf)
                    {
                        Batch.PavedTriangles+=2;
                        continue;
                    }
                    Batch.Face(K,K+Columns,K+Columns+1);
                    Batch.Face(K,K+Columns+1,K+1);
                }
            }
        }
        // Intersecting banks can have slightly different heights. Extend the
        // outer edge down so the opposite side never shows daylight below it.
        double Bottom=Path[0].Z-40000.;
        for (const FVector& P : Path) Bottom=FMath::Min(Bottom,P.Z-40000.);
        for (int32 I=1; I<Rows; ++I)
        {
            for (int32 J=0; J<Columns; J+=Columns-1)
            {
                const FVector P=Batch.Points[(I-1)*Columns+J], Q=Batch.Points[I*Columns+J];
                Batch.Quad(P,Q,FVector(Q.X,Q.Y,Bottom),FVector(P.X,P.Y,Bottom),Paint(0x36422c));
            }
        }
        // The unmarked final section still has a white line at each edge.
        const FColor White=Paint(0xd3d1bf), Yellow=Paint(0xd7aa42);
        for (int32 I=-FDrivRoadFrame::Before; !bGravel && I<Path.Num()-1; ++I)
        {
            const double S=I*2.;
            const FPaintArc Arc(Frame,S);
            const int32 Steps=Arc.PaintSteps();
            const FVector Lift=Up*.55;
            const auto Line=[&](double A,double B,FColor C)
            {
                FVector L=Ground(S,A)+Lift, R=Ground(S,B)+Lift;
                for (int32 J=1; J<=Steps; ++J)
                {
                    const double U=double(J)/Steps;
                    const double T=S+2.*U, Delta=Arc.Shift(U);
                    const FVector P=Ground(T,A+Delta)+Lift,Q=Ground(T,B+Delta)+Lift;
                    // Broad variations in the age of each paint run.
                    const double D=Start+S+2.*(J-.5)/Steps;
                    const double Age=.924+.051*std::sin(.31*D+A)+.043*std::cos(.074*D-A)
                        +.105*(GroundPatch(D*2.07,A*2.)-.5);
                    Batch.Quad(L,P,Q,R,Shade(C,Age));
                    L=P; R=Q;
                }
            };
            if (S+Start<5300. && I%3==0) Line(-.058,.058,Yellow);
            if (FDrivJunctions::Clearance(S+Start+1.,1.)>=0.) Line(3.09,3.20,White);
            if (FDrivJunctions::Clearance(S+Start+1.,-1.)>=0.) Line(-3.20,-3.09,White);
        }

        // The two paved lanes beyond this point are built in TryvannTop.inl.
    }

    void Tower();
    void Village();
    void SkiJump();
    void Lake();
    void Hills();
    void Details();
    void Clump(const FVector& P, double Radius, double Height, FColor Color, int32 Sides);
};

#include "DrivArena.inl"
#include "DrivJunctions.inl"
#include "DrivRoadside.inl"

void FWorld::Tower()
{
    // The 118 m landmark has a tapered concrete shaft, an overhanging seven-
    // level cylindrical head, a glazed gallery, dishes and a steel aerial.
    // The timing line is below the tower. Keep both visible in perspective.
    const double MastStation=Length+390.;
    const FVector Base = Path.Last()+FVector(39000.,-3500.,1230.);
    const FVector Along = ForwardAt(MastStation), Across = Right(MastStation);
    const auto Booth = [&](double X,double Y,double Z,const FVector& Size,FColor Colour)
    {
        Batch.Box(Base+Along*X+Across*Y+Up*Z,Size,Colour,Along);
    };
    const FColor Concrete = Paint(0xb6b0a5), Panel = Paint(0xd2bd8a);
    const FColor Steel = Paint(0x849094), Dark = Paint(0x344047), White = Paint(0xe6e5dc);
    const auto Point = [&](double Z, double Radius=0., double T=0.)
    {
        return Base + (Up*Z + Radial(T)*Radius)*100.;
    };
    const auto Drum = [&](double Lo, double Hi, double R1, double R2, FColor C, int32 Segments=56)
    {
        for (int32 I=0; I<Segments; ++I)
        {
            const double A = Turn*I/Segments, B = Turn*(I+1)/Segments;
            Batch.Quad(Point(Lo,R1,A),Point(Lo,R1,B),Point(Hi,R2,B),Point(Hi,R2,A),
                Shade(C, .983+.017*std::cos(A*17.)));
        }
    };
    Drum(-4.,1.8,5.33,5.33,Dark);
    Drum(1.8,41.6,5.33,4.05,Concrete);
    Drum(41.6,43.5,4.05,8.95,Shade(Concrete,.84));
    // Ochre fluted cladding, with five horizontal shadow joints. The
    // observation gallery has an aluminium fascia, distinct from the drum.
    for (int32 I=0; I<5; ++I)
    {
        const double Z = 43.5+I*4.96;
        Drum(Z,Z+4.96,8.95,8.95,Shade(Panel,.925+.018*I));
        Drum(Z,Z+.24,9.06,9.06,Paint(0x817662));
    }
    for (int32 I=0; I<96; ++I)
    {
        const double T = Turn*I/96.;
        Batch.Pole(Point(43.5,8.97,T),Point(68.3,8.97,T),5.,5.,Paint(0xe1ce9e),4);
    }
    Drum(68.3,69.2,9.1,9.22,Dark);
    Drum(69.2,70.6,9.24,9.2,White);
    Drum(70.6,72.9,9.18,9.38,Paint(0x284456));
    Drum(72.9,73.5,9.38,9.43,Paint(0x537286));
    Drum(73.5,75.8,9.46,9.40,Shade(White,.93));
    Drum(75.8,76.15,9.48,9.48,Dark);
    Drum(76.15,76.15,9.48,3.,Steel);
    for (int32 I=0; I<48; ++I)
    {
        const double T = Turn*I/48.;
        Batch.Pole(Point(70.6,9.21,T),Point(73.5,9.47,T),9.,9.,Concrete,4);
    }
    // Narrow equipment column and flared steel platform above the roof.
    Drum(76.,87.,3.,2.04,Dark,24);
    Drum(84.95,86.8,3.96,8.16,Steel);
    Drum(84.95,84.95,2.18,3.96,Dark);
    Drum(86.8,87.25,8.16,8.16,Dark);
    Drum(87.25,87.25,8.16,1.,Steel);
    for (int32 I=0; I<12; ++I)
    {
        const double T = Turn*I/12., Z = I%2 ? 80.3 : 82.8;
        Batch.Pole(Point(76.,3.42,T),Point(85.,3.42,T),11.,11.,Steel);
        Batch.Pole(Point(83.6,3.42,T),Point(86.8,8.16,T),13.,10.,Dark);
        if (I!=0 && I!=4 && I!=7) continue;
        const FVector CentreDish = Point(Z,4.75,T), Tangent = Radial(T+Turn*.25);
        Batch.Pole(Point(76.,3.42,T),CentreDish,19.,14.,Steel);
        const auto Rim = [&](double A)
        {
            return CentreDish + Radial(T)*32. + (Tangent*std::cos(A)+Up*std::sin(A))*124.;
        };
        for (int32 J=0; J<16; ++J)
        {
            Batch.Tri(CentreDish,Rim(Turn*J/16.),Rim(Turn*(J+1)/16.),White);
        }
    }
    Batch.Pole(Point(87.),Point(107.),125.,90.,Dark,12,true);
    for (int32 I=0; I<6; ++I)
    {
        const double T = Turn*I/6.;
        Batch.Pole(Point(87.,2.28,T),Point(108.,1.42,T),10.,7.,Steel);
        for (int32 J=0; J<10; ++J)
        {
            const double Z=87.+2.1*J, Radius=2.28-.086*J;
            Batch.Pole(Point(Z,Radius,T),Point(Z+2.1,Radius-.086,T+Turn/6.),5.,5.,Panel,3);
        }
    }
    Batch.Pole(Point(107.),Point(117.5),58.,28.,Steel,12,true);
    Batch.Pole(Point(117.5),Point(118.),27.,25.,Paint(0xff3720),10,true);
    // Service entrance and glazed lobby on the ground floor.
    Booth(-370.,0.,115.,FVector(1030.,1560.,550.),Dark);
    Booth(-370.,0.,395.,FVector(1100.,1640.,42.),Panel);
    for (int32 I=0; I<12; ++I)
    {
        Booth(-892.,-660.+I*120.,205.,FVector(17.,104.,224.),Paint(0x537587));
    }
    Booth(-634.,-786.,139.,FVector(180.,22.,285.),Paint(0xab4025));
    Booth(-641.,-868.,298.,FVector(234.,230.,16.),White);
}

#include "DrivGardens.inl"

#include "DrivBuildings.inl"
#include "DrivGarage.inl"

void FWorld::Village()
{
    const FDrivGarageModel TimberGarage;
    // Norwegian timber cladding and two roof finishes. A house has its own
    // proportion, finish and fenestration, with a matching detached garage.
    const uint32 Siding[]={0xa53b30,0xe3dbc3,0xd5a557,0xac4a38,0x5a9089,0xf0ede6,0x324557};
    const FColor Slate=Paint(0x344154), Paving=Paint(0x85837e);
    // Keep the detailed timber house kit but anchor it on mapped residential
    // parcels, preserving the open plots between houses on Holmenkollveien.
    FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/tryvann-lots.csv");
    if(!FPaths::FileExists(File))File=FPaths::ProjectContentDir()/TEXT("DrivData/tryvann-lots.csv");
    TArray<FString> Lines,Fields;
    FFileHelper::LoadFileToStringArray(Lines,*File);
    for(int32 Side : {-1,1})
    {
        for(const FString& Line:Lines)
        {
            if(Line.ParseIntoArray(Fields,TEXT(","),false)!=4)continue;
            const double S=FCString::Atod(*Fields[0])-Start;
            const double Setback=FCString::Atod(*Fields[1])*Side;
            if(!(S>=12. && S<Length-17. && Setback>=11.5 && Setback<=47.))continue;
            if (!Batch.Fits(2900)) return;
            if (!Frame.Fits(S,Side*Setback,9.))continue;
            const double W=FMath::Clamp(FCString::Atod(*Fields[2])*44.,417.,779.);
            const double Depth=FMath::Clamp(FCString::Atod(*Fields[3])*46.,325.,FMath::Min(555.,(Setback-6.85)*100.));
            if(Lots.Occupied(S+Start,Side*Setback,W*.009))continue;
            const bool Tall=R()<.64;
            const double Rise=225.+R()*93.;
            const int32 Palette=Stream.RandRange(0,6);
            const bool RedRoof=R()<.32, HasGarage=R()>.27 && Setback>15. && Setback<25.;
            // Consume the same sequence of random numbers even where an
            // apron now replaces an old lot, preserving all later stations.
            const double D=S+Start;
            if (FDrivJunctions::Blocks(D,Side*Setback,8.8)
                || FDrivJunctions::Blocks(D,Side*6.,W*.01+.45)) continue;
            const double Seed=.83*D+Side;
            const int32 Style=FMath::RoundToInt32(D*3.17+Side)%5;
            const bool Modern=Style==2 || Style==4;
            const double Eaves=(Tall ? 585.:334.)+17.*std::sin(Seed);
            const double Pitch=Rise*(Modern?.64:1.);
            const FColor Wall=Paint(Siding[Palette],.975+.05*std::cos(D));
            const FColor Roof=RedRoof && !Modern ? Paint(0x9b4a32):Shade(Slate,.91+.09*std::sin(Seed));
            const FColor Trim=Modern ? Paint(0x434747):(Palette==5?Paint(0xb9b8ae):Paint(0xd8d4c7));
            const FDrivVilla House{Batch,Ground(S,Side*Setback),ForwardAt(S),Right(S)*Side,
                                   W,Depth,Eaves,Pitch,Seed,Wall,Roof,Trim,Style};
            House.Residence(Tall);
            Lots.Add(D,Side*Setback,W*.01,Depth*.01,false);
            if(Setback>29.)continue;
            DrivAccess(*this,S,Side,Setback-Depth*.01-2.02,House.P(0.,-Depth-202.,8.),false,Paint(0x948e80));
            if (Setback>=15. && std::sin(Seed)>-.73) DrivGarden(*this,S,Side,W*.01,Trim);
            DrivPost(*this,S,Side);
            if (!HasGarage) continue;
            const double G=S+(W+370.)*.01;
            const double Offset=Setback-3.;
            if (!Frame.Fits(G,Side*Offset,4.5)
                || FDrivJunctions::Blocks(Start+G,Side*Offset,4.5)
                || FDrivJunctions::Blocks(Start+G,Side*6.,2.7))continue;
            const FVector Base=Ground(G,Side*Offset);
            const FVector Gap=Base-House.Origin;
            if (std::abs(FVector::DotProduct(Gap,House.Axis))<W+294.) continue;
            const FDrivVilla Garage{Batch,Base,ForwardAt(G),Right(G)*Side,
                                    245.,305.,288.,Modern?76.:133.,Seed,Shade(Wall,.94),Roof,Trim,Style};
            if (!TimberGarage.Place(Garage,G)) Garage.GarageFront();
            Lots.Add(G+Start,Offset*Side,2.45,3.05,true);
            const FVector Threshold=Garage.P(0.,-316.,3.);
            DrivAccess(*this,G,Side,Offset-3.16,Threshold,true,Paving);
            if(std::cos(G*.27)>.02 && Batch.Fits(440))
                DrivDrivewayCar(*this,Garage,G,Side,Offset-3.16,Threshold);
        }
    }
    // Keep the verge lights out of driveways and junction openings.
    for (double S=7.; S+Start<SkiJumpDistance+150. && S<Length; S+=42.)
    {
        if (!Frame.Fits(S,-4.47,.15) || FDrivJunctions::Blocks(Start+S,-4.47,.35)
            || Lots.Occupied(Start+S,-4.47,.31)) continue;
        const FVector P=Ground(S,-4.47), Head=P+Right(S)*148.+Up*684.;
        Batch.Pole(P-Up*35.,P+Up*656.,10.,6.,Slate,7);
        Batch.Pole(P+Up*656.,Head,4.,4.,Slate,5);
        Batch.Box(Head,FVector(47.,77.,13.),Slate,ForwardAt(S));
        Batch.Box(Head-Up*9.,FVector(39.,70.,9.),Paint(0xffebc1),ForwardAt(S));
    }
}

#include "DrivStadium.inl"
#include "TryvannHeritage.inl"

void FWorld::SkiJump()
{
    const double Here=SkiJumpDistance-Start;
    if(Here<0. || Here>Length)return;
    // Match the footprint in the Oslo atlas. Coordinates in the shared north/east
    // frame are identical on all four climbs. Only the vertical datum changes.
    const FVector Top(131800.,-44100.,Centre(Here).Z);
    const FVector Along=Radial(Turn*300./360.);
    const FVector Across=FVector::CrossProduct(Up,Along);
    const FVector Origin=Top-Along*9400.;
    const FArenaSpace Arena(Batch,Origin,Along);
    const FColor Bright=Paint(0xf2f3ee), Steel=Paint(0x9aa7af), FramePaint=Paint(0x677786);
    const FColor Dark=Paint(0x303e4a), Glass=Paint(0x325269), Silver=Paint(0xc6cfd0);
    const auto P=[&](double X,double Y,double Z){return Arena.P(X,Y,Z);};
    const auto Height=[](double T){return 20.+76.*T*(.21+T*(1.59-.80*T));};
    const auto Span=[](double T){return 5.6+2.2*T+1.2*T*T;};
    const auto Depth=[](double T){return 4.1+3.8*std::sin(UE_PI*T);};
    const auto Ramp=[&](double T,double Side,double Lift){
        return P(-29.+126.*T,Side*Span(T),Height(T)+Lift);
    };
    // Perforated aluminium side screens above a hollow, triangulated steel box.
    // The whole upper half projects into open air above the ridge.
    constexpr int32 Sections=34;
    for(int32 I=0;I<Sections;++I){
        const double T=double(I)/Sections,U=double(I+1)/Sections;
        Batch.Quad(Ramp(T,-1.,0.),Ramp(U,-1.,0.),Ramp(U,1.,0.),Ramp(T,1.,0.),Silver);
        Batch.Quad(Ramp(T,-.62,-Depth(T)),Ramp(T,.62,-Depth(T)),Ramp(U,.62,-Depth(U)),Ramp(U,-.62,-Depth(U)),Dark);
        for(double Side:{-1.,1.}){
            const FVector Low=Ramp(T,Side*.91,-Depth(T)),Next=Ramp(U,Side*.91,-Depth(U));
            const FVector High=Ramp(T,Side,-.9),Far=Ramp(U,Side,-.9);
            const FVector Outer=Ramp(T,Side*1.065,4.15),Edge=Ramp(U,Side*1.065,4.15);
            // Wind screens visible from either side on the descent too.
            Batch.Quad(High,Far,Edge,Outer,Shade(Silver,I%2?.93:1.02));
            Batch.Quad(Outer,Edge,Far,High,Shade(Steel,I%2?1.:.95));
            Batch.Pole(High,Far,38.,38.,Bright,5);
            Batch.Pole(Outer,Edge,32.,32.,Bright,5);
            Batch.Pole(High,Outer,11.,11.,FramePaint,4);
            Batch.Pole(Low,Next,42.,42.,Steel,6);
            Batch.Pole(Low,Far,21.,21.,Steel,4);
            Batch.Pole(High,Next,20.,20.,FramePaint,4);
            Batch.Pole(Low,High,14.,14.,Silver,4);
            Batch.Pole(Ramp(T,Side*.11,.14),Ramp(U,Side*.11,.14),11.,11.,Glass,4);
            if(I%2==0)Batch.Pole(Low,Ramp(T,-Side*.91,-Depth(T)),16.,16.,Steel,4);
        }
    }
    for(double Side:{-1.,1.}){
        const FVector Foot=P(17.,Side*4.8,-21.);
        Batch.Pole(Foot,Ramp(.56,Side*.74,-6.9),342.,205.,FramePaint,8);
        Batch.Pole(Foot,Ramp(.19,Side*.71,-5.9),285.,148.,Steel,8);
        Batch.Pole(P(-23.,Side*3.7,-16.),Ramp(.075,Side*.74,-4.6),174.,108.,Steel,7);
    }
    // Narrow glazed observation deck with a thin projecting eave.
    Arena.Block(94.,0.,94.65,16.,18.5,5.45,Glass);
    Arena.Block(94.,0.,91.95,16.4,19.,1.12,FramePaint);
    for(int32 J=-4;J<=4;++J){
        Arena.Block(94.+J*1.92,0.,95.25,.16,18.85,5.5,Silver);
        Arena.Block(102.04,J*2.1,95.25,.14,.16,5.5,Silver);
    }
    Arena.Block(94.,0.,98.,17.2,19.6,1.08,Bright);
    Arena.Block(94.,0.,98.66,17.3,19.7,.34,Steel);
    DrivStands(Arena);

    // Timber and glass visitor pavilion beside the ramp at the edge of the hill.
    const FArenaSpace Lodge(Batch,P(64.,35.,22.),Along);
    Lodge.Block(0.,0.,-14.,42.,19.,39.,Paint(0x7b8080));
    Lodge.Block(0.,0.,6.9,41.8,18.9,4.1,Glass);
    Lodge.Block(0.,0.,9.1,44.,20.5,.92,Dark);
    Lodge.Block(0.,0.,9.68,44.2,20.7,.24,Paint(0xa7885c));
    for(int32 I=-14;I<=14;++I)
        Lodge.Block(I*1.47,0.,6.8,.29,19.75,4.63,Paint(0xb18455));
    for(int32 I=-6;I<=6;++I)
        Lodge.Block(-21.,I*1.46,6.8,.28,.32,4.63,Paint(0x9b7146));
    for(double Side:{-1.,1.}){
        // Service staircases rise with the stands on each side of the bowl.
        for(int32 J=0;J<20;++J)
            Arena.Block(-120.+J*4.6,Side*35.8,-8.+J*.335,4.68,5.6,21.+J*.67,Shade(Steel,J%2?.88:.99));
        for(int32 J=0;J<7;++J){
            const double X=-101.+J*10.5;
            const double Y=Side*41.;
            Batch.Pole(P(X,Y,-16.),P(X,Y,19.),15.,9.,Bright,6);
            const FColor Red=Paint(0xbd1f33),Blue=Paint(0x163566);
            Arena.Block(X+2.7,Y,17.,5.4,.12,3.62,Red);
            Arena.Block(X+1.95,Y,17.,.94,.15,3.62,Bright);
            Arena.Block(X+2.7,Y,17.,5.41,.15,.94,Bright);
            Arena.Block(X+1.95,Y,17.,.48,.18,3.64,Blue);
            Arena.Block(X+2.7,Y,17.,5.41,.18,.48,Blue);
        }
    }
}
void FWorld::Lake()
{
    if (!Frame.bHasLake) return;
    // The shoreline is formed by the actual banks cutting this single level.
    // Tight strips of sky colour break up the darker reflections at the edge.
    constexpr int32 Sides=84, Rings=13;
    const FColor Deep=Paint(0x416d85), Shallow=Paint(0x496a65), Sky=Paint(0x859fa4);
    const FVector X=Frame.LakeAlong*(100.*FDrivRoadFrame::LakeLength);
    const FVector Y=Frame.LakeAcross*(100.*FDrivRoadFrame::LakeWidth);
    const int32 Hub=Batch.Vertex(Frame.LakeCentre,Up,Deep);
    for (int32 I=1; I<=Rings; ++I)
    {
        const double T=1.07*I/Rings;
        for (int32 J=0; J<Sides; ++J)
        {
            const double A=Turn*J/Sides;
            const FColor Colour=Mix(Deep,Shallow,Ease((T-.58)/.39));
            const FVector P=Frame.LakeCentre+(X*std::cos(A)+Y*std::sin(A))*T;
            Batch.Vertex(P,Up,Shade(Colour,1.+.04*std::sin(A*8.+I)));
        }
        for (int32 J=0; J<Sides; ++J)
        {
            const int32 First=Hub+1+(I-1)*Sides;
            const int32 A=First+J, B=First+(J+1)%Sides;
            if (I==1) Batch.Face(Hub,A,B);
            else
            {
                Batch.Face(A-Sides,A,B);
                Batch.Face(A-Sides,B,B-Sides);
            }
        }
    }
    for (int32 J=0; J<330; ++J)
    {
        const double T=.86*std::sqrt(R()), A=Turn*R();
        const FVector P=Frame.LakeCentre+(X*std::cos(A)+Y*std::sin(A))*T+Up*1.7;
        const FVector Long=Frame.LakeAlong*(43.+R()*240.);
        const FVector Short=Frame.LakeAcross*(3.+R()*11.);
        Batch.Tri(P-Long,P+Long,P+Short,Mix(Deep,Sky,.14+R()*.54));
    }
}

#include "DrivOsloStreet.inl"

void FWorld::Hills()
{
    const FVector Mid = (Path[0]+Path.Last())*.5;
    const FVector Uphill=FDrivRoadFrame::Flat(Path.Last()-Path[0]);
    const uint32 Palette[] = {0x1e5053,0x35636e,0x567b91,0x7b97ad};
    for (int32 Layer=0; Layer<4; ++Layer)
    {
        constexpr int32 Sides=360;
        const double Radius = Length*.5 + 318. + Layer*480.;
        const auto Ridge = [&](int32 I)
        {
            const double T = Turn*I/Sides;
            const double H = 42. + 22.*Layer + 46.*std::sin(5.*T+Layer*2.16)
                + 24.*std::sin(11.*T-Layer*1.7) + 14.*std::cos(23.*T+Layer) + 6.*std::sin(73.*T);
            const FVector D = Radial(T);
            // Let the ridge fall toward the city. A summit-height ring
            // otherwise blocks the sky above the first houses on descent.
            const double Mountain=Ease((FVector::DotProduct(Uphill,D)+.87)/1.55);
            const double Base=Path[0].Z+(Path.Last().Z-Path[0].Z)*Mountain;
            // Broad forest folds on either side of the crest. Maintain an
            // open notch in the valley behind the observation platform.
            const double Valley=Ease((1.-FVector::DotProduct(Uphill,D))*9.);
            const double Shoulder=Mountain*(.34+.66*Valley)*(69.+38.*Layer+
                34.*std::sin(8.*T-1.7*Layer)+19.*std::sin(17.*T+Layer*.72));
            const double Skyline=Base+100.*(H*(.51+.49*Mountain)+Layer*25.*(1.-Mountain)+Shoulder);
            return FVector(Mid.X+D.X*Radius*100.,Mid.Y+D.Y*Radius*100.,Skyline);
        };
        for (int32 I=0; I<Sides; ++I)
        {
            const FVector A=Ridge(I), B=Ridge(I+1);
            const FVector C(B.X,B.Y,Path[0].Z-42000.), D(A.X,A.Y,C.Z);
            Batch.Quad(A,B,C,D,Paint(Palette[Layer]));
            if (Layer == 0)
            {
                // Dark, uneven conifer silhouette along the nearest ridge.
                for (int32 J=0; J<6; ++J)
                {
                    const FVector U=A+(B-A)*(J/6.), V=A+(B-A)*((J+1)/6.);
                    Batch.Tri(U,V,(U+V)*.5+Up*(220.+R()*720.),Paint(Palette[0]));
                }
            }
        }
    }
}

// Eroded stone shoulders use shared normals, a darkened base and a moss cap.
void FWorld::Clump(const FVector& P, double Radius, double Height, FColor Color, int32 Sides)
{
    const int32 Count=Sides+6;
    if (Batch.Fits(11*Count))
        DrivStone(Batch,P,Radius,Height,Turn*R(),Count,Color);
}

#include "DrivGuardrail.inl"

void FWorld::Details()
{
    // Isolated seed keeps all existing chips, lots and distant trees stable.
    if (Length>=5500.)
    {
        FRandomStream Summit(5498);
        for (int32 Side=-1;Side<=1;Side+=2)
        {
            const double Limit=Side<0?-6.:8.;
            for(double D=-78.;D<Limit;D+=4.7+Summit.FRand()*6.2)
            {
                if (Side>0 && std::abs(Length+D+Start-5558.)<4.) continue;
                const double Lateral=Side*(5.15+2.9*Summit.FRand());
                for(int32 J=0;J<3;++J)
                {
                    const double Radius=(46.+53.*Summit.FRand())/(1.+.32*J);
                    const double Height=Radius*(.64+.19*Summit.FRand());
                    const double Angle=Turn*Summit.FRand();
                    const FVector P=Ground(Length+D+.91*J,Lateral+Side*(.51*J));
                    if(Batch.Fits(132)) DrivStone(Batch,P,Radius,Height,Angle,12,Paint(0x85817a,.81+.32*Summit.FRand()));
                }
            }
        }
    }
    DrivGuardrail(*this);
    // Irregular rock gardens and low scrub make the road shoulder read at
    // riding height. Place the small details before filling the remaining
    // triangle budget with aggregate, so coverage is even along the full route.
    const uint32 Flowers[] = {0xe9bf48,0xeae0c0,0xa9a4db,0x9f7497};
    for (int32 Side=-1; Side<=1; Side+=2)
    {
        for (double S=0.; S<Length-82.; S+=10.8)
        {
            if (!Batch.Fits(55500)) break;
            const double D=S+R()*7., Offset=Side*(5.35+6.8*R());
            if (FDrivRoadFrame::Clearing(D+Start,Offset)) continue;
            if (D+Start<2010. && R()<.55) continue;
            if (D+Start<3460. && Side>0 && Offset<7.5) continue;
            if (FDrivRoadFrame::Clearing(D+Start,Offset)) continue;
            const bool bRock=R()<.51;
            const double Radius=31.+130.*R();
            if (!Frame.Fits(D,Offset,Radius*.015)) continue;
            const FVector P=Ground(D,Offset);
            if (bRock && (Lots.Occupied(D+Start,Offset,Radius*.019) ||
                          FDrivJunctions::Blocks(D+Start,Offset,Radius*.019)))
            {
                // Match the colour, aspect and two orientation draws.
                R(); R(); R(); R();
                continue;
            }
            if (bRock)
            {
                const FColor Stone=Mix(Paint(0x575853),Paint(0x939486),R());
                Clump(P,Radius,Radius*(.45+.35*R()),Stone,8);
                Clump(P+FVector(Radius*.84,Radius*.19,0.),Radius*.54,Radius*.36,Shade(Stone,.87),6);
            }
        }
        for (double S=0.; S<Length-82.; S+=.96)
        {
            if (!Batch.Fits(32000)) break;
            const double D=S+.92*R(), R1=R(), Offset=Side*(3.77+2.64*R1*R1);
            if ((Side>0 && D+Start<3460.) || !Frame.Fits(D,Offset,.30)) continue;
            const FVector Root=Ground(D,Offset)-Up*3.;
            const bool bClear=Lots.Occupied(D+Start,Offset,.28) || FDrivJunctions::Blocks(D+Start,Offset,.28) ||
                (FDrivRoadFrame::InRockCut(D+Start,Side) && std::abs(Offset)>3.98);
            const double Height=14.+R()*27.;
            const FColor C=Mix(Paint(0x778534),Paint(0xc3b45d),R());
            for (int32 J=0; J<3; ++J)
            {
                const FVector Dir=Radial(2.09*J+S);
                const FVector Tip = Root+Dir*(Height*(.15+.38*R()))+Up*(Height*(.65+.5*R()));
                const FColor Blade=Shade(C,.88+.27*R());
                if (!bClear) Batch.Tri(Root-Dir*1.9,Root+Dir*1.9,Tip,Blade);
                if (J==0 && R()<.15)
                {
                    const FColor Petal=Paint(Flowers[Stream.RandRange(0,3)]);
                    for (int32 K=0; K<5; ++K)
                    {
                        const double T=Turn*K/5.;
                        if (!bClear) Batch.Tri(Tip,Tip+Radial(T-.48)*2.7+Up,Tip+Radial(T+.48)*2.7+Up,Petal);
                    }
                }
            }
        }
    }

    const int32 Rows=Path.Num()-1;
    const int32 ChipsPerRow=FMath::Clamp((MaxTriangles-Batch.PavedTriangles-Batch.Indices.Num()/3)/Rows,0,19);
    for (int32 I=0; I<Rows; ++I)
    {
        const FVector Forward=(Path[I+1]-Path[I]).GetSafeNormal();
        const FVector Transverse=FVector::CrossProduct(Up,Forward).GetSafeNormal();
        for (int32 J=0; J<ChipsPerRow; ++J)
        {
            const double D=I*2.+R()*2., Spread=R();
            const double Side=(R()<.5 ? -1. : 1.)*(3.34-3.30*Spread*Spread*Spread);
            const bool bLeaf=std::abs(Side)>2.38 && R()<.19;
            const double Size=bLeaf?5.1:(1.0+2.35*R());
            const double Angle=R()*Turn;
            const FVector X=(Forward*std::cos(Angle)+Transverse*std::sin(Angle))*Size;
            const FVector Y=(Transverse*std::cos(Angle)-Forward*std::sin(Angle))*(Size*.72);
            const FVector P=Ground(D,Side)+Up*.38;
            const FColor C=bLeaf?Mix(Paint(0x995024),Paint(0xe99e2e),R()):
                Mix(Paint(0x46494c),Paint(0x93918a),R());
            Batch.Tri(P-X-Y*.61,P+X-Y*.64,P+Y+Up*(Size*.105),C);
        }
    }
}
void FWorld::Pavement(UProceduralMeshComponent* Mesh) const
{
    constexpr int32 Half=FDrivRoadFrame::Half, Columns=Half*2+1;
    constexpr int32 Width=PavedHalf*2+1, Block=64;
    static_assert(FDrivRoadFrame::Profile[PavedHalf]==3.68,"Pavement must include gravel");
    const int32 End=LastPavedRow(), Count=(End+(End+Block-1)/Block)*Width;
    TArray<FVector> Points, Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FVector2D> UV, SurfaceParams;
    const TArray<FVector2D> Empty;
    TArray<FColor> Colours;
    TArray<int32> Indices;
    Points.Reserve(Count); Normals.Reserve(Count); Tangents.Reserve(Count);
    UV.Reserve(Count); SurfaceParams.Reserve(Count); Colours.Reserve(Count); Indices.Reserve(3*Batch.PavedTriangles);

    // Every 64 spans = 128 metres = exactly 25 tile repeats. Duplicate the
    // common row so texture coordinates stay small even at the summit.
    const double U0=(Start-2.*FDrivRoadFrame::Before)/5.12;
    for (int32 First=0; First<End; First+=Block)
    {
        const int32 Last=FMath::Min(First+Block,End);
        for (int32 I=First; I<=Last; ++I)
        {
            for (int32 J=-PavedHalf; J<=PavedHalf; ++J)
            {
                const int32 K=I*Columns+Half+J;
                const int32 V=Points.Add(Batch.Points[K]);
                const FVector N=Batch.Normals[K];
                const FVector Along=Batch.Points[K+Columns]-Batch.Points[I ? K-Columns : K];
                const FVector U=(Along-N*FVector::DotProduct(N,Along)).GetSafeNormal();
                const double Side=J<0 ? -FDrivRoadFrame::Profile[-J] : FDrivRoadFrame::Profile[J];
                Normals.Add(N);
                Tangents.Emplace(U,false);
                const double Station=Start+2.*(I-FDrivRoadFrame::Before);
                UV.Emplace(U0-std::floor(U0)+2.*(I-First)/5.12+.106*std::sin(.131*Station-.239*Side),
                           Side/5.12+.098*std::cos(Station*.167+Side*.277));
                // UV1.x controls normal-map coverage, UV1.y the local
                // roughness adjustment. All other mesh sections default to
                // zero for both. Vertex alpha still selects the terrain tint.
                FColor Tint=Batch.Colors[K];
                SurfaceParams.Emplace(1.,.82-double(Tint.A)/255.);
                Tint.A=255;
                Colours.Add(Tint);
                if (I==Last || J==PavedHalf) continue;
                Indices.Add(V); Indices.Add(V+Width+1); Indices.Add(V+Width);
                Indices.Add(V); Indices.Add(V+1); Indices.Add(V+Width+1);
            }
        }
    }
    for (int32 K=0; K<BranchPoints.Num(); ++K)
    {
        const FBranchPoint& Point=BranchPoints[K];
        const int32 V=Points.Add(Point.P);
        Normals.Add(Point.N);
        UV.Add(Point.UV);
        SurfaceParams.Emplace(1.,-.025);
        Colours.Add(Point.Tint);
        Tangents.Emplace((FVector::ForwardVector-Point.N*Point.N.X).GetSafeNormal(),false);
        if (K%3==2) { Indices.Add(V-2); Indices.Add(V); Indices.Add(V-1); }
    }
    Mesh->CreateMeshSection(1,Points,Indices,Normals,UV,SurfaceParams,Empty,Empty,Colours,Tangents,false);
}
#include "LyseScenery.inl"
#if __has_include("Misc/FileHelper.h")
#include "KopparenLandscape.inl"
#endif
} // namespace DrivScenery

void BuildLyseScenery(UProceduralMeshComponent* Mesh, const TArray<FVector>& Path, bool bGravel)
{
    DrivScenery::BuildLyse(Mesh,Path,bGravel);
}

#include "Velodrome.inl"

void BuildDrivScenery(UProceduralMeshComponent* Mesh, const TArray<FVector>& Path, double StartDistance,
                      FDrivLots& Lots,TArray<FTransform>& Stands,bool bGravel)
{
    if (!IsValid(Mesh) || !FMath::IsFinite(StartDistance) || !FDrivRoadFrame::IsUsable(Path)) return;
    DrivScenery::FWorld World(Path,StartDistance);
    World.bGravel=bGravel;
    UMaterialInterface* Ground=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
    World.Surface(Ground!=nullptr);
    DrivScenery::AddJunctions(World,Ground!=nullptr);
    World.Tower();
    DrivScenery::AddArena(World);
    World.SkiJump();
    DrivScenery::DrivHeritage(World);
    World.Village();
    Lots=World.Lots;
    DrivScenery::AddRoadside(World);
    World.Lake();
#if __has_include("Misc/FileHelper.h")
    if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/oslo-horizon.bin")) &&
       !FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("DrivData/oslo-horizon.bin")))
#endif
    {
        World.Hills();
        DrivScenery::DrivHillside(World);
    }
    DrivScenery::DrivOsloStreet(World);
    World.Details();
    // Reuse the actual verge triangles before the road frame goes out of scope.
    // Face the approach lane, including the bends beside the lake and bridge.
    for (const auto& Mark : FDrivCountdown::Markers)
    {
        const double S=Mark.Station-StartDistance;
        FVector Feet=World.Ground(S,Mark.Side);
        if(Mark.Side>0. && Mark.Station<3460.)
        {
            const double Kerb=Lots.Kerb(Mark.Station);
            Feet.Z+=FMath::Lerp(Kerb,11.,(Mark.Side-3.56)/(5.65-3.56));
        }
        const FVector View=World.Centre(S-12.)+World.Right(S-12.)*152.;
        Stands.Emplace(FDrivRoadFrame::Flat(Feet-View).Rotation(),Feet);
    }
    DrivScenery::FBatch& Batch=World.Batch;
    TArray<FVector2D> SurfaceUV;
    SurfaceUV.Reserve(Batch.Points.Num());
    for (int32 I=0; I<Batch.Points.Num(); ++I)
        SurfaceUV.Add(DrivLandscapeUV(Batch.Points[I],Batch.Colors[I]));
    for(int32 I=0; I<Batch.CutIndices.Num(); ++I)
        SurfaceUV[Batch.CutIndices[I]]=Batch.CutUV[I];
    const TArray<FProcMeshTangent> EmptyTangents;
    DrivLocalTextureOrigins(Batch.Points,Batch.Normals,Batch.Colors,Batch.Indices,SurfaceUV);
    Mesh->CreateMeshSection(0,Batch.Points,Batch.Indices,Batch.Normals,SurfaceUV,
                            Batch.Colors,EmptyTangents,false);
    if (Ground)
    {
        World.Pavement(Mesh);
        Mesh->SetMaterial(1,Ground);
    }
}
