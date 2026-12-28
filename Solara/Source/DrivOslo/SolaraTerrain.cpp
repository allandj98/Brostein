#include "SolaraTerrain.h"
#include "SolaraMesh.h"
#include <cmath>

namespace SolaraTerrain
{
static double Step(double T)
{
    T = FMath::Clamp(T, 0., 1.);
    return T*T*(3.-2.*T);
}

static double Blend(double A, double B, double U)
{
    return A+(B-A)*U;
}

static uint8 Byte(double X)
{
    return uint8(FMath::Clamp(X+.5,0.,255.));
}

static FColor Swatch(uint32 Hex)
{
    return FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex),255);
}

static FColor Mix(FColor A, FColor B, double U)
{
    U = FMath::Clamp(U,0.,1.);
    return FColor(Byte(Blend(A.R,B.R,U)),Byte(Blend(A.G,B.G,U)),Byte(Blend(A.B,B.B,U)),255);
}

static FColor Tint(FColor A, double K)
{
    return FColor(Byte(A.R*K),Byte(A.G*K),Byte(A.B*K),255);
}

// Value noise in world metres. No random stream state crosses a chunk edge.
static double RandAt(int32 X,int32 Y)
{
    uint32 V = uint32(X)*0x8da6b343u ^ uint32(Y)*0xd8163841u;
    V ^= V>>16;
    V *= 0x7feb352du;
    V ^= V>>15;
    V *= 0x846ca68bu;
    V ^= V>>16;
    return double(V)*(2./4294967295.)-1.;
}

static double Noise(double X,double Y)
{
    const int32 A=FMath::FloorToInt32(X),B=FMath::FloorToInt32(Y);
    const double U=Step(X-A),V=Step(Y-B);
    return Blend(Blend(RandAt(A,B),RandAt(A+1,B),U),Blend(RandAt(A,B+1),RandAt(A+1,B+1),U),V);
}

static double TideLine(double S)
{
    return 40.+2.6*std::sin(S*.027)+1.3*std::sin(S*.115)+.5*std::sin(S*.27);
}

static double Profile(int32 Route,const FVector& Road,const FVector& R,double S,double L)
{
    const double D=std::abs(L)-4.5;
    const double Z=Road.Z-.095;
    if (D<=0.) return Z;
    const double Seed=S+Route*1973.;
    const double X=Road.X+L*R.X,Y=Road.Y+L*R.Y;
    const double Detail=Noise(X*.28,Y*.28);
    const double Rise=Noise(X*.032,Y*.032);
    const double BlendIn=Step(D/3.);
    if (Route<=3 && L>0.)
    {
        const double T=TideLine(S);
        if (L>=T)
        {
            const double Delta=L-T;
            return .026+(.045*Noise(X*.15,Y*.29)+.033*std::sin(Delta*.78+S*.24))*
                Step(Delta/1.4)*(1.-Step((Delta-26.)/30.));
        }
        const double Dune=Z*(1.-Step(D/(16.5+4.*Rise)));
        const double Strand=(T-L)*(.062+.018*Rise);
        return Blend(Dune,Strand+(.08*Detail+.18*Rise)*Step((T-L)*.23),Step(D/15.));
    }
    if (Route<=6)
    {
        const double Ripple=Noise(Seed*.004,L*.021);
        const double Incline=Route<=3 ? .18+.19*Ripple+.16*Step((D-12.)/29.)*
            Noise(Seed*.009,L*.014) : .055+.16*Ripple;
        const double Soft=D*Incline*Step(D/18.);
        const double Bench=Step((D-16.)/23.);
        const double Terrace=Route<=3 ? 0. : Bench*(.54*std::sin(D*.4)+.10*std::sin(D*.8));
        return Z+BlendIn*(.08*Detail+.29*Rise+Soft+.045*D*Rise+Terrace);
    }
    // Carve shelves into the uphill face. Erode on the downhill side, leaving
    // a stable platform beside the road even at the tightest switchbacks.
    const double Aspect=-R.Y*(L>0. ? 1. : -1.);
    const double Ramp=Step((D-3.)/13.);
    const double Face=.33+.42*Step(.5+Rise)+.27*Noise(Seed*.008,4.);
    const double Ledge=Step((D-5.)/5.)*std::sin(D*.91+Rise+Seed*.091);
    return Z+BlendIn*(.11*Detail+.31*Rise)+Ramp*(D-2.)*
        (Aspect*Face+.14*Rise+.06*Detail)+.55*Ledge;
}

static FColor Alpine(const FVector& P,const FVector& N,double Detail,double Region)
{
    const double Height=P.Z+130.*Region+32.*Detail;
    const double Crag=Step((.91-N.Z)*4.7);
    const double Rock=FMath::Max(Crag,Step((Height-1180.)/730.));
    const double Snow=Step((Height-1740.-470.*Crag)/500.)*Step((N.Z-.29)*2.8);
    const FColor Grass=Mix(Swatch(0x416b42),Swatch(0xb4ad61),.45+Region*.60);
    const FColor Slate=Mix(Swatch(0x605c62),Swatch(0xb0a091),.51+.35*Detail+.30*Region);
    const FColor Ice=Mix(Swatch(0x9bbbd3),Swatch(0xfafcff),.65+.4*N.X+.3*Detail);
    return Mix(Mix(Grass,Slate,Rock),Ice,Snow);
}

