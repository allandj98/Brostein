#include "DrivScenery.h"
#include "DrivRoadFrame.h"

#include "Math/RandomStream.h"
#include "ProceduralMeshComponent.h"
#include <cmath>

namespace DrivScenery
{
constexpr double Turn = 6.283185307179586;
constexpr int32 MaxTriangles = 599000;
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

    FBatch()
    {
        Points.Reserve(1220000);
        Normals.Reserve(1220000);
        Colors.Reserve(1220000);
        Indices.Reserve(3 * MaxTriangles);
    }

    bool Fits(int32 Triangles) const
    {
        return Indices.Num() + 3 * Triangles <= 3 * MaxTriangles;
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

struct FWorld
{
    const TArray<FVector>& Path;
    bool bGravel=false;
    const double Start;
    const double Length;
    FDrivRoadFrame Frame;
    FRandomStream Stream;
    FBatch Batch;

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
        const double Irregular = .95 + R()*.10;
        if (A <= RoadRadius && (S<=Length+12. || A<=2.43))
        {
            const double Tracks = std::abs(std::abs(A-1.68)-.75);
            const double Wear = 1. - Ease(Tracks/.53);
            const double Edge = Ease((A-2.79+.08*std::sin(D*.73))/.64);
            if(bGravel) return Shade(Mix(Paint(0x927b62),Paint(0xc8aa82),Warm),Irregular*(1.-.14*Wear));
            const FColor Tarmac = Mix(Paint(0x50565d),Paint(0x66686a),Warm*.53+Wear*.34);
            return Shade(Mix(Tarmac,Paint(0x746e61),Edge*.47),.49+.51*Irregular);
        }
        const double ShadeUnderTrees = .76 + .13*std::sin(D*.087+Side*.19) + .11*std::cos(D*.23);
        FColor Grass = Mix(Paint(0x58713e), Paint(0xc2a74c), Warm*.88);
        if (A > 18.) Grass = Mix(Grass, Paint(0x3c6144), Ease((A-18.)/45.));
        if (A < 4.) Grass = Mix(Grass, Paint(0x887d6a), .89);
        return Shade(Grass, (.66+.38*ShadeUnderTrees)*Irregular);
    }

    void Surface()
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
                Batch.Vertex(Frame.Grid(I,Side),Up,Soil(S,Side));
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
        const FColor White=Paint(0xece9d9), Yellow=Paint(0xe9bf45);
        const auto Line = [&](double S, double T, double A, double B, FColor C)
        {
            const FVector Lift=Up*1.18;
            Batch.Quad(Ground(S,A)+Lift,Ground(T,A)+Lift,Ground(T,B)+Lift,Ground(S,B)+Lift,C);
        };
        for (int32 I=-FDrivRoadFrame::Before; !bGravel && I<Path.Num()-1; ++I)
        {
            const double S=I*2., T=S+2.;
            if (S+Start<5300. && I%3==0) Line(S,T,-.058,.058,Yellow);
            Line(S,T,3.09,3.20,White);
            Line(S,T,-3.20,-3.09,White);
        }

        // Just past the finish the parking approach peels away to the left
        // while the narrower service road continues uphill toward the mast.
        const auto Branch=[&](double T,double Offset)
        {
            const double S=Length+52.*T;
            const double Side=-42.*T*T+Offset*std::sqrt(1.+2.61*T*T);
            return Ground(S,Side)+Up*3.4;
        };
        for (int32 I=0; I<52; ++I)
        {
            const double A=I/52., B=(I+1)/52.;
            const double Fade=Ease((A-.80)/.20);
            const FColor Paving=Mix(Paint(0x5c6061),Paint(0x626b41),Fade);
            for (int32 J=-1; J<1; ++J)
                Batch.Quad(Branch(A,3.35*J),Branch(B,3.35*J),
                           Branch(B,3.35*(J+1)),Branch(A,3.35*(J+1)),Paving);
            const FVector Lift=Up*1.2;
            Batch.Quad(Branch(A,-3.20)+Lift,Branch(B,-3.20)+Lift,
                       Branch(B,-3.09)+Lift,Branch(A,-3.09)+Lift,Mix(White,Paving,Fade));
        }
    }

