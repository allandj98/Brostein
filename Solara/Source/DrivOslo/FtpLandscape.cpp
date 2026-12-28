#include "FtpLandscape.h"
#include "FtpCourse.h"
#include "SolaraRoad.h"
#include <cmath>

// A single island, with the sea on the right all the way round. All samples
// use world coordinates so the two ends of the loop meet at the same beach.
namespace FtpLandscape
{
static double Ease(double X)
{
    X=FMath::Clamp(X,0.,1.);
    return X*X*(3.-2.*X);
}
static double Between(double A,double B,double T) { return A+(B-A)*T; }
static double Hash(int32 X,int32 Y)
{
    uint32 H=uint32(X)*0x9e3779b1u+uint32(Y)*0x85ebca77u;
    H=(H^(H>>16))*0x7feb352du;
    H=(H^(H>>15))*0x846ca68bu;
    return (H^(H>>16))*(2./4294967295.)-1.;
}
static double Noise(double X,double Y)
{
    const int32 I=FMath::FloorToInt32(X),J=FMath::FloorToInt32(Y);
    const double U=Ease(X-I),V=Ease(Y-J);
    return Between(Between(Hash(I,J),Hash(I+1,J),U),Between(Hash(I,J+1),Hash(I+1,J+1),U),V);
}
static uint8 Channel(double V) { return uint8(FMath::Clamp(V+.5,0.,255.)); }
static FColor Swatch(uint32 C) { return FColor(uint8(C>>16),uint8(C>>8),uint8(C)); }
static FColor Mix(FColor A,FColor B,double T)
{
    T=FMath::Clamp(T,0.,1.);
    return FColor(Channel(Between(A.R,B.R,T)),Channel(Between(A.G,B.G,T)),Channel(Between(A.B,B.B,T)));
}
static FColor Shade(FColor C,double Gain)
{
    return FColor(Channel(C.R*Gain),Channel(C.G*Gain),Channel(C.B*Gain));
}

// Ground colour changes with both altitude and aspect. Snow is held on
// the shelves and falls off the ribs of rock above them.
static FColor Soil(const FVector& P,const FVector& N,bool Close)
{
    const double X=P.X,Y=P.Y,Z=P.Z;
    const double S=Close ? 1. : .036;
    const double Grain=Noise(.32*S*X,.43*S*Y);
    const double Strata=Noise((Z*.83-X*.096+Y*.08)*S,(X*.13+Y*.091)*S);
    const double Broad=Noise(X*.0063+Y*.0017,Y*.0069);
    const double Patch=Noise(X*.068*S,Y*.055*S);
    const double Cover=Ease((Z-305.+Broad*33.+Patch*25.+Grain*6.)/80.);
    const double Exposure=Ease((.88-N.Z+.11*Patch+.086*Strata)*4.6);
    const FColor Pasture=Mix(Swatch(0x355037),Swatch(0xb1aa56),.56+.48*Broad+.32*Patch);
    const FColor Heath=Mix(Swatch(0x354943),Swatch(0x99875a),.53+.26*Patch+.30*Broad);
    const FColor Grass=Mix(Pasture,Heath,Ease((Z-70.)/180.));
    const FColor Schist=Mix(Swatch(0x35414f),Swatch(0xada39b),.41+.44*Strata+.22*Grain+.15*Broad);
    const FColor Sandstone=Mix(Swatch(0x826451),Swatch(0xd0af89),.52+.45*Strata+.18*Grain);
    const FColor Stone=Mix(Sandstone,Schist,Ease((Z-18.)/104.));
    const FColor Base=Mix(Grass,Stone,FMath::Max(Exposure,Ease((Z-192.+Patch*46.)/165.)));
    const FColor Ice=Mix(Swatch(0xa5bed9),Swatch(0xf5f9ff),.63+.19*Grain+.17*Strata+.26*N.Y-.17*N.X);
    const double Retention=Close ? Ease((N.Z-.41+.11*Patch+.11*Strata)*2.64)
        : Ease((N.Z-.69+.12*Patch+.11*Strata+.07*N.Y)*4.05);
    return Mix(Shade(Base,.97+.12*Grain+.068*Patch),Ice,Cover*Retention);
}
static double BeachWidth(const FVector& Road)
{
    return 26.+3.5*Noise(Road.X*.014,Road.Y*.014)+1.7*Noise(Road.X*.08,Road.Y*.08);
}

// The asphalt mesh ends exactly 95 mm below road centre. A flat strip
// supports the rails and gate feet. The plough pushes a lip of uneven snow
// against it, ahead of the deeper drifts at the tree line.
static double BankZ(const FVector& Road,const FVector& R,double L)
{
    const double D=std::abs(L)-4.5;
    const double Verge=Road.Z-.095;
    if(D<=0.) return Verge;
    const double X=Road.X+R.X*L,Y=Road.Y+R.Y*L;
    const double Rough=Noise(X*.32,Y*.32);
    const double Patch=Noise(X*.058,Y*.052);
    const double Spur=Noise(X*.0088,Y*.0102);
    const double Hill=Ease((Road.Z-46.)/181.);
    const double Snow=Ease((Road.Z-305.+13.*Patch)/80.);
    const double Lip=Ease(D/.82)*(1.-Ease((D-1.)/1.58));
    const double Drift=Snow*(Lip*(.38+.14*Rough+.14*Patch)+Ease(D/2.)*(.12+.09*Rough));
    const double Slope=FMath::Max(0.,D-2.5);
    const double Dirt=Ease(D/3.)*(.058*Rough+.16*Patch+.18*Spur);
    if(L>0.)
    {
        const double Drop=Slope*Ease(Slope/11.)*(.16+.46*Hill+.095*Spur+.075*Patch);
        const double Cliff=Verge+Drift+Dirt-Drop;
        if(Road.Z>=31.) return Cliff;
        const double ToSea=BeachWidth(Road)-L;
        const double Strand=ToSea*.128+(.15*Patch+.09*Rough)*Ease(ToSea/3.);
        const double Cove=Between(Verge+Dirt,Strand,Ease(Slope/14.));
        const double Crest=Between(Cove,Cliff,Ease((Road.Z-9.)/22.));
        return FMath::Max(.025,Crest);
    }
    const double Wall=Ease(.52+1.2*Spur+.42*Patch);
    const double Rise=Slope*Ease(Slope/14.)*(.08+.15*Patch+.18*Spur+Hill*(.23+.70*Wall+.065*Rough));
    const double Steps=Ease((Slope-5.)/6.)*Hill*Wall*(.68*Patch+.26*Rough);
    return Verge+Drift+Dirt+Rise+Steps;
}

static FColor BankColour(const FVector& P,const FVector& N,const FVector& Road,double L)
{
    const double Grain=Noise(P.X*.44,P.Y*.37);
    if(L>0. && Road.Z<31.)
    {
        const double ToSea=BeachWidth(Road)-L;
        if(P.Z<.04)
        {
            const double Swell=Noise(P.X*.086,P.Y*.112);
            const double Crest=1.-Ease(std::abs(ToSea+4.+Swell*1.9)*.61);
            const double Foam=FMath::Max(1.-Ease(-ToSea*.5),Crest*(.38+.32*Grain));
            const FColor Wave=Mix(Swatch(0x82dfca),Swatch(0x179eb0),Ease(-ToSea/15.));
            return Mix(Shade(Wave,1.+.087*Grain),Swatch(0xf5fffc),Foam);
        }
        const FColor Sand=Mix(Swatch(0xba9068),Swatch(0xf1d39b),Ease(ToSea*.29));
        return Mix(Soil(P,N,true),Shade(Sand,.97+.07*Grain),Ease((L-8.)*.13)*Ease((18.-Road.Z)/9.));
    }
    const double Snow=Ease((Road.Z-305.+Grain*15.)/80.);
    const FColor Edge=Mix(Swatch(0x9a886c),Swatch(0xd6e4ee),Snow);
    const FColor Natural=Soil(P,N,true);
    return Mix(Shade(Edge,.97+.07*Grain),Natural,Ease((std::abs(L)-4.5)/1.6));
}
constexpr double Columns[]={4.5,4.78,5.08,5.37,5.71,6.18,6.72,7.42,8.2,9.1,10.3,11.6,
    13.,14.7,16.5,18.3,20.,21.5,22.8,24.,25.2,26.4,27.6,28.8,30.,31.4,33.,35.,38.,42.};
constexpr int32 Width=UE_ARRAY_COUNT(Columns);

static void Bank(FSolaraMesh& M,const TArray<FVector>& Path,int32 First,int32 Last,int32 Side)
{
    // Evaluate one extra row at each end to keep the normals continuous.
    TArray<FVector> Grid;
    Grid.Reserve((Last-First+3)*Width);
    for(int32 Row=First-1;Row<=Last+1;++Row)
    {
        const int32 I=FMath::Clamp(Row,0,Path.Num()-1);
        const FVector P=Path[I]*.01,R=SolaraRoad::RightAt(Path,I);
        for(double D:Columns)
        {
            FVector B=P+R*(D*Side);
            B.Z=BankZ(P,R,D*Side);
            Grid.Add(B);
        }
    }
    constexpr int32 Stride=Width+1;
    for(int32 I=First;I<=Last;++I)
    {
        const FVector Road=Path[I]*.01;
        for(int32 J=0;J<=Width;++J)
        {
            const int32 Col=FMath::Min(J,Width-1);
            const int32 K=(I-First+1)*Width+Col;
            FVector P=Grid[K];
            const FVector Along=Grid[K+Width]-Grid[K-Width];
            const FVector Out=Grid[K+(Col<Width-1)]-Grid[K-(Col>0)];
            const FVector N=FVector::CrossProduct(Along,Out*double(Side)).GetSafeNormal();
            FColor C=BankColour(P,N,Road,Side*Columns[Col]);
            // Skirt intersects the lower resolution landscape below the verge.
            if(J==Width) { P.Z-=72.; C=Shade(C,.64); }
            const int32 V=M.Vertex(P,C,N);
            if(I==First || !J) continue;
            const int32 A=V-Stride-1,B=V-1,D=V-Stride;
            M.Face(A,Side>0 ? B : D,V);
            M.Face(A,V,Side>0 ? D : B);
        }
    }
}

// Tilted stone plates with independent faces, pale mineral veins and a
// snow shelf on top. Embed the lower points rather than floating a prop
// on top of an interpolated verge.
static void Plate(FSolaraMesh& M,const FVector& P,const FVector& F,const FVector& R,
    double W,double H,int32 Seed)
{
    const FVector Z=FVector::UpVector;
    const FVector Fault=F*(W*.31)+R*(W*.24*Hash(Seed,15));
    const FColor Dark=P.Z<90. ? Swatch(0x785941) : Swatch(0x404958);
    const FColor Light=P.Z<90. ? Swatch(0xcda77c) : Swatch(0x9da0a2);
    const FColor Rock=Mix(Dark,Light,.38+.29*Hash(Seed,12));
    const double Snow=Ease((P.Z-296.+36.*Hash(Seed,14))/83.);
    const FColor Top=Mix(Shade(Rock,1.29),Swatch(0xe9f3fe),Snow);
    constexpr int32 Sides=6;
    FVector Foot[Sides],Mid[Sides],Tip[Sides];
    for(int32 K=0;K<Sides;++K)
    {
        const double A=K*(2.*UE_PI/Sides)+.3*Hash(Seed,19);
        const FVector Radial=(F*std::cos(A)+R*(.47*std::sin(A)))*(W*(1.+.24*Hash(Seed,K+21)));
        const double Crown=H*(.85+.16*Hash(Seed,31+K)+.14*std::cos(A));
        Foot[K]=P+Radial-Z*(W+.5*H);
        Tip[K]=P+Radial*(.64+.21*Hash(Seed,K+41))+Fault+Z*Crown;
        Mid[K]=P+Radial+Fault*.54+Z*(Crown*.62);
    }
    for(int32 K=0;K<Sides;++K)
    {
        const int32 J=(K+1)%Sides;
        const FColor Side=Shade(Rock,1.+.22*Hash(Seed,K+51));
        const FVector A=Mid[K]+(Tip[K]-Mid[K])*.13,B=Mid[J]+(Tip[J]-Mid[J])*.13;
        const FColor Vein=Mix(Shade(Side,1.31),Top,.28);
        M.Quad(Foot[K],Foot[J],Mid[J],Mid[K],Shade(Side,.79));
        M.Quad(Mid[K],Mid[J],B,A,Vein);
        M.Quad(A,B,Tip[J],Tip[K],Side);
        M.Tri(Tip[K],Tip[J],P+Fault+Z*(H*1.08),Top);
    }
}

static void VergeDetails(FSolaraMesh& M,const TArray<FVector>& Path,int32 First,int32 Last)
{
    const FVector Z=FVector::UpVector;
    for(int32 I=First;I<Last;++I)
    {
        const FVector Road=Path[I]*.01,R=SolaraRoad::RightAt(Path,I),F=FVector::CrossProduct(R,Z);
        const int32 Seed=FMath::FloorToInt32(Road.X*11.)+FMath::FloorToInt32(Road.Y*13.)*137;
        const double Patch=Noise(.027*Road.X,.024*Road.Y);
        const double Broad=Noise(.005*Road.X,.005*Road.Y);
        const auto Ground=[&](double L)
        {
            FVector P=Road+R*L;
            P.Z=BankZ(Road,R,L);
            return P;
        };
        const double S=I*2.-128.;
        const bool Village=std::abs(S-FtpHill::Summit)<45. || std::abs(S-FtpHill::Summit+1040.)<29.
            || std::abs(S-FtpHill::HillStart-2340.)<29. || std::abs(S-FtpHill::Summit-2520.)<29.;
        if(!Village && I%3==0 && Road.Z>108. && Patch+.26*Hash(Seed,72)>-.16)
        {
            const double W=3.1+1.45*Hash(Seed,73);
            const double H=W*(1.37+.76*Broad+.45*Hash(Seed,74));
            const double L=-15.+4.*Hash(Seed,75);
            Plate(M,Ground(L),F,R,W,H,Seed);
            Plate(M,Ground(L+2.)+F*(.72*W)-Z*.36,F,R,.56*W,.66*H,Seed+2);
        }
        if(I%5==0 && Road.Z<13. && Patch+.5*Broad>.35)
        {
            Plate(M,Ground(24.+6.*Hash(Seed,78)),F,R,3.4+Hash(Seed,77),2.1+Hash(Seed,76),Seed);
        }
        for(int32 Side:{-1,1})
        {
            const int32 Key=Seed+Side*127;
            if(Hash(Key,80)+Patch*.62>.73)
                Plate(M,Ground(Side*(6.5+Hash(Key,81))),F,R,.31+.22*Hash(Key,82),.22+.13*Hash(Key,83),Key);
            if(Road.Z>338.+28.*Patch || Patch+.57*Hash(Key,84)<-.36) continue;
            const FVector Base=Ground(Side*(6.92+1.81*Hash(Key,85)))-Z*.084;
            const FColor Leaf=Mix(Swatch(0x5f793b),Swatch(0xcead63),.51+.42*Broad+.23*Hash(Key,86));
            for(int32 K=0;K<10;++K)
            {
                const double A=Hash(Key,90+K),B=Hash(Key,110+K);
                const FVector Root=Base+F*(.52*A)+R*(.36*B);
                const FVector Offset=(F*(B+.26)-R*A)*.036;
                const FVector Tip=Root+Z*(.36+.18*Hash(Key,130+K))+R*(B*.23)+F*(A*.17);
                const FColor Bud=(K%4==0 && Patch>.29) ? Swatch(0xd1b0df) : Shade(Leaf,1.27);
                // Keep the skylit front of every blade towards the rider.
                const int32 Id=M.Vertex(Root-Offset,Shade(Leaf,.81));
                M.Vertex(Root+Offset,Shade(Leaf,.96));
                M.Vertex(Tip,Bud);
                if(FVector::DotProduct(Offset,R)<0.) M.Face(Id,Id+1,Id+2);
                else M.Face(Id,Id+2,Id+1);
            }
        }
    }
}

// A small bounding hierarchy over the road lets the larger landscape follow
// every inlet and headland, with a clearance for the full cell diagonal.
struct FCoastline
{
    struct FNode
    {
        FVector Min,Max;
        int32 Start,End,A,B;
    };
    const TArray<FVector>& Path;
    TArray<FNode> Nodes;
    explicit FCoastline(const TArray<FVector>& Source) : Path(Source)
    {
        Nodes.Reserve(Path.Num()/2+1);
        Split(0,Path.Num()-1);
    }
    int32 Split(int32 Start,int32 End)
    {
        const int32 K=Nodes.AddUninitialized();
        const FVector P=Path[Start]*.01,Q=Path[End]*.01;
        FNode N{P.ComponentMin(Q),P.ComponentMax(Q),Start,End,-1,-1};
        if(End-Start>8)
        {
            const int32 Mid=(Start+End)/2;
            N.A=Split(Start,Mid);
            N.B=Split(Mid,End);
            N.Min=Nodes[N.A].Min.ComponentMin(Nodes[N.B].Min);
            N.Max=Nodes[N.A].Max.ComponentMax(Nodes[N.B].Max);
        }
        Nodes[K]=N;
        return K;
    }
    double LowerBound(int32 K,double X,double Y) const
    {
        const FNode& N=Nodes[K];
        return FMath::Square(FMath::Clamp(X,N.Min.X,N.Max.X)-X)+FMath::Square(FMath::Clamp(Y,N.Min.Y,N.Max.Y)-Y);
    }
    void Find(int32 K,double X,double Y,double& Nearest,double& Height,double& Sign) const
    {
        const FNode& N=Nodes[K];
        if(N.A<0)
        {
            const FVector A=Path[N.Start]*.01,D=Path[N.End]*.01-A;
            const double U=FMath::Clamp(((X-A.X)*D.X+(Y-A.Y)*D.Y)/FMath::Max(.01,D.SizeSquared2D()),0.,1.);
            const FVector Q=A+D*U;
            const double DD=FMath::Square(X-Q.X)+FMath::Square(Y-Q.Y);
            if(DD<Nearest)
            {
                Nearest=DD; Height=Q.Z;
                Sign=(X-Q.X)*D.Y-(Y-Q.Y)*D.X>=0. ? 1. : -1.;
            }
            return;
        }
        const double A=LowerBound(N.A,X,Y),B=LowerBound(N.B,X,Y);
        if(FMath::Min(A,B)<Nearest) Find(A<B ? N.A:N.B,X,Y,Nearest,Height,Sign);
        if(FMath::Max(A,B)<Nearest) Find(A<B ? N.B:N.A,X,Y,Nearest,Height,Sign);
    }
};

// Inclined folds, ravines and broken ridgelines are sampled at every level
// of detail in the same metre space, including on the surrounding islands.
static double Uplift(double X,double Y)
{
    const double U=X+210.*Noise(.0013*X,.00083*Y);
    const double V=Y+162.*Noise(.00094*X+14.,.00103*Y);
    const double Crest=std::abs(Noise(.00112*U+.00045*V,.00059*V-.00033*U));
    const double Gully=std::abs(Noise(.00175*U-.00081*V,.00206*V+.00109*U));
    const double Spur=std::abs(Noise(.00431*U+.0024*V,.00457*V));
    const double Chip=Noise(.012*U,.0128*V);
    const double Fault=std::abs(Noise(.0036*X-.0077*Y,.0023*X+.0021*Y));
    return 1.05-.56*Crest-.29*Gully-.15*Spur+.058*Chip-.16*Fault;
}
static double Offshore(double X,double Y,double D)
{
    if(D<405.) return 0.;
    // The west face of the neighbouring massif is visible straight across
    // the sound on the approach to the timed summit.
    const auto Cone=[&](double CX,double CY,double A,double B,double H)
    {
        const double U=(X-CX)/A,V=(Y-CY)/B;
        return H*(1.-std::sqrt(U*U+V*V));
    };
    const double West=FMath::Max(FMath::Max(Cone(-5380.,-4520.,1930.,1260.,1510.),
        Cone(-7020.,-5370.,1810.,2100.,1370.)),FMath::Max(Cone(-5160.,-5320.,920.,760.,1270.),
        Cone(-4860.,-4190.,1260.,810.,1130.)));
    const double East=FMath::Max(Cone(6230.,-4760.,1580.,2840.,975.),
        Cone(6820.,4460.,2210.,1080.,442.));
    const double North=Cone(1100.,-7960.,3720.,1450.,805.);
    const double Peak=FMath::Max(West,FMath::Max(East,North));
    const double Stack=Noise(X*.00164,Y*.00124)+.47*Noise(X*.00057,Y*.0008);
    const double Reef=248.*(Stack-.67)+52.*Noise(X*.0053,Y*.0048);
    const double Island=Peak< -460. ? Reef : FMath::Max(Reef,Peak+980.*(Uplift(X,Y)-.73));
    return FMath::Max(0.,Island)*Ease((D-405.)/361.)*(1.-Ease((D-5400.)/2700.));
}

static double Relief(const FCoastline& Coast,double X,double Y,double Grid,double& Dist)
{
    double Height=8.,Side=-1.,DD=1.e24;
    Coast.Find(0,X,Y,DD,Height,Side);
    const double D=std::sqrt(DD);
    Dist=D*Side;
    const double Safe=Height-1.4-.23*Grid;
    const double Free=FMath::Max(0.,D-1.42*Grid-5.);
    const double Spur=Noise(X*.0034,Y*.0048);
    const double Grain=Noise(X*.018,Y*.016);
    if(Side<0.)
    {
        const double Island=Offshore(X,Y,D);
        const double Slope=.22+.36*Ease((Height-32.)/220.)+.14*Spur+.079*Grain;
        const double Bluff=Safe-Slope*FMath::Max(0.,D-8.)-9.*Ease((D-30.)/57.);
        return FMath::Max(Island,Bluff*(1.-Ease((D-480.)/480.)));
    }
    const double Hill=Ease((Height-45.)/230.);
    const double Bank=.14+.29*Hill+.16*Spur+.12*Grain;
    const double Shelf=Safe+Free*Bank;
    const double Crest=Uplift(X,Y);
    const double Rise=Ease((D-140.)/1670.);
    const double High=1220.+470.*Noise(X*.00059,Y*.00039)+380.*Ease((1400.-Y)/2400.);
    const double Range=High*Crest+235.*Spur+31.*Grain;
    const double Peak=Between(Shelf,Range,Rise);
    return FMath::Max(.3,FMath::Clamp(Peak,Safe-Free*.24,Safe+Free*1.15));
}
static FColor VistaColour(const FVector& P,const FVector& N,double D)
{
    if(P.Z<=.01)
    {
        const double X=P.X,Y=P.Y;
        const double Reef=Noise(X*.0051,Y*.0044);
        const double Glint=Noise(X*.031,Y*.016);
        const FColor Blue=Mix(Swatch(0x0b466b),Swatch(0x1f7595),.51+.26*Reef+.14*Glint);
        const double Shallow=Ease((182.+D+42.*Reef)/150.);
        return Mix(Blue,Swatch(0x1ba4ae),Shallow);
    }
    const FColor Natural=Soil(P,N,false);
    const double Field=Noise(P.X*.0043,P.Y*.0049);
    const double Pines=Ease(.46+1.7*Field)*Ease((310.-P.Z)/125.)*Ease((N.Z-.71)/.17);
    const FColor Forest=Mix(Swatch(0x203c37),Swatch(0x667841),.39+.38*Noise(.019*P.X,.021*P.Y));
    return Mix(Natural,Forest,Pines*.84);
}

// Only the middle distance uses these low-poly pines. Taller serrated crowns
// in clumps break up the edge of the forest beyond the detailed trees.
static void Pines(FSolaraMesh& M,const FVector& A,const FVector& B,const FVector& C,const FVector& D,
    double Offset,int32& Budget)
{
    if(Budget<=0 || Offset<57. || Offset>496. || A.Z<4. || A.Z>328. || std::abs(A.Z-C.Z)>11.) return;
    const int32 X=FMath::FloorToInt32(A.X),Y=FMath::FloorToInt32(A.Y);
    const double Group=Noise(.0043*A.X,.0049*A.Y)+.4*Hash(X,Y);
    if(Group<.46) return;
    const FVector Z=FVector::UpVector;
    for(int32 K=0;K<(Group>.69 ? 4:2) && Budget>0;++K)
    {
        const double U=.5+.48*Hash(X+K*2,Y-1),V=.5+.48*Hash(Y+4,X-K*3);
        const FVector P=U>V ? A*(1.-U)+B*(U-V)+C*V : A*(1.-V)+D*(V-U)+C*U;
        const double H=(10.6+4.5*Hash(X+K,Y-5))*(1.-.57*Ease((P.Z-206.)/129.));
        const double W=H*(.23+.054*Hash(X+K,Y-8));
        const FColor Colour=Mix(Swatch(0x19362f),Swatch(0x647443),.38+.32*Hash(X+K,Y+9));
        const FColor Tip=Mix(Shade(Colour,1.42),Swatch(0xe2ecf4),Ease((P.Z-300.)/35.));
        for(int32 T=0;T<2;++T)
        {
            const int32 Top=M.Vertex(P+Z*(H*(.72+.28*T)),Tip);
            for(int32 J=0;J<6;++J)
            {
                const double Angle=UE_PI*J/3.+.45*T+U;
                const FVector Radial(std::cos(Angle),std::sin(Angle),0.);
                const double Jag=Hash(X+K*6+J,Y+11);
                const FVector Root=P-Z*(T ? -.31*H : 1.3)+Z*(Jag*.092*H);
                M.Vertex(Root+Radial*(W*(1.-.27*T+.18*Jag)),Shade(Colour,.81+.25*Jag),
                    (Radial+Z*.42).GetSafeNormal());
            }
            for(int32 J=0;J<6;++J) M.Face(Top,Top+1+J,Top+1+(J+1)%6);
        }
        --Budget;
    }
}

// Break a shelf along its bedding plane. Bright lee edges alternate with
// dark facets of schist on cliffs too steep to retain a continuous snowpack.
static void ShelfFace(FSolaraMesh& M,const TArray<FVector>& Points,
    int32 Base,int32 A,int32 B,int32 C,double Cell,int32& Budget)
{
    const FVector P=Points[A],Q=Points[B],R=Points[C];
    const FVector Normal=FVector::CrossProduct(Q-P,R-P).GetSafeNormal();
    if(Budget<=0 || P.Z<246. || Normal.Z>.88)
    {
        M.Face(Base+A,Base+B,Base+C);
        return;
    }
    --Budget;
    const FVector Mid=(P+Q+R)/3.;
    const double Vein=Noise(Mid.Z*.012+Mid.Y*.003,Mid.X*.008);
    const double Cut=Hash(FMath::FloorToInt32(Mid.X),FMath::FloorToInt32(Mid.Y));
    const FVector Rib=Mid+(Q-P)*(.14*Vein)+(R-P)*(.11*Cut)+FVector::UpVector*(Cell*(.10*Cut+.09*Vein));
    const FColor Rock=Mix(Swatch(0x293347),Swatch(0x968d82),.46+.34*Vein+.26*Cut);
    auto Panel=[&](int32 I,int32 J,double Bright)
    {
        const FVector N=FVector::CrossProduct(Points[J]-Points[I],Rib-Points[I]).GetSafeNormal();
        const double Snow=Ease((N.Z-.54+.073*N.Y+.10*Vein+.06*Cut)*4.8);
        const FColor Centre=Mix(Shade(Rock,Bright),Swatch(0xe4effc),Snow);
        const int32 K=M.Vertex(Points[I],Mix(M.Colours[Base+I],Centre,.38),N);
        M.Vertex(Points[J],Mix(M.Colours[Base+J],Centre,.27),N);
        M.Vertex(Rib,Centre,N);
        M.Face(K,K+1,K+2);
    };
    Panel(A,B,1.17); Panel(B,C,.70); Panel(C,A,1.);
}

static void Whitecaps(FSolaraMesh& M,const FVector& P,double Offset)
{
    if(P.Z>.01 || Offset> -51. || Offset< -856.) return;
    const int32 X=int32(P.X),Y=int32(P.Y);
    const double Scatter=Hash(X,Y);
    if(Scatter<.51) return;
    const double Angle=.42+.39*Hash(Y+12,X);
    const FVector Along(std::cos(Angle),std::sin(Angle),0.);
    const FVector Across=FVector::CrossProduct(FVector::UpVector,Along);
    const FVector Mid=P+FVector(5.+4.*Hash(X-19,Y),5.+4.*Hash(X,Y+8),.072);
    const double Length=2.5+1.69*Hash(Y+17,X);
    const FColor Light=Mix(Swatch(0x509faf),Swatch(0xd8faf7),Ease((Scatter-.61)/.38));
    for(int32 I=0;I<3;++I)
    {
        const FVector Root=Mid+Across*(I*.88)+Along*(1.3*Hash(X,Y+I));
        const FVector End=Along*(Length*(1.-I*.25));
        const FVector Crest=Across*(.125+.09*Hash(Y-1,X+I));
        M.Quad(Root-End,Root-Crest,Root+End,Root+Crest,Shade(Light,1.-I*.12));
    }
}

// The three nested grids cover 1, 5 and 20 km from the tile. Shared sample
// locations stay fixed when the camera streams a new section. Snap each
// fine boundary to its coarser neighbour's chord to hide resolution seams.
static void Shell(FSolaraMesh& M,const FCoastline& Coast,double CX,double CY,int32 Level)
{
    constexpr int32 Size=208,Stride=Size+1;
    const int32 Hole=Level ? Size/8 : 0;
    const double Cell=double(12<<(Level*2));
    TArray<FVector> Points;
    TArray<double> Offsets;
    Points.Reserve(Stride*Stride);
    Offsets.Reserve(Stride*Stride);
    for(int32 J=0;J<=Size;++J)
    {
        for(int32 I=0;I<=Size;++I)
        {
            const double X=CX+Cell*(I-Size/2),Y=CY+Cell*(J-Size/2);
            const bool Inner=std::abs(I-Size/2)<Hole-1 && std::abs(J-Size/2)<Hole-1;
            const bool Edge=Level<2 && (!I || !J || I==Size || J==Size);
            double Offset=0.;
            const double H=Inner ? 0. : Relief(Coast,X,Y,Edge ? 4.*Cell:Cell,Offset);
            Points.Emplace(X,Y,H);
            Offsets.Add(Offset);
        }
    }
    if(Level<2)
    {
        for(int32 I=0;I<Size;I+=4)
        {
            for(int32 J=1;J<4;++J)
            {
                for(int32 Side:{0,Size})
                {
                    const int32 A=I+Side*Stride,B=I*Stride+Side;
                    Points[A+J].Z=Between(Points[A].Z,Points[A+4].Z,.25*J);
                    Points[B+J*Stride].Z=Between(Points[B].Z,Points[B+4*Stride].Z,.25*J);
                }
            }
        }
    }
    const int32 Base=M.Positions.Num();
    for(int32 J=0;J<=Size;++J)
    {
        for(int32 I=0;I<=Size;++I)
        {
            const int32 V=J*Stride+I;
            const FVector DX=Points[V+(I<Size)]-Points[V-(I>0)];
            const FVector DY=Points[V+(J<Size ? Stride:0)]-Points[V-(J>0 ? Stride:0)];
            const FVector N=FVector::CrossProduct(DX,DY).GetSafeNormal();
            M.Vertex(Points[V],VistaColour(Points[V],N,Offsets[V]),N);
        }
    }
    int32 Trees=1400,Facets=Level==1 ? 4200:2000;
    for(int32 J=0;J<Size;++J)
    {
        for(int32 I=0;I<Size;++I)
        {
            if(I>=Size/2-Hole && I<Size/2+Hole && J>=Size/2-Hole && J<Size/2+Hole) continue;
            const int32 A=J*Stride+I,B=A+1,C=B+Stride,D=A+Stride;
            const bool Flip=Level && std::abs(Points[A].Z-Points[C].Z)>std::abs(Points[B].Z-Points[D].Z);
            if(Points[A].Z>246. && Facets>0)
            {
                ShelfFace(M,Points,Base,A,B,Flip ? D:C,Cell,Facets);
                ShelfFace(M,Points,Base,Flip ? B:A,C,D,Cell,Facets);
            }
            else if(Flip)
            {
                M.Face(Base+A,Base+B,Base+D); M.Face(Base+B,Base+C,Base+D);
            }
            else
            {
                M.Face(Base+A,Base+B,Base+C); M.Face(Base+A,Base+C,Base+D);
            }
            if(!Level)
            {
                Pines(M,Points[A],Points[B],Points[C],Points[D],Offsets[A],Trees);
                Whitecaps(M,Points[A],Offsets[A]);
            }
        }
    }
}
} // namespace FtpLandscape