static FColor NearColor(int32 Route,const FVector& P,const FVector& N,double S,double L)
{
    const double D=std::abs(L);
    const double Detail=Noise(P.X*.46,P.Y*.46);
    const double Broad=Noise(P.X*.028,P.Y*.028);
    if (Route<=3 && L>0.)
    {
        const double Water=L-TideLine(S);
        if (Water>=-.001)
        {
            const double Ripple=Noise(S*.066,Water*.69);
            const double Glint=Step((Detail+.5*Ripple-.57)*3.)*(1.-Step((Water-5.)/15.));
            const double Crest=(1.-Step(std::abs(Water-3.1-.9*Ripple)*.72));
            const double Foam=FMath::Max(1.-Step(Water*.87),Crest*(.44+.37*Broad));
            FColor Sea=Mix(Swatch(0x81e4cb),Swatch(0x18aaa9),Step(Water/18.));
            Sea=Mix(Sea,Swatch(0x185e80),Step((Water-12.)/50.));
            return Mix(Tint(Sea,1.+(.10-.084*Step((Water-7.)/13.))*Ripple),
                Swatch(0xf5fffa),Foam+Glint*.27);
        }
        const FColor Grass=Mix(Swatch(0x8d963f),Swatch(0xb8a456),.5+.5*Broad);
        const FColor Sand=Mix(Swatch(0xbd9f77),Swatch(0xf2d6a0),Step(-Water*.26));
        return Tint(Mix(Grass,Sand,Step((L-6.+3.*Broad)/8.)),.98+.065*Detail+.04*Broad);
    }
    FColor Base;
    if (Route>=7) Base=Alpine(P,N,Detail,Broad);
    else
    {
        const double Patch=Noise(P.X*.116,P.Y*.138);
        const double Warm=.42+.34*Broad+.35*Noise(S*.004+Route,2.+L*.012)+.26*Patch;
        Base=Mix(Swatch(0x465f28),Swatch(0xb4994c),Warm);
        Base=Mix(Base,Swatch(0x2a4f2a),Step((Patch-.12+Broad*.39)*1.68)*.58);
        if (Route<=3) Base=Mix(Base,Swatch(0xa87855),Step((.93-N.Z)*7.));
    }
    const FColor Shoulder=(Route>=7 && P.Z>2110.) ? Swatch(0xb9c7cf) : Swatch(0x99876a);
    return Tint(Mix(Shoulder,Base,Step((D-4.5)/1.9)),.98+.113*Detail+.055*Broad);
}

static FVector RoadRight(const TArray<FVector>& Path,int32 I)
{
    return FVector::CrossProduct(FVector::UpVector,Path[FMath::Min(I+1,Path.Num()-1)]-
        Path[FMath::Max(I-1,0)]).GetSafeNormal();
}

// Asymmetric rounded crowns with a shadowed lower skirt. Reuse the outline
// vertices between the two sides so a stand of umbrella pines stays cheap.
static void Canopy(FSolaraMesh& M,FVector P,double Width,double Height,FColor Leaves,
    int32 Seed,int32 Sides)
{
    const FVector Z=FVector::UpVector;
    const double A=RandAt(Seed,180)*3.;
    const FVector Offset(std::cos(A)*.21*Width,std::sin(A)*.21*Width,0.);
    const int32 Top=M.Vertex(P+Z*Height+Offset,Tint(Leaves,1.32),Z);
    M.Vertex(P-Z*(Height*.86),Tint(Leaves,.39),-Z);
    for (int32 I=0;I<Sides;++I)
    {
        const double T=A+I*(2.*UE_PI/Sides);
        const FVector Axis(std::cos(T),std::sin(T),0.);
        const double R=Width*(1.+.24*RandAt(Seed,37+I));
        const double H=Height*(.15+.27*RandAt(Seed,102+I));
        M.Vertex(P+Axis*R+Z*H,Tint(Leaves,.94+.21*RandAt(I,Seed)),(Axis+Z*.27).GetSafeNormal());
    }
    for (int32 I=0;I<Sides;++I)
    {
        const int32 J=Top+2+I,K=Top+2+((I+1)%Sides);
        M.Face(Top,J,K);
        M.Face(Top+1,K,J);
    }
}