    void Tower();
    void Village();
    void SkiJump();
    void Lake();
    void Hills();
    void Forest();
    void Details();
    void Conifer(const FVector& Base, double H, int32 Level);
    void Birch(const FVector& Base, double H, int32 Level);
    void Clump(const FVector& P, double Radius, double Height, FColor Color, int32 Sides);
};

#include "DrivArena.inl"
#include "DrivRoadside.inl"

void FWorld::Tower()
{
    // The 118 m landmark has a tapered concrete shaft, an overhanging seven-
    // level cylindrical head, a glazed gallery, dishes and a steel aerial.
    // The timing line is below the tower. Keep both visible in perspective.
    const double MastStation=Length+390.;
    const FVector Base = Path.Last()+FVector(39000.,-3500.,1800.);
    const FVector Along = ForwardAt(MastStation), Across = Right(MastStation);
    const auto Booth = [&](double X,double Y,double Z,const FVector& Size,FColor Colour)
    {
        Batch.Box(Base+Along*X+Across*Y+Up*Z,Size,Colour,Along);
    };
    const FColor Concrete = Paint(0xbdbdb4), Panel = Paint(0xddd9c9);
    const FColor Steel = Paint(0x89959b), Dark = Paint(0x36434b), White = Paint(0xeeeae0);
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
    Drum(41.6,43.5,4.05,8.9,Shade(Concrete,.73));
    for (int32 I=0; I<5; ++I)
    {
        const double Z = 43.5+I*4.96;
        Drum(Z,Z+4.96,8.95,8.95,Shade(Panel,.955+.009*I));
        Drum(Z,Z+.21,9.06,9.06,Steel);
    }
    for (int32 I=0; I<96; ++I)
    {
        const double T = Turn*I/96.;
        Batch.Pole(Point(43.5,8.97,T),Point(68.3,8.97,T),5.,5.,White,4);
    }
    Drum(68.3,69.2,9.1,9.22,Dark);
    Drum(69.2,70.6,9.24,9.2,Concrete);
    Drum(70.6,73.5,9.18,9.43,Paint(0x37607a));
    Drum(73.5,75.8,9.46,9.40,Panel);
    Drum(75.8,76.15,9.48,9.48,Dark);
    Drum(76.15,76.15,9.48,3.,Steel);
    for (int32 I=0; I<48; ++I)
    {
        const double T = Turn*I/48.;
        Batch.Pole(Point(70.6,9.21,T),Point(73.5,9.47,T),9.,9.,Concrete,4);
    }
    Drum(76.,87.,3.,2.04,Steel,24);
    Drum(86.8,87.25,8.16,8.16,Dark);
    Drum(86.8,86.8,2.04,8.16,Steel);
    Drum(87.25,87.25,8.16,1.,Steel);
    for (int32 I=0; I<10; ++I)
    {
        const double T = Turn*I/10., Z = I%2 ? 80.3 : 83.8;
        const FVector CentreDish = Point(Z,7.59,T), Tangent = Radial(T+Turn*.25);
        Batch.Pole(Point(76.,6.2,T),CentreDish,23.,14.,Steel);
        Batch.Pole(Point(76.,5.7,T),Point(86.9,5.7,T),15.,15.,Dark);
        const auto Rim = [&](double A)
        {
            return CentreDish + Radial(T)*47. + (Tangent*std::cos(A)+Up*std::sin(A))*187.;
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
    Batch.Pole(Point(107.),Point(117.5),56.,23.,Concrete,12,true);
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

void FWorld::Village()
{
    const uint32 Siding[] = {0x9f392c,0xe3d9bc,0xe2b56b,0x9a4736,0x758782,0xe8e6db,0x48555e};
    const FColor Trim=Paint(0xf2efdf), Slate=Paint(0x39434b), Glass=Paint(0x405666);
    const FColor Paving=Paint(0x928e80), Foundation=Paint(0xa29d92);
    for (int32 Side=-1; Side<=1; Side+=2)
    {
        for (double S=16.+R()*21.; S+Start<1990. && S<Length-25.; S+=37.+R()*39.)
        {
            if (!Batch.Fits(720)) return;
            const double Setback=16.+R()*5.4;
            if (!Frame.Fits(S,Side*Setback,9.)) continue;
            const FVector House=Ground(S,Side*Setback);
            const FVector Along=ForwardAt(S), Across=Right(S);
            const double W=490.+R()*155., Depth=380.+R()*110.;
            const bool bTall=R()<.64;
            const double Eaves=bTall?585.:334., Pitch=225.+R()*93.;
            const FColor Wall=Paint(Siding[Stream.RandRange(0,6)]), Roof=R()<.32 ? Paint(0x854639) : Slate;
            const auto P=[&](double X,double Y,double Z)
            {
                return House+Along*X+Across*(Y*Side)+Up*Z;
            };
            Batch.Box(P(0.,0.,-68.),FVector(2.*W+10.,2.*Depth+10.,264.),Foundation,Along);
            Batch.Box(P(0.,0.,(Eaves+54.)*.5),FVector(2.*W,2.*Depth,Eaves-54.),Wall,Along);
            // Pitched roof with contrasting fascias and an exposed masonry chimney.
            for (int32 J=-1; J<=1; J+=2)
            {
                const double X=W*J, Y=J*(Depth+55.);
                Batch.Tri(P(X,-Depth,Eaves),P(X,Depth,Eaves),P(X,0.,Eaves+Pitch),Wall);
                Batch.Quad(P(-W-59.,0.,Eaves+Pitch),P(W+59.,0.,Eaves+Pitch),
                           P(W+59.,Y,Eaves-29.),P(-W-59.,Y,Eaves-29.),Roof);
                Batch.Box(P(0.,Y,Eaves-34.),FVector(2.*W+126.,13.,24.),Trim,Along);
                Batch.Box(P(X,-Depth-3.,Eaves*.5),FVector(18.,13.,Eaves),Trim,Along);
                for (int32 K=-1; K<=1; K+=2)
                {
                    Batch.Pole(P(X+J*59.,0.,Eaves+Pitch),P(X+J*59.,K*(Depth+55.),Eaves-29.),
                               10.,10.,Trim,4);
                }
            }
            Batch.Box(P(W*.55,70.,Eaves+Pitch),FVector(74.,74.,230.),Paint(0x68453b),Along);
            Batch.Box(P(W*.55,70.,Eaves+Pitch+116.),FVector(88.,88.,18.),Slate,Along);
            for (int32 Floor=0; Floor<(bTall?2:1); ++Floor)
            {
                const double Z=181.+Floor*258.;
                for (int32 J=-2; J<=2; ++J)
                {
                    if (J==0 && Floor==0) continue;
                    const double X=J*W*.37;
                    Batch.Box(P(X,-Depth-6.,Z),FVector(128.,14.,154.),Trim,Along);
                    for (int32 K=-1; K<=1; K+=2)
                        Batch.Box(P(X+K*28.,-Depth-14.,Z),FVector(49.,4.,128.),Glass,Along);
                }
                // The end wall faces uphill riders.
                for (int32 K=-1; K<=1; K+=2)
                {
                    Batch.Box(P(-W-5.,K*Depth*.48,Z),FVector(12.,137.,157.),Trim,Along);
                    Batch.Box(P(-W-13.,K*Depth*.48,Z),FVector(5.,112.,130.),Glass,Along);
                }
            }
            Batch.Box(P(0.,-Depth-11.,137.),FVector(135.,32.,245.),Trim,Along);
            Batch.Box(P(0.,-Depth-32.,130.),FVector(112.,16.,226.),Paint(0x384d48),Along);
            Batch.Box(P(0.,-Depth-88.,263.),FVector(222.,190.,18.),Roof,Along);
            Batch.Box(P(0.,-Depth-73.,-9.),FVector(201.,178.,59.),Foundation,Along);
            if (R()>.27)
            {
                const double G=S+(W+325.)/100.;
                const double Offset=Setback-3.;
                if (!Frame.Fits(G,Side*Offset,4.5)) continue;
                const FVector Garage=Ground(G,Side*Offset);
                const FVector GarageAlong=ForwardAt(G), GarageAcross=Right(G);
                Batch.Box(Garage+Up*94.,FVector(490.,610.,390.),Wall,GarageAlong);
                Batch.Box(Garage+Up*292.,FVector(540.,650.,28.),Roof,GarageAlong);
                Batch.Box(Garage-GarageAcross*(Side*310.)+Up*120.,FVector(417.,12.,261.),Trim,GarageAlong);
                for (int32 J=1; J<6; ++J)
                    Batch.Box(Garage-GarageAcross*(Side*320.)+Up*(42.*J),FVector(394.,10.,4.),Foundation,GarageAlong);
                const auto Drive=[&](double X, double Frac)
                {
                    const double Y=3.4+(Offset-6.4)*Frac;
                    const FVector A=Ground(G+X,3.4*Side);
                    const FVector B=Garage+GarageAlong*(X*100.)-GarageAcross*(Side*300.);
                    FVector Q=A+(B-A)*Frac;
                    Q.Z=FMath::Max(Q.Z,Ground(G+X,Y*Side).Z)+3.;
                    return Q;
                };
                for (int32 J=0; J<5; ++J)
                    Batch.Quad(Drive(-2.,J*.2),Drive(2.,J*.2),Drive(2.,J*.2+.2),Drive(-2.,J*.2+.2),Paving);
            }
        }
    }
    // Steel lamps recede along the left-hand verge toward the ski arena.
    for (double S=7.; S+Start<SkiJumpDistance+150. && S<Length; S+=42.)
    {
        if (!Frame.Fits(S,-4.47,.15)) continue;
        const FVector P=Ground(S,-4.47), Head=P+Right(S)*148.+Up*684.;
        Batch.Pole(P-Up*35.,P+Up*656.,10.,6.,Slate,7);
        Batch.Pole(P+Up*656.,Head,4.,4.,Slate,5);
        Batch.Box(Head,FVector(47.,77.,13.),Slate,ForwardAt(S));
        Batch.Box(Head-Up*9.,FVector(39.,70.,9.),Paint(0xffebc1),ForwardAt(S));
    }
}

void FWorld::SkiJump()
{
    const double Here=SkiJumpDistance-Start;
    if (Here<0. || Here>Length) return;
    // Stay clear of all bends alongside the stadium. The in-run climbs in
    // the direction of travel, exposing the truss and the cantilever in profile.
    const FVector Top=Centre(Here)-Right(Here)*24000.;
    const FVector End=Centre(Here-210.)-Right(Here-210.)*13000.;
    const FVector Along=FDrivRoadFrame::Flat(Top-End);
    const FVector Across=FVector::CrossProduct(Up,Along);
    // P(94,0,...) is the top box, not the middle of the arena.
    const FVector Origin=Top-Along*9400.-Up*640.;
    const FColor White=Paint(0xe7e8e3), Silver=Paint(0xb9c3c8), FramePaint=Paint(0x707e8b);
    const FColor Dark=Paint(0x344352), Blue=Paint(0x38677a), Turf=Paint(0x589065);
    const auto P=[&](double X,double Y,double Z){return Origin+(Along*X+Across*Y+Up*Z)*100.;};
    const auto Height=[](double T){return 16.+66.*T*T*(1.51-.51*T);};
    const auto Span=[](double T){return 4.6+1.25*T+2.64*T*T*T;};
    const auto Ramp=[&](double T,double Side,double Lift)
    {
        return P(-29.+126.*T,Side*Span(T),Height(T)+Lift);
    };
    constexpr int32 Sections=35;
    for (int32 I=0; I<Sections; ++I)
    {
        const double T=double(I)/Sections, U=double(I+1)/Sections;
        Batch.Quad(Ramp(T,-1.,0.),Ramp(U,-1.,0.),Ramp(U,1.,0.),Ramp(T,1.,0.),White);
        Batch.Quad(Ramp(T,-1.,-4.2),Ramp(T,1.,-4.2),Ramp(U,1.,-4.2),Ramp(U,-1.,-4.2),Dark);
        for (int32 Side=-1; Side<=1; Side+=2)
        {
            Batch.Quad(Ramp(T,Side,-4.2),Ramp(U,Side,-4.2),Ramp(U,Side,2.2),Ramp(T,Side,2.2),Silver);
            Batch.Pole(Ramp(T,Side*1.013,-3.9),Ramp(U,Side*1.013,2.14),12.,12.,FramePaint,4);
            Batch.Pole(Ramp(U,Side*1.013,-3.9),Ramp(T,Side*1.013,2.14),11.,11.,White,4);
            Batch.Pole(Ramp(T,Side,2.3),Ramp(U,Side,2.3),18.,18.,White,5);
            Batch.Pole(Ramp(T,Side*.14,.11),Ramp(U,Side*.14,.11),10.,10.,Blue,4);
        }
    }
    for (int32 Side=-1; Side<=1; Side+=2)
    {
        // Broad sculptural V struts below the observation platform.
        Batch.Pole(P(47.,Side*4.2,-11.),Ramp(.91,Side*.73,-3.6),213.,132.,Silver,8);
        Batch.Pole(P(47.,Side*4.2,-11.),Ramp(.40,Side*.72,-3.6),187.,86.,FramePaint,8);
        Batch.Pole(P(-23.,Side*2.9,-16.),Ramp(.078,Side*.74,-3.6),123.,89.,Silver,7);
        for (int32 J=0; J<12; ++J)
        {
            const double L=12.+J*1.56;
            Batch.Box(P(-78.,Side*L,-1.8+.68*J),FVector(8600.,165.,880.),J%2?Silver:FramePaint,Along);
        }
        for (int32 J=0; J<3; ++J)
        {
            const FVector Pole=P(-113.+42.*J,Side*31.,0.);
            Batch.Pole(Pole-Up*570.,Pole+Up*2150.,37.,16.,FramePaint,6);
            Batch.Box(Pole+Up*2180.,FVector(451.,87.,181.),White,Along);
        }
    }
    Batch.Box(P(94.,0.,80.8),FVector(1480.,1860.,557.),Blue,Along);
    Batch.Box(P(94.,0.,84.),FVector(1640.,1960.,96.),White,Along);
    Batch.Box(P(94.,0.,77.7),FVector(1470.,1880.,92.),Dark,Along);
    for (int32 J=-4; J<=4; ++J)
        Batch.Box(P(94.+1.76*J,0.,81.),FVector(19.,1880.,575.),White,Along);
    Batch.Quad(P(-133.,-9.,.6),P(-29.,-4.,13.),P(-29.,4.,13.),P(-133.,9.,.6),Turf);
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

void FWorld::Hills()
{
    const FVector Mid = (Path[0]+Path.Last())*.5;
    const uint32 Palette[] = {0x355e55,0x507570,0x698a8b,0x8198a1};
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
            return FVector(Mid.X+D.X*Radius*100.,Mid.Y+D.Y*Radius*100.,Path.Last().Z+H*100.);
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

// Irregular nested rings serve as small crowns, mossy rocks and low bushes.
void FWorld::Clump(const FVector& P, double Radius, double Height, FColor Color, int32 Sides)
{
    const double Phase=Turn*R(), Aspect=.63+.37*R();
    const FVector Cap = P + FVector(.11*Radius,-.08*Radius,Height);
    const FVector Root = P - Up*(Height*.94);
    const auto Rim = [&](int32 I, bool bUpper)
    {
        const double T = Phase+I*Turn/Sides+(bUpper?.29:0.);
        const double W = Radius*(bUpper?.76:.98)*(1.+.14*std::sin(3.*T+Phase));
        return P+FVector(W*std::cos(T),W*std::sin(T)*Aspect,
            Height*((bUpper?.48:-.21)+.19*std::cos(2.*T+Phase)));
    };
    FVector L=Rim(0,false), H=Rim(0,true);
    for (int32 I=1; I<=Sides; ++I)
    {
        const FVector NextL=Rim(I,false), NextH=Rim(I,true);
        Batch.Tri(Cap,H,NextH,Shade(Color,1.01+.15*R()));
        Batch.Quad(L,NextL,NextH,H,Shade(Color,.84+.19*R()));
        Batch.Tri(Root,NextL,L,Shade(Color,.62));
        L=NextL;
        H=NextH;
    }
}

void FWorld::Conifer(const FVector& Base, double H, int32 Level)
{
    const uint32 Needles[] = {0x285846,0x31654d,0x35613f,0x244b40,0x3b6646};
    const FColor C = Paint(Needles[Stream.RandRange(0,4)], .91+.18*R());
    const int32 Tiers = Level==0 ? 6 : (Level==1 ? 4 : 2);
    const int32 Tips = Level==0 ? 10 : (Level==1 ? 7 : 5);
    const double Span=H*(.104+.076*R()), Phase=R()*Turn;
    const FVector Lean=Radial(Phase)*(.023*H);
    if (Level<2) Batch.Pole(Base-Up*44.,Base+Up*(.81*H)+Lean,H*.013,H*.004,Paint(0x624633),5);
    for (int32 Layer=0; Layer<Tiers; ++Layer)
    {
        const double F = double(Layer)/Tiers;
        const FVector CentreTier = Base + Up*(H*((Level==2?.01:.14)+.72*F)) + Lean*F;
        const double Width = Span*(1.-.76*F);
        const FVector Peak = Layer+1==Tiers ? Base+Up*H+Lean : CentreTier+Up*H*(Level==2?.54:.31);
        const auto Tip = [&](double T, bool bInset)
        {
            const double A = Phase+Layer*.77+T*Turn/Tips;
            const double K = bInset ? .57 : 1.+.14*std::sin(A*4.+Layer);
            return CentreTier + Radial(A)*(Width*K) + Up*(Width*(bInset?.37:.09*std::cos(A*6.)));
        };
        const FColor TierColor=Shade(C,.70+.41*F);
        for (int32 I=0; I<Tips; ++I)
        {
            const FVector A=Tip(I,false), B=Tip(I+1,false);
            if (Level==2) Batch.Tri(Peak,A,B,TierColor);
            else
            {
                const FVector Notch=Tip(I+.5,true);
                Batch.Tri(Peak,A,Notch,Shade(TierColor,.90+.24*R()));
                Batch.Tri(Peak,Notch,B,Shade(TierColor,.92+.20*R()));
                if (Level==0) Batch.Tri(A,B,Notch,Shade(TierColor,.70));
            }
        }
    }
}

void FWorld::Birch(const FVector& Base, double H, int32 Level)
{
    const uint32 Autumn[] = {0xe6b32f,0xd37720,0xc9491e,0xf3be3e,0xc65c1c,0xb7a636};
    const FColor Gold = Paint(Autumn[Stream.RandRange(0,5)],.89+.14*R());
    const FColor Bark = Paint(R()<.58 ? 0xd3cbb9 : 0x624434);
    const double A=R()*Turn;
    const FVector Lean=Radial(A)*(H*.052);
    const FVector Fork=Base+Up*(H*.41)+Lean*.48;
    Batch.Pole(Base-Up*44.,Fork,H*.015,H*.009,Bark,5);
    Batch.Pole(Fork,Base+Lean+Up*(H*.9),H*.009,H*.003,Shade(Bark,.73),4);
    const int32 Count=Level==0?6:3;
    for (int32 I=0; I<Count; ++I)
    {
        const double F=double(I)/Count;
        const FVector Direction=Radial(A+2.4*I);
        const FVector Distal=Base + Up*(H*(.50+.35*F)) + Lean +
            Direction*(H*(.115+.086*R())*(1.-.46*F));
        Batch.Pole(Fork,Distal,H*.006,H*.002,Shade(Bark,.57),3);
        Clump(Distal,H*(.135+.076*R()),H*(.16+.083*R()),Shade(Gold,.78+.28*F),Level==0?6:4);
    }
    Clump(Base+Up*(H*.88)+Lean,H*.16,H*.20,Gold,Level==0?6:4);
}

void FWorld::Forest()
{
    // Three distance bands use different silhouettes. Thin out the inside
    // of the last hairpins to frame the tower from below the summit.
    const double Spacing[] = {13.8,9.8,4.5};
    const double Inner[] = {7.,17.,41.}, Outer[] = {17.,41.,101.};
    for (int32 Level=0; Level<3; ++Level)
    {
        for (int32 Side=-1; Side<=1; Side+=2)
        {
            for (double S=-14.; S<Length+423.; S+=Spacing[Level])
            {
                if (!Batch.Fits(118000)) return;
                const double D=S+Spacing[Level]*R(), Remaining=Length-D;
                const double Offset=Side*(Inner[Level]+(Outer[Level]-Inner[Level])*R());
                if (Remaining<115. && std::abs(Offset)<24.) continue;
                if (Remaining<0. && Remaining>-82. && Side<0 && Offset>-55.) continue;
                if (D+Start<2000. && std::abs(Offset)<29. && (Level!=0 || R()<.69)) continue;
                if (FDrivRoadFrame::Clearing(D+Start,Offset)) continue;
                const double Clearing=Ease((410.-Remaining)/170.);
                if (Level==0 && R() < .73*Clearing) continue;
                const double Tints=.43+.15*std::sin(.033*D+Side);
                const bool bDeciduous = Level<2 && R()<Tints+.28*Clearing;
                const double H=(640.+R()*920.+Level*312.) * (bDeciduous?.81:1.)
                    * (1.-Clearing*(Level==0?.54:.27));
                const double Clearance=H*(bDeciduous?.0031:.0019);
                if (!Frame.Fits(D,Offset,Clearance)) continue;
                const FVector P=Ground(D,Offset)-Up*(Level==2?183.:29.);
                if (bDeciduous) Birch(P,H,Level);
                else Conifer(P,H,Level);
            }
        }
    }
}

void FWorld::Details()
{
    // Galvanized railing runs beside the steepest sections of the upper road.
    const FColor Rail=Paint(0x979c98);
    for (double S=2460.-Start; S<Length-120.; S+=4.)
    {
        if (S<0. || std::sin(S*.017)<.23 || std::abs(S+Start-4750.)<17.) continue;
        const FVector A=Ground(S,-3.96), B=Ground(S+4.,-3.96);
        Batch.Pole(A-Up*24.,A+Up*79.,7.,6.,Rail,4,true);
        Batch.Quad(A+Up*51.,A+Up*79.,B+Up*79.,B+Up*51.,Rail);
        Batch.Pole(A+Up*80.,B+Up*80.,3.8,3.8,Shade(Rail,1.09),3);
    }
    // Irregular rock gardens and low scrub make the road shoulder read at
    // riding height. Place the small details before filling the remaining
    // triangle budget with aggregate, so coverage is even along the full route.
    const uint32 Shrubs[] = {0x718438,0x486334,0x8b8738,0xb46524,0x536e3e};
    const uint32 Flowers[] = {0xffdb51,0xf4db9b,0xdbab46,0xa98393};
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
            const bool bRock=R()<.58;
            const double Radius=31.+130.*R();
            if (!Frame.Fits(D,Offset,Radius*.015)) continue;
            const FVector P=Ground(D,Offset);
            if (bRock)
            {
                const FColor Stone=Mix(Paint(0x575853),Paint(0x939486),R());
                Clump(P,Radius,Radius*(.45+.35*R()),Stone,8);
                Clump(P+FVector(Radius*.84,Radius*.19,0.),Radius*.54,Radius*.36,Shade(Stone,.87),6);
            }
            else
            {
                const FColor Color = Paint(Shrubs[Stream.RandRange(0,4)]);
                Clump(P,Radius,Radius*.77,Color,6);
                Clump(P-FVector(.69*Radius,0.,0.),Radius*.44,Radius*.55,Shade(Color,1.16),5);
            }
        }
        for (double S=0.; S<Length-82.; S+=.96)
        {
            if (!Batch.Fits(32000)) break;
            const double D=S+.92*R(), R1=R(), Offset=Side*(3.77+2.64*R1*R1);
            if ((Side>0 && D+Start<3460.) || !Frame.Fits(D,Offset,.30)) continue;
            const FVector Root=Ground(D,Offset)-Up*3.;
            const double Height=14.+R()*27.;
            const FColor C=Mix(Paint(0x778534),Paint(0xc3b45d),R());
            for (int32 J=0; J<3; ++J)
            {
                const FVector Dir=Radial(2.09*J+S);
                const FVector Tip = Root+Dir*(Height*(.15+.38*R()))+Up*(Height*(.65+.5*R()));
                Batch.Tri(Root-Dir*1.9,Root+Dir*1.9,Tip,Shade(C,.88+.27*R()));
                if (J==0 && R()<.15)
                {
                    const FColor Petal=Paint(Flowers[Stream.RandRange(0,3)]);
                    for (int32 K=0; K<5; ++K)
                    {
                        const double T=Turn*K/5.;
                        Batch.Tri(Tip,Tip+Radial(T-.48)*2.7+Up,Tip+Radial(T+.48)*2.7+Up,Petal);
                    }
                }
            }
        }
    }

    const int32 Rows=Path.Num()-1;
    const int32 ChipsPerRow=FMath::Clamp((MaxTriangles-Batch.Indices.Num()/3)/Rows,0,19);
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
} // namespace DrivScenery

void BuildDrivScenery(UProceduralMeshComponent* Mesh, const TArray<FVector>& Path, double StartDistance, bool bGravel)
{
    if (!IsValid(Mesh) || !FMath::IsFinite(StartDistance) || !FDrivRoadFrame::IsUsable(Path)) return;
    DrivScenery::FWorld World(Path,StartDistance);
    World.bGravel=bGravel;
    World.Surface();
    World.Tower();
    DrivScenery::AddArena(World);
    DrivScenery::AddRoadside(World);
    World.Village();
    World.SkiJump();
    World.Lake();
    World.Hills();
    World.Forest();
    World.Details();
    const DrivScenery::FBatch& Batch=World.Batch;
    TArray<FVector2D> SurfaceUV;
    SurfaceUV.Reserve(Batch.Points.Num());
    for (const FVector& P : Batch.Points)
        SurfaceUV.Emplace((P.X + P.Z*.41)/512.,(P.Y + P.Z*.68)/512.);
    const TArray<FProcMeshTangent> EmptyTangents;
    Mesh->CreateMeshSection(0,Batch.Points,Batch.Indices,Batch.Normals,SurfaceUV,
                            Batch.Colors,EmptyTangents,false);
}