double FtpHeight(const FVector& RoadM,const FVector& Right,double /*AlongM*/,double OffsetM)
{
    // Props are planted on the same triangles as the visible shoulder.
    using namespace FtpLandscape;
    const double D=std::abs(OffsetM),Side=OffsetM<0. ? -1.:1.;
    if(D<=Columns[0] || D>=Columns[Width-1]) return BankZ(RoadM,Right,OffsetM);
    int32 I=1;
    while(D>Columns[I]) ++I;
    const double A=Columns[I-1],B=Columns[I];
    return Between(BankZ(RoadM,Right,A*Side),BankZ(RoadM,Right,B*Side),(D-A)/(B-A));
}

void BuildFtpTerrain(FSolaraMesh& Mesh,const TArray<FVector>& PathCm,int32 First,int32 Last)
{
    if(First<0 || Last>=PathCm.Num() || Last<=First) return;
    for(int32 Side:{-1,1}) FtpLandscape::Bank(Mesh,PathCm,First,Last,Side);
    FtpLandscape::VergeDetails(Mesh,PathCm,First,Last);
}

void BuildFtpVista(FSolaraMesh& Mesh,const TArray<FVector>& PathCm,int32 First)
{
    if(!PathCm.IsValidIndex(First) || PathCm.Num()<2) return;
    const FVector Centre=PathCm[FMath::Min(First+128,PathCm.Num()-1)]*.01;
    const double X=std::round(Centre.X/192.)*192.,Y=std::round(Centre.Y/192.)*192.;
    const FtpLandscape::FCoastline Coast(PathCm);
    for(int32 Level=0;Level<3;++Level) FtpLandscape::Shell(Mesh,Coast,X,Y,Level);
}