// Mediterranean scrub, windswept stone pines and flowering rock roses. Place
// roots by interpolating the actual bank, including coarse outer columns.
static void Maquis(FSolaraMesh& M,int32 Route,const TArray<FVector>& Path,int32 First,
    int32 Last,const double* Grid,int32 Count)
{
    const FVector Z=FVector::UpVector;
    const FColor Bark=Swatch(0x59432f);
    for (int32 I=First;I<Last;++I)
    {
        const FVector A=Path[I]*.01;
        const FVector Right=RoadRight(Path,I);
        const FVector F=FVector::CrossProduct(Right,Z);
        const int32 Seed=Route*87541+I;
        const double S=2.*I;
        const double Moisture=Noise(.013*S+Route,Route*1.71);
        const auto Ground=[&](double D)
        {
            int32 J=1;
            while (J<Count-2 && D>Grid[J]) ++J;
            FVector P=A-Right*D;
            P.Z=Blend(Profile(Route,A,Right,S,-Grid[J-1]),Profile(Route,A,Right,S,-Grid[J]),
                (D-Grid[J-1])/(Grid[J]-Grid[J-1]));
            return P;
        };

        // Small tufts in broken swathes, including flashes of lavender.
        if (Moisture+RandAt(Seed,1)>-.63)
        {
            const double D=6.7+1.42*RandAt(Seed,2);
            const FVector Base=Ground(D)-Z*.055;
            const FColor Stem=Mix(Swatch(0x345321),Swatch(0x807532),RandAt(Seed,6)*.5+.5);
            for (int32 K=0;K<8;++K)
            {
                const double L=RandAt(Seed,100+K),R=RandAt(Seed,120+K);
                const double Height=.41+.19*RandAt(Seed,43+K);
                const FVector P=Base+F*(.64*L)+Right*(.32*R);
                const FVector Edge=(F*R+Right*(L+.31))*.105;
                const int32 B=M.Vertex(P-Edge,Tint(Stem,.53));
                M.Vertex(P+Edge,Stem);
                M.Vertex(P+Z*Height+Right*(.20*R)+F*(.21*L),
                    (Moisture>.12 && K%4==0) ? Swatch(0xb495d4) : Tint(Stem,1.64));
                M.Face(B,B+1,B+2);
            }
        }
        if (I%2!=0) continue;
        const double Cluster=Moisture+.64*RandAt(Seed,8);
        if (Cluster>-.64)
        {
            const double Off=11.8+4.7*RandAt(Seed,11);
            const FVector P=Ground(Off);
            const double W=1.30+.68*RandAt(Seed,9);
            const FColor Leaf=Mix(Swatch(0x26452e),Swatch(0x82903b),.44+.42*RandAt(Seed,12));
            Canopy(M,P+Z*(W*.19),W,W*.81,Leaf,Seed,6);
            Canopy(M,P+F*(W*.85)+Z*(.08*W),W*.73,W*.58,Tint(Leaf,1.17),Seed+3,5);
            if (Cluster>.24)
                Canopy(M,P-F*W+Z*(.16*W),W*.72,W*.64,Tint(Leaf,.83),Seed+5,5);
        }
        if (Route>3) continue;
        // A second, denser band behind the palms. Keep the foreground open
        // at villages while letting the canopy follow the contour above.
        if ((I%6)!=0 || Cluster<-.73) continue;
        const int32 Trees=Cluster>.16 ? 3 : 2;
        for (int32 T=0;T<Trees;++T)
        {
            const int32 Key=Seed+T*71;
            const double Off=23.+T*15.+5.7*RandAt(Key,17);
            const FVector Foot=Ground(Off);
            const double H=6.9+2.7*RandAt(Key,20);
            const double W=H*(.42+.09*RandAt(Key,21));
            const FVector Lean=F*(.17*H*RandAt(Key,22))+Right*(H*.10*RandAt(Key,23));
            const FVector Bough=Foot+Z*(.61*H)+Lean*.57;
            const FVector Centre=Foot+Z*(H*.81)+Lean;
            const FColor Pine=Mix(Swatch(0x1d4532),Swatch(0x617735),.45+.36*RandAt(Key,31));
            M.Tube(Foot-Z*.73,Bough,.24,.135,Bark,4);
            Canopy(M,Centre,W,W*.56,Pine,Key,7);
            for (int32 J : {-1,1})
            {
                const FVector Tip=Centre+F*(W*.66*J)+Right*(W*.33*RandAt(Key,J))-
                    Z*(W*(.27+.21*RandAt(J,Key)));
                M.Tube(Bough,Tip,.12,.06,Bark,3);
                Canopy(M,Tip,W*.72,W*.44,Tint(Pine,1.+.16*J),Key+J,6);
            }
        }
    }
}

static void Bank(FSolaraMesh& Mesh,int32 Route,const TArray<FVector>& Path,int32 First,int32 Last,
    int32 Sign,const double* Columns,int32 Count)
{
    // Compute the ghost rows as well so adjacent sections have identical
    // averaged normals along the entire join, including surf and snow drifts.
    TArray<FVector> Points;
    Points.Reserve((Last-First+3)*Count);
    for (int32 I=First-1; I<=Last+1; ++I)
    {
        const int32 Index=FMath::Clamp(I,0,Path.Num()-1);
        const FVector A=Path[Index]*.01;
        const FVector R=RoadRight(Path,Index);
        for (int32 J=0;J<Count;++J)
        {
            const double S=2.*Index;
            const double L=Sign*(Columns[J]<0. ? TideLine(S)-Columns[J] : Columns[J]);
            FVector P=A+R*L;
            P.Z=Profile(Route,A,R,S,L);
            if (J==Count-1) P.Z-=Route<=3 && Sign>0 ? 3. : 125.;
            Points.Add(P);
        }
    }
    for (int32 I=First; I<=Last; ++I)
    {
        for (int32 J=0;J<Count;++J)
        {
            const int32 K=(I-First+1)*Count+J;
            const FVector& P=Points[K];
            const FVector Axis=Points[K+Count]-Points[K-Count];
            const FVector Across=(Points[K+(J<Count-2 ? 1 : 0)]-Points[K-(J>0 ? 1 : 0)])*double(Sign);
            const FVector N=FVector::CrossProduct(Axis,Across).GetSafeNormal();
            const double L=Sign*(Columns[J]<0. ? TideLine(I*2.)-Columns[J] : Columns[J]);
            FColor C=NearColor(Route,P,N,2.*I,L);
            if (J==Count-1) C=Tint(C,.52);
            const int32 V=Mesh.Vertex(P,C,N);
            if (I==First || J==0) continue;
            const int32 A=V-Count-1,B=V-1,D=V-Count;
            Mesh.Face(A,Sign>0 ? B : D,V);
            Mesh.Face(A,V,Sign>0 ? D : B);
        }
    }
}

// Long vine trellises on raised terraces. Breaks between plots preserve
// glimpses down the valley, even in the densest agricultural districts.
static void Vines(FSolaraMesh& Mesh,int32 Route,const TArray<FVector>& Path,int32 First,int32 Last)
{
    for (int32 Sign : {-1,1})
    {
        for (int32 Row=0;Row<6;++Row)
        {
            const double L=Sign*(31.+5.62*Row);
            for (int32 I=First;I<=Last;++I)
            {
                if ((I%4)!=0 && I!=First && I!=Last) continue;
                const FVector R=RoadRight(Path,I);
                const FVector A=Path[I]*.01;
                const double S=2.*I;
                const double Crop=Step((.20+Noise(S*.003+Route,double(Sign)*3.)+
                    .18*std::sin(S*.047))/.21);
                const double H=(1.11+.23*Noise(S*.07,L))*Crop;
                const FColor Top=Mix(Swatch(0x526a28),Swatch(0x9bac3c),.44+.29*Noise(S*.016,L*.21)+.27*std::sin(L));
                for (int32 Side=-1; Side<=1; ++Side)
                {
                    const double U=L+.92*Side;
                    FVector P=A+R*U;
                    P.Z=Profile(Route,A,R,S,U)+(Side==0 ? H : -.53)-(1.-Crop)*1.7;
                    const int32 V=Mesh.Vertex(P,Side==0 ? Top : Tint(Top,.42),
                        (FVector::UpVector+R*(.68*Side)).GetSafeNormal());
                    if (I>First && Side>-1)
                    {
                        Mesh.Face(V-4,V-1,V);
                        Mesh.Face(V-4,V,V-3);
                    }
                }
            }
        }
    }
}

// Thin, bedded buttresses of exposed rock. Each has its own fault angle and
// broken silhouette, with a lighter, weathered upper cap and darker base.
static void Outcrops(FSolaraMesh& Mesh,int32 Route,const TArray<FVector>& Path,int32 First,int32 Last)
{
    for (int32 I=First;I<Last;++I)
    {
        if (I%5!=0) continue;
        const bool bSea=Route<=3;
        const double S=I*2.;
        const double Texture=Noise(S*.013,Route*1.3);
        if (Texture<(bSea ? .68 : -.12)) continue;
        const FVector R=RoadRight(Path,I);
        const FVector F=FVector::CrossProduct(R,FVector::UpVector);
        const FVector A=Path[I]*.01;
        const double U=RandAt(I,Route);
        const double Offset=bSea ? 62.+9.*U : (R.Y>0. ? -1. : 1.)*(23.+6.*U);
        FVector Centre=A+R*Offset;
        Centre.Z=bSea ? 0. : Profile(Route,A,R,S,Offset);
        const double Width=bSea ? 3.1+U : 6.4+1.8*U;
        const double H=(bSea ? 3.2 : 8.)*(.74+.34*RandAt(I,8)+.59*Texture);
        const FColor Stone=Tint(bSea ? Swatch(0xba8864) : Swatch(0x92857a),.84+.17*RandAt(I,-6));
        const FColor Cap=Mix(Tint(Stone,1.28),Swatch(0xeff6ff),Step((Centre.Z-1770.)/415.));
        const int32 Count=6;
        const FVector Slip=F*(Width*(.19+.28*U))+R*(Width*.15*Texture);
        const int32 Peak=Mesh.Vertex(Centre+Slip+FVector::UpVector*H,Cap);
        for (int32 J=0;J<Count;++J)
        {
            const double Theta=J*2.*UE_PI/Count;
            const FVector Normal=(F*std::cos(Theta)+R*std::sin(Theta)).GetSafeNormal();
            const FVector Delta=(F*std::cos(Theta)+R*(.62*std::sin(Theta)))*Width*(1.+.19*RandAt(I,J));
            const FVector B=Centre+Delta;
            const FVector T=Centre+Delta*(.59+.22*RandAt(J,I))+Slip+
                FVector::UpVector*(H*(.58+.32*RandAt(J+91,I)));
            Mesh.Vertex(B-FVector::UpVector*Width*1.3,Tint(Stone,.52),Normal);
            Mesh.Vertex(B,Tint(Stone,.86+.18*RandAt(I,41+J)),Normal);
            Mesh.Vertex(T,Mix(Stone,Cap,.67),(Normal+FVector::UpVector*.34).GetSafeNormal());
        }
        for (int32 J=0;J<Count;++J)
        {
            const int32 V=Peak+1+J*3,W=Peak+1+((J+1)%Count)*3;
            Mesh.Face(V,W,W+1);
            Mesh.Face(V,W+1,V+1);
            Mesh.Face(V+1,W+1,W+2);
            Mesh.Face(V+1,W+2,V+2);
            Mesh.Face(V+2,W+2,Peak);
        }
    }
}

// A binary tree over the polyline, rebuilt deterministically without keeping
// per-route mutable state. The coarse spans are at most 16 metres long. This
// keeps the backing landscape below *every* branch of a switchback, not just
// the stretch of road to which the rider is currently nearest.
struct FClearance
{
    struct FSpan
    {
        double MinX,MinY,MaxX,MaxY;
        int32 Start,End,Left,Right;
    };

    const TArray<FVector>& Path;
    TArray<FSpan> Spans;

    explicit FClearance(const TArray<FVector>& Source) : Path(Source)
    {
        Spans.Reserve(Source.Num()/2+2);
        Add(0,Path.Num()-1);
    }

    int32 Add(int32 First,int32 Last)
    {
        const int32 Index=Spans.AddUninitialized();
        const FVector A=Path[First]*.01,B=Path[Last]*.01;
        FSpan Box{FMath::Min(A.X,B.X),FMath::Min(A.Y,B.Y),FMath::Max(A.X,B.X),FMath::Max(A.Y,B.Y),First,Last,-1,-1};
        if (Last-First>8)
        {
            const int32 Mid=(First+Last)/2;
            Box.Left=Add(First,Mid);
            Box.Right=Add(Mid,Last);
            const FSpan& L=Spans[Box.Left];
            const FSpan& R=Spans[Box.Right];
            Box.MinX=FMath::Min(L.MinX,R.MinX);
            Box.MinY=FMath::Min(L.MinY,R.MinY);
            Box.MaxX=FMath::Max(L.MaxX,R.MaxX);
            Box.MaxY=FMath::Max(L.MaxY,R.MaxY);
        }
        Spans[Index]=Box;
        return Index;
    }

    double Bound(int32 I,double X,double Y) const
    {
        const FSpan& B=Spans[I];
        const double DX=FMath::Clamp(X,B.MinX,B.MaxX)-X;
        const double DY=FMath::Clamp(Y,B.MinY,B.MaxY)-Y;
        return DX*DX+DY*DY;
    }

    void Closest(double X,double Y,int32 I,double& Best,FVector& Foot) const
    {
        const FSpan& Box=Spans[I];
        if (Box.Left<0)
        {
            const FVector A=Path[Box.Start]*.01;
            const FVector V=Path[Box.End]*.01-A;
            const double U=FMath::Clamp(((X-A.X)*V.X+(Y-A.Y)*V.Y)/FMath::Max(.01,V.SizeSquared2D()),0.,1.);
            const FVector Q=A+V*U;
            const double DD=(X-Q.X)*(X-Q.X)+(Y-Q.Y)*(Y-Q.Y);
            if (DD<Best) { Best=DD; Foot=Q; }
            return;
        }
        const double DL=Bound(Box.Left,X,Y),DR=Bound(Box.Right,X,Y);
        if (DL<DR)
        {
            if (DL<Best) Closest(X,Y,Box.Left,Best,Foot);
            if (DR<Best) Closest(X,Y,Box.Right,Best,Foot);
        }
        else
        {
            if (DR<Best) Closest(X,Y,Box.Right,Best,Foot);
            if (DL<Best) Closest(X,Y,Box.Left,Best,Foot);
        }
    }
};

// Warp the rock folds first, then add finer individual gullies. Shared world
// coordinates lock the peaks, saddles and snow line in place as tiles stream.
static double Ridges(double X,double Y)
{
    const double U=X+730.*Noise(X*.00037,Y*.00028);
    const double V=Y+525.*Noise(X*.00023+7.,Y*.00045);
    const double Peak=Noise(U*.00041,V*.00032);
    const double Arete=std::abs(Noise(U*.00039+V*.00016,V*.00087+3.));
    const double Cleave=std::abs(Noise(U*.0011-V*.00138,V*.00123+9.));
    const double Ravine=Noise(U*.0033+V*.0013,V*.0022);
    const double Gully=std::abs(Noise(U*.0059-V*.0021,V*.0037));
    return FMath::Clamp(.684+.32*Peak-.58*Arete-.22*Cleave+.076*Ravine-.065*Gully,.055,1.05);
}

static double Relief(const FClearance& Road,int32 Route,double X,double Y,double Spacing)
{
    FVector Foot=FVector::ZeroVector;
    double Best=1.e25;
    Road.Closest(X,Y,0,Best,Foot);
    const double D=std::sqrt(Best);
    const double U=X+5721.*Route,V=Y-Route*947.;
    if (Route<=3 && Y>Foot.Y)
    {
        // Submerged shelf in the foreground. Fractured sandstone stacks,
        // intervening passes and larger islands break up the blue offshore.
        if (D<400.) return -.21;
        const double Reef=Noise(U*.00095,V*.00175);
        const double Headland=Noise(U*.00032,V*.00069);
        const double Island=480.*(Reef+.48*Headland-.60)+
            55.*Noise(U*.0041,V*.0032)+17.*Noise(U*.014,V*.013);
        return FMath::Max(-.21,Island*Step((D-400.)/510.)*Step((16000.-D)/3200.));
    }
    const double Erosion=Noise(U*.011,V*.0078);
    const double Spur=Noise(U*.0032,V*.0038);
    const double Roll=Noise(U*.0011+V*.00048,V*.00123);
    const double Summit=Ridges(U,V);
    double Height;
    if (Route>=7)
    {
        const double A=Road.Path[0].Y*.01,B=Road.Path.Last().Y*.01;
        const double Progress=FMath::Clamp((A-Y)/FMath::Max(1.,A-B),0.,1.25);
        const double Base=Road.Path[0].Z*.01;
        const double Valley=Route==9 ? 0. : (Route==8 ? .19 : .55);
        const double Snowfield=Base+(Road.Path.Last().Z*.01-Base)*
            FMath::Max(0.,(Progress-Valley)/(1.-Valley));
        // Parallel spurs flank a deep glacial valley. The mountain wall on
        // the far side rises high enough to see from the lower approaches.
        const double Fracture=std::abs(Noise(U*.0127-V*.0039,V*.0083));
        const double Hollow=Snowfield+Erosion*34.+Spur*105.+Roll*204.-42.*Fracture;
        const double Range=FMath::Max(Snowfield*.68,650.)+3620.*Summit;
        const double Alps=Blend(Hollow,Range,Step((D-230.)/3450.));
        Height=FMath::Max(34.,Alps);
    }
    else
    {
        const double Plains=Route<=3 ? 74. : 177.;
        const double Escarpment=Step((.32+Roll+.38*Spur)*1.21);
        const double Fields=Plains+Erosion*11.+Spur*49.+Roll*105.+Escarpment*(Route<=3 ? 112. : 58.);
        Height=Blend(Fields,3820.*Summit,Step((D-850.)/5640.));
    }

    // No triangle in the backing terrain may span the riding surface above
    // grade. Reserve room for the full cell diagonal, even on a hairpin.
    const double Gap=1.415*Spacing+6.;
    const double Safe=Foot.Z-1.7-Spacing*(Route>=7 ? .31 : .12);
    const double Beyond=FMath::Max(0.,D-Gap);
    const double Upper=Safe+Beyond*(Route>=7 ? 1.38 : .60);
    const double Lower=Safe-D*(Route>=7 ? .88 : .38);
    // Follow the natural fall of the land in the foreground. In particular
    // the downhill side of a traverse must stay open, with views of the
    // valley below, instead of growing a wall around a switchback.
    const double Aspect=(Foot.Y-Y)/FMath::Max(1.,D);
    const double Slope=Route>=7 ?
        .44*Aspect+.25*Spur+.14*Erosion-.07 :
        .079+.076*Aspect+.153*Spur+.12*Roll+.061*Erosion;
    const double Transition=Step(Beyond/(Route>=7 ? 570. : 640.));
    const double Skirt=Safe+Slope*Beyond;
    const double Floor=FMath::Clamp(Blend(Skirt,Height,Transition),Lower,Upper);
    if (Route<=3) return FMath::Max(-.21,Floor);
    return Floor;
}

static FColor FarColor(const FVector& P,const FVector& N,int32 Route)
{
    const double X=P.X+Route*1521.,Y=P.Y;
    const double Detail=Noise(X*.023,Y*.017);
    const double Field=Noise(X*.0034,Y*.0041);
    const double Region=Noise(X*.00089,Y*.0012);
    if (Route<=3 && P.Z<.4)
    {
        const double Water=.42+.33*Field+.29*Region+.11*Detail;
        return Mix(Swatch(0x103c65),Swatch(0x23789c),Water);
    }
    FColor Rock=Alpine(P,N,Detail,Region);
    if (P.Z>1180.)
    {
        // Deep blue slate is exposed in steep gullies. Thin strata of warm
        // granite run on a diagonal, with wind-packed snow in the lee.
        const double Fold=Noise(X*.0027+P.Z*.0011,Y*.0021-P.Z*.00078);
        const double Band=Noise(P.Z*.0106-X*.0028+Y*.0014+Fold,X*.004+Y*.003);
        const double Shade=Step(.51+.42*Detail+.23*Band+.21*Field);
        const FColor Dark=Mix(Swatch(0x303744),Swatch(0x6c655f),Shade);
        const FColor Granite=Mix(Dark,Swatch(0xb8a997),Step(.18+.67*Band+.23*Detail));
        const double Crag=Step((.92-N.Z+.14*Fold+.10*Band+.08*N.Y)*4.6);
        const double Strata=Step((.87-N.Z+.23*Detail-.19*Field+.12*Fold)*6.);
        const double Bare=FMath::Max(Crag,.74*Strata);
        Rock=Mix(Rock,Granite,Bare*Step((P.Z-1180.)/640.));
    }
    const FColor Groves=Mix(Swatch(0x1b4232),Swatch(0x778535),.48+.49*Field+.32*Region+.27*Detail);
    const double Boundary=Step(.5+2.3*Noise(X*.004+Y*.001,Y*.0057-3.));
    FColor Farm=Mix(Swatch(0x8e963d),Swatch(0xbda65b),Boundary);
    if (Route<=3) Farm=Mix(Swatch(0xd4ae71),Farm,Step((P.Z-8.)/21.));
    const FColor Lowland=Mix(Groves,Farm,Step((N.Z-.87)*7.)*
        Step(.5+Field*1.91+.34*Region));
    const double Altitude=Step((P.Z-740.)/810.);
    const double Exposed=Step((.85-N.Z)*4.);
    return Tint(Mix(Lowland,Rock,FMath::Max(Altitude,Exposed)),.94+.14*Detail+.085*Field);
}

// Clustered, broken silhouettes interrupt the smooth field boundaries. The
// sampled triangles themselves determine the feet so a grove never floats.
static void Groves(FSolaraMesh& Mesh,const FClearance& Road,const TArray<FVector>& World,
    int32 Side,int32 Route)
{
    const int32 Stride=Side+1;
    int32 Trees=0;
    for (int32 J=0;J<Side && Trees<(Route>=7 ? 825 : 1240);++J)
    {
        for (int32 I=0;I<Side;++I)
        {
            const int32 K=J*Stride+I;
            const FVector A=World[K],B=World[K+1],C=World[K+Stride+1],D=World[K+Stride];
            if (A.Z<3. || A.Z>1840. || std::abs(A.Z-C.Z)>17.) continue;
            const int32 X=FMath::RoundToInt32(A.X/16.),Y=FMath::RoundToInt32(A.Y/16.);
            const double Thicket=Noise(A.X*.0074,A.Y*.0089)+.26*RandAt(X,Y);
            if (Thicket<.72) continue;
            double DD=1.e25;
            FVector Foot=FVector::ZeroVector;
            Road.Closest(A.X,A.Y,0,DD,Foot);
            if (DD<8500.) continue;
            const int32 Count=Thicket>.83 ? 3 : 2;
            for (int32 T=0;T<Count;++T)
            {
                const double U=.5+.46*RandAt(X+T*7,Y+3);
                const double V=.5+.46*RandAt(X-5,Y-T*7);
                const FVector P=U>V ? A*(1.-U)+B*(U-V)+C*V : A*(1.-V)+D*(V-U)+C*U;
                if (P.Z<2. || P.Z>1860.) continue;
                const double W=RandAt(Y+21,X+T);
                const double H=(Route>=7 ? 12. : 8.8)*(1.+W*.37);
                const double Width=H*(Route>=7 ? .29 : .57);
                const FColor Shade=Mix(Swatch(0x1e4331),Swatch(0x5e7436),.43+W*.32);
                const FVector Z=FVector::UpVector;
                const FVector Crown=P+Z*(H*(Route>=7 ? .51 : .68));
                const int32 Seed=X*1613+Y*223+T;
                const FVector F=FVector::ForwardVector;
                const FVector R=FVector::RightVector;
                const FColor Bark=Swatch(0x523d2e);
                Mesh.Tri(P-Z-F*.36,P-Z+F*.36,Crown,Bark);
                Mesh.Tri(P-Z-R*.36,P-Z+R*.36,Crown,Bark);
                Canopy(Mesh,Crown,Width,H*(Route>=7 ? .48 : .33),Shade,Seed,6);
                const FVector Branch=Route>=7 ? Z*(H*.22) :
                    F*(Width*(.71+W*.25))+R*(Width*RandAt(Seed,10)*.46)-Z*(.095*H);
                Canopy(Mesh,Crown+Branch,Width*.71,H*(Route>=7 ? .42 : .27),
                    Tint(Shade,1.13),Seed+125,5);
                ++Trees;
            }
        }
    }
}

// Split a steep face at its fracture line. The exposed ribs use their own
// normals so the slate keeps a hard edge against the adjoining snow pack.
static void ReliefFace(FSolaraMesh& Mesh,const TArray<FVector>& World,int32 Base,
    int32 A,int32 B,int32 C,double Cell,int32& Budget)
{
    const FVector P=World[A],Q=World[B],R=World[C];
    const FVector N=FVector::CrossProduct(Q-P,R-P).GetSafeNormal();
    if (!Budget || P.Z<1540. || N.Z>.80)
    {
        Mesh.Face(Base+A,Base+B,Base+C);
        return;
    }
    const FVector Mid=(P+Q+R)/3.;
    const double Fault=Noise(Mid.X*.0025+Mid.Z*.0018,Mid.Y*.0045-Mid.Z*.001);
    const double Chip=Noise(Mid.X*.0187-Mid.Z*.0022,Mid.Y*.014+Mid.Z*.0049);
    const double Slip=RandAt(FMath::FloorToInt32(Mid.X),FMath::FloorToInt32(Mid.Y));
    if (Fault*.34+Chip*.23+Slip*.33<N.Z*.29+.07)
    {
        Mesh.Face(Base+A,Base+B,Base+C);
        return;
    }
    --Budget;
    const double Shear=RandAt(FMath::FloorToInt32(Mid.Z),FMath::FloorToInt32(Mid.X));
    const FVector Edge=Mid+(Q-P)*(.14*Chip+.12*Shear)+(R-P)*(.15*Fault-.12*Shear)+
        FVector::UpVector*(Cell*(.043*Shear+.035*Chip));
    const FColor Slate=Mix(Swatch(0x272c38),Swatch(0x77695e),Step(.44+.42*Fault+.31*Chip));
    const FColor Bright=Mix(Swatch(0x83919e),Swatch(0xe8f5ff),Step(.54+.61*Chip));
    const auto Panel=[&](int32 I,int32 J,double Tinting)
    {
        const FVector NN=FVector::CrossProduct(World[J]-World[I],Edge-World[I]).GetSafeNormal();
        const double Rime=Step((NN.Z-.56)*2.5+.20*Fault+.19*Chip+.22*NN.Y);
        const FColor Core=Mix(Tint(Slate,Tinting),Bright,Rime*.75);
        const FColor First=Mix(Mesh.Colours[Base+I],Slate,.13+.18*Fault);
        const FColor Last=Mix(Mesh.Colours[Base+J],Slate,.24+.23*Chip);
        const FVector NA=(Mesh.Normals[Base+I]+NN*.44).GetSafeNormal();
        const FVector NB=(Mesh.Normals[Base+J]+NN*.44).GetSafeNormal();
        const int32 Start=Mesh.Vertex(World[I],First,NA);
        Mesh.Vertex(World[J],Last,NB);
        Mesh.Vertex(Edge,Core,NN);
        Mesh.Face(Start,Start+1,Start+2);
    };
    Panel(A,B,1.30);
    Panel(B,C,.60);
    Panel(C,A,.87);
}

static void Ring(FSolaraMesh& Mesh,const FClearance& Road,int32 Route,double MidX,double MidY,
    int32 Level)
{
    // Concentric world-anchored grids. A fine edge is subdivided directly
    // on the next ring's chord to prevent light leaking through T-junctions.
    constexpr int32 Side=128;
    constexpr int32 Stride=Side+1;
    const double Cell=double(16<<(2*Level));
    const int32 Cut=Level==0 ? 0 : Side/8;
    TArray<FVector> World;
    World.Reserve(Stride*Stride);
    const int32 Base=Mesh.Positions.Num();
    for (int32 J=0;J<=Side;++J)
    {
        for (int32 I=0;I<=Side;++I)
        {
            const double X=MidX+Cell*(I-Side/2);
            const double Y=MidY+Cell*(J-Side/2);
            const bool bInside=std::abs(I-Side/2)<Cut-1 && std::abs(J-Side/2)<Cut-1;
            const bool bEdge=Level<2 && (I==0 || J==0 || I==Side || J==Side);
            const double Z=bInside ? 0. : Relief(Road,Route,X,Y,bEdge ? 4.*Cell : Cell);
            World.Emplace(X,Y,Z);
        }
    }
    if (Level<2)
    {
        for (int32 I=0;I<Side;I+=4)
        {
            for (int32 J=1;J<4;++J)
            {
                for (int32 Q : {0,Side})
                {
                    World[Q*Stride+I+J].Z=Blend(World[Q*Stride+I].Z,World[Q*Stride+I+4].Z,.25*J);
                    World[(I+J)*Stride+Q].Z=Blend(World[I*Stride+Q].Z,World[(I+4)*Stride+Q].Z,.25*J);
                }
            }
        }
    }
    for (int32 J=0;J<=Side;++J)
    {
        for (int32 I=0;I<=Side;++I)
        {
            const int32 K=J*Stride+I;
            const FVector DX=World[I<Side ? K+1 : K]-World[I ? K-1 : K];
            const FVector DY=World[J<Side ? K+Stride : K]-World[J ? K-Stride : K];
            const FVector N=FVector::CrossProduct(DX,DY).GetSafeNormal();
            Mesh.Vertex(World[K],FarColor(World[K],N,Route),N);
        }
    }
    int32 Budget=Route>=7 ? (Level==0?2500:2300) : 0;
    for (int32 J=1;J<=Side;++J)
    {
        for (int32 I=1;I<=Side;++I)
        {
            if (I>Side/2-Cut && I<=Side/2+Cut && J>Side/2-Cut && J<=Side/2+Cut) continue;
            const int32 V=J*Stride+I;
            if (Budget)
            {
                ReliefFace(Mesh,World,Base,V-Stride-1,V-Stride,V,Cell,Budget);
                ReliefFace(Mesh,World,Base,V-Stride-1,V,V-1,Cell,Budget);
            }
            else
            {
                Mesh.Face(Base+V-Stride-1,Base+V-Stride,Base+V);
                Mesh.Face(Base+V-Stride-1,Base+V,Base+V-1);
            }
        }
    }
    if (!Level) Groves(Mesh,Road,World,Side,Route);
}
} // namespace SolaraTerrain

double SolaraHeight(int32 Route,const FVector& RoadM,const FVector& Right,double AlongM,double OffsetM)
{
    return SolaraTerrain::Profile(Route,RoadM,Right,AlongM,OffsetM);
}

void BuildSolaraTerrain(FSolaraMesh& Mesh,int32 Route,const TArray<FVector>& PathCm,
    int32 First,int32 Last)
{
    if (First<0 || First>=Last || Last>=PathCm.Num()) return;
    using namespace SolaraTerrain;
    // Negative columns follow the tide line instead of the road. The final
    // duplicate columns are skirts descending into the broad vista surface.
    constexpr double Coast[]={4.5,5.4,7.,10.,14.,20.,27.,39.,56.,76.,76.};
    constexpr double Beach[]={4.5,5.4,7.,10.,13.,16.,21.,27.,32.,-.001,-1.25,-3.1,-5.5,
        -9.,-16.,-26.,-43.,-73.,-73.};
    constexpr double Vale[]={4.5,5.6,8.,12.,17.,23.,29.,35.,42.,50.,60.,66.,66.};
    constexpr double Pass[]={4.5,5.3,6.4,8.,10.,12.5,15.,18.,21.,24.,28.,32.,37.,37.};
    if (Route<=3)
    {
        Bank(Mesh,Route,PathCm,First,Last,-1,Coast,UE_ARRAY_COUNT(Coast));
        Bank(Mesh,Route,PathCm,First,Last,1,Beach,UE_ARRAY_COUNT(Beach));
        Outcrops(Mesh,Route,PathCm,First,Last);
        Maquis(Mesh,Route,PathCm,First,Last,Coast,UE_ARRAY_COUNT(Coast));
    }
    else if (Route<=6)
    {
        for (int32 Sign : {-1,1}) Bank(Mesh,Route,PathCm,First,Last,Sign,Vale,UE_ARRAY_COUNT(Vale));
        Vines(Mesh,Route,PathCm,First,Last);
        Maquis(Mesh,Route,PathCm,First,Last,Vale,UE_ARRAY_COUNT(Vale));
    }
    else
    {
        for (int32 Sign : {-1,1}) Bank(Mesh,Route,PathCm,First,Last,Sign,Pass,UE_ARRAY_COUNT(Pass));
        Outcrops(Mesh,Route,PathCm,First,Last);
    }
}

void BuildSolaraVista(FSolaraMesh& Mesh,int32 Route,const TArray<FVector>& PathCm,int32 Centre)
{
    if (PathCm.Num()<2 || Centre<0 || Centre>=PathCm.Num()) return;
    const FVector Anchor=PathCm[Centre]*.01;
    const double X=std::round(Anchor.X/256.)*256.;
    const double Y=std::round(Anchor.Y/256.)*256.;
    const SolaraTerrain::FClearance Road(PathCm);
    for (int32 Level=0;Level<3;++Level)
        SolaraTerrain::Ring(Mesh,Road,Route,X,Y,Level);
}
