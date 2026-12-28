#include "Solerna.h"
#include "DrivGameMode.h"
#include "SolaraMesh.h"
#include "SolaraRoad.h"
#include "SolernaDecor.h"
#include "SolernaPavement.h"
#include "Async/Async.h"
#include "Materials/MaterialInterface.h"

namespace SolernaLand
{
    static constexpr int32 Samples=8192;
    static constexpr double Tau=UE_PI*2.;
    static FIntPoint Cell(double X,double Y)
    {
        return FIntPoint(FMath::FloorToInt32(X/96.),FMath::FloorToInt32(Y/96.));
    }
    static double Azimuth(double X,double Y)
    {
        return (FMath::Atan2(-X,Y)/Tau+1.)*Samples;
    }
}

void FSolernaGraph::IndexTerrain()
{
    using namespace SolernaLand;
    // The coast and the land are derived from the same continuous survey.
    // Direction here is clockwise from the southern harbour.
    Rim.Init(0.,Samples);
    for(const auto& Road:Edges)
    {
        const auto& P=Road.P;
        if(Road.Kind==0)
        {
            for(int32 I=1;I<P.Num();++I)
            {
                double A=Azimuth(P[I-1].X,P[I-1].Y),B=Azimuth(P[I].X,P[I].Y);
                if(B<A) B+=Samples;
                for(int32 K=FMath::CeilToInt32(A);K<=B;++K)
                    Rim[K%Samples]=FMath::Lerp(P[I-1].Size2D(),P[I].Size2D(),(K-A)/FMath::Max(1.e-9,B-A))*.01;
            }
        }
        // Local spatial index for the road cuts. Long links in the contour
        // are subdivided to follow hairpins. Heights blend back to rock.
        for(int32 I=0,J=0;I<P.Num()-1;I=J)
        {
            J=FMath::Min(I+8,P.Num()-1);
            if((P[(I+J)/2]-(P[I]+P[J])*.5).Size2D()>20. ||
                FMath::Abs(P[(I+J)/2].Z-(P[I].Z+P[J].Z)*.5)>2.)J=FMath::Min(I+2,P.Num()-1);
            FVector A=P[I]*.01,D=P[J]*.01-A;
            auto Ridge=[&](int32 K){
                double Depth=-100.;
                for(const FIntPoint& T:Road.Tunnels)
                    Depth=FMath::Max(Depth,2.*FMath::Min(K-T.X,T.Y-K));
                return FMath::SmoothStep(-24.,33.,Depth);
            };
            const FSpan Span{A,D,1./D.SizeSquared2D(),Ridge(I),Ridge(J)};
            const auto Lo=Cell(A.X-240.,A.Y-240.),Hi=Cell(A.X+240.,A.Y+240.);
            for(int32 U=Lo.X;U<=Hi.X;++U)
                for(int32 V=Lo.Y;V<=Hi.Y;++V)
                    Nearby.FindOrAdd(FIntPoint(U,V)).Add(Span);
        }
    }
}

double FSolernaGraph::Height(double X,double Y) const
{
    using namespace SolernaLand;
    const double U=Azimuth(X,Y),R=FMath::Sqrt(X*X+Y*Y);
    double Coast=FMath::Lerp(Rim[int32(U)%Samples],Rim[(int32(U)+1)%Samples],U-int32(U));
    double Dist=Coast-R;
    if(Dist < -450.)return -30.;
    const double A=U*(Tau/Samples);
    const double Beach=100.+50.*FMath::Cos(20.*A-.5)+18.*FMath::Sin(55.*A+1.);
    const double H=R<6580.?2200.-1750.*FMath::Pow(R/6580.,1.65):
                450.*FMath::Max(0.,Dist)/FMath::Max(1.,Coast-6580.);
    const double F=FMath::SmoothStep(0.,1400.,R)*FMath::SmoothStep(0.,1000.,Dist);
    const double Rough=(.60+FMath::SmoothStep(400.,1100.,H));
    double Z=H+F*Rough*(74.*FMath::Sin(X*.0032+Y*.001)*FMath::Cos(Y*.0021-X*.001)+
                51.*FMath::Cos(X*.006+Y*.002)*FMath::Sin(Y*.007)+
                14.*FMath::Sin(.014*X-.009*Y)*FMath::Cos(.019*Y)+
                4.*FMath::Sin(.045*X)*FMath::Cos(.064*Y)+
                1.1*FMath::Cos(.147*X+.076*Y)*FMath::Sin(.172*Y));
    Z=FMath::Min(Z,2198.-R*.018);
    if(Dist<250.)Z=FMath::Max(Z,(Dist+Beach)*.043);
    if(Dist < -Beach)Z=FMath::Max(-30.,(Dist+Beach)*.22);
    if(const auto* Bin=Nearby.Find(Cell(X,Y)))
    {
        double Best=214.*214.,Surface=Z,Bore=0.;
        for(const auto& S:*Bin)
        {
            const double DX=X-S.A.X,DY=Y-S.A.Y;
            const double T=FMath::Clamp((DX*S.D.X+DY*S.D.Y)*S.Inv,0.,1.);
            const double D2=FMath::Square(DX-T*S.D.X)+FMath::Square(DY-T*S.D.Y);
            if(D2<Best){ Best=D2;Surface=S.A.Z+T*S.D.Z-.18;Bore=FMath::Lerp(S.BoreA,S.BoreB,T); }
        }
        const double D=FMath::Sqrt(Best);
        const double Blend=FMath::SmoothStep(6.5,Surface<90.?FMath::Clamp(Beach*.73,34.,110.):200.,D);
        const double Delta=FMath::Max(D-6.5,0.);
        double Tilt=FMath::Clamp((Z-Surface)*(.12+.88*Blend),-.73*Delta,.73*Delta);
        Z=FMath::Lerp(Surface+Tilt,Z,Blend);
        // Let the gallery emerge from an actual headland. The inner bore
        // and the playable shoulder remain clear on both approaches.
        if(Bore>0. && D>9.)
        {
            const double Mass=FMath::SmoothStep(9.,24.,D)*(1.-FMath::SmoothStep(34.,139.,D));
            const double Cliff=28.+5.4*FMath::Sin(X*.094+Y*.051)+4.2*FMath::Cos(.117*Y-X*.012)+1.7*FMath::Sin(.38*Y+.11*X);
            Z+=Bore*Mass*Cliff;
        }
    }
    return Z;
}

namespace SolernaLand
{
static FColor Blend(FColor A,FColor B,double T)
{
    T=FMath::Clamp(T,0.,1.);
    return FColor(uint8(FMath::Lerp(double(A.R),double(B.R),T)),
        uint8(FMath::Lerp(double(A.G),double(B.G),T)),
        uint8(FMath::Lerp(double(A.B),double(B.B),T)));
}

struct FSurface
{
    const FSolernaGraph& G;
    FVector Origin;
    FSolaraMesh Mesh;
    TMap<FIntPoint,int32> Vertices;

    int32 V(int32 X,int32 Y)
    {
        FIntPoint Key(X,Y);
        if(auto* P=Vertices.Find(Key))return *P;
        double H=G.Height(X,Y);
        const double Strata=FMath::Sin(.003*X+.005*Y)*FMath::Cos(.007*Y)+
            .31*FMath::Sin(.051*X)*FMath::Cos(.084*Y)+.19*FMath::Cos(.14*X-.08*Y);
        FColor C=Blend(FColor(68,108,65),FColor(174,176,83),.53+.41*Strata);
        C=Blend(C,FColor(216,189,134),1.-FMath::SmoothStep(2.,12.,H+2.6*Strata));
        C=Blend(C,Blend(FColor(37,80,63),FColor(104,133,80),.5+.4*Strata),FMath::SmoothStep(490.,970.,H));
        const double Snow=H+82.*Strata+27.*FMath::Sin(.022*Y+.009*X);
        C=Blend(C,Blend(FColor(106,100,104),FColor(183,164,138),.45+.41*Strata),FMath::SmoothStep(1280.,1620.,Snow));
        C=Blend(C,FColor(232,239,248),FMath::SmoothStep(1850.,1990.,Snow));
        int32 I=Mesh.Vertex(FVector(X,Y,H),C,FVector::ZeroVector);
        Vertices.Add(Key,I);
        return I;
    }
    bool Split(int32 X,int32 Y,int32 Size)const
    {
        if(Size<=2)return false;
        const double D=FMath::Max(FMath::Abs(X+Size*.5-Origin.X),FMath::Abs(Y+Size*.5-Origin.Y));
        return D<Size*24.;
    }
    void Quad(int32 X,int32 Y,int32 S)
    {
        int32 T=S/2;
        if(Split(X,Y,S))
        {
            Quad(X,Y,T);Quad(X+T,Y,T);Quad(X+T,Y+T,T);Quad(X,Y+T,T);
            return;
        }
        int32 A=V(X,Y),B=V(X+S,Y),C=V(X+S,Y+S),D=V(X,Y+S);
        bool Top=Split(X,Y-S,S),Right=Split(X+S,Y,S),Down=Split(X,Y+S,S),Left=Split(X-S,Y,S);
        if(!Top&&!Right&&!Down&&!Left)
        {
            Mesh.Face(A,B,C);Mesh.Face(A,C,D);
            return;
        }
        // Stitch every T-junction to the finer side of the same survey.
        int32 M=V(X+T,Y+T);
        auto Side=[&](int32 I,int32 J,int32 U,int32 W,bool Half)
        {
            if(Half){int32 K=V(U,W);Mesh.Face(M,I,K);Mesh.Face(M,K,J);}
            else Mesh.Face(M,I,J);
        };
        Side(A,B,X+T,Y,Top);Side(B,C,X+S,Y+T,Right);
        Side(C,D,X+T,Y+S,Down);Side(D,A,X,Y+T,Left);
    }
    FSolaraMesh Build()
    {
        for(int32 X=-16384;X<16384;X+=128)
            for(int32 Y=-16384;Y<16384;Y+=128)
            {
                if(double(X)*X+double(Y)*Y<15600.*15600.)Quad(X,Y,128);
            }
        for(int32 I=0;I<Mesh.Indices.Num();I+=3)
        {
            const int32 A=Mesh.Indices[I],B=Mesh.Indices[I+2],C=Mesh.Indices[I+1];
            FVector N=FVector::CrossProduct(Mesh.Positions[B]-Mesh.Positions[A],Mesh.Positions[C]-Mesh.Positions[A]).GetSafeNormal();
            Mesh.Normals[A]+=N;Mesh.Normals[B]+=N;Mesh.Normals[C]+=N;
        }
        // Half-precision UVs lose the gravel texture at island scale.
        // Rebase by whole repeats near the camera to keep grain stable.
        const FVector2D Local(FMath::FloorToInt32((Origin.X+.36*Origin.Z)/5.12),FMath::FloorToInt32((Origin.Y+.59*Origin.Z)/5.12));
        for(int32 I=0;I<Mesh.Normals.Num();++I)
        {
            Mesh.UV[I]+=Mesh.UVBase-Local;
            auto& N=Mesh.Normals[I];N.Normalize();
            if(N.Z<.94)Mesh.Colours[I]=Blend(Mesh.Colours[I],FColor(122,113,103),(.94-N.Z)*3.3);
        }
        return MoveTemp(Mesh);
    }
};

static void Ocean(FSolaraMesh& Sea,const FSolernaGraph& G)
{
    // Shallow, turquoise fringe, a narrow surf line and deep offshore water.
    const double Rings[]={-700.,-240.,-90.,-22.,-6.,0.,5.,11.,17.,35.,75.,170.,400.,980.,2600.,19000.,92000.};
    const FColor C[]={{37,156,164},{38,173,179},{56,192,185},{80,204,191},{159,227,208},{224,251,236},{158,230,214},
        {109,213,202},{133,223,214},{48,187,186},{26,165,177},{22,141,167},{18,122,165},{13,103,148},{15,83,136},{20,76,122},{49,98,143}};
    const int32 Count=UE_ARRAY_COUNT(Rings);
    for(int32 I=0;I<=Samples;I+=4)
    {
        const double A=I*(Tau/Samples);
        for(int32 J=0;J<Count;++J)
        {
            double R=G.Rim[I%Samples]+100.+50.*FMath::Cos(20.*A-.5)+18.*FMath::Sin(55.*A+1.)+Rings[J];
            double Wave=FMath::Sin(I*.43+J)*FMath::Cos(.234*I+1.3*J);
            FVector P(-R*FMath::Sin(A),R*FMath::Cos(A),J>13?0.:Wave*.25);
            int32 K=Sea.Vertex(P,Blend(C[J],FColor(195,244,247),FMath::Max(Wave,0.)*.12));
            if(I&&J){Sea.Face(K-Count-1,K-Count,K);Sea.Face(K-Count-1,K,K-1);}
        }
    }
}
}

struct FSolernaView
{
    TMap<int32,int32> Loaded;
    FVector Last=FVector(1.e9),Centre=FVector(1.e9);
    TFuture<FSolaraMesh> Pending;
    bool First=true;
};

void ADrivPawn::StreamIsland()
{
    auto& S=*Island;
    const auto G=S.Map;
    S.Marker=LaneAt(Metres)*.01;
    if(!S.View)S.View=MakeShared<FSolernaView>();
    auto& V=*S.View;
    if(V.First)
    {
        FSolaraMesh Base;
        SolernaLand::Ocean(Base,*G);
        for(const auto& Ex:G->Exits)
        {
            const FVector P=G->Point(Ex[0],0)*.01+FVector::UpVector*.008;
            int32 A=Base.Vertex(P,FColor(79,84,92));
            for(int32 I=0;I<=36;++I)
            {
                double U=I*UE_PI/18.;
                int32 B=Base.Vertex(P+FVector(9.9*FMath::Cos(U),9.9*FMath::Sin(U),-.02),FColor(88,92,99));
                if(I)Base.Face(A,B-1,B);
            }
        }
        Base.Submit(Autumn,0,PaintMat);
    }
    if(V.Pending.IsReady())
    {
        V.Pending.Get().Submit(Land,0,RockMat);
        V.Pending=TFuture<FSolaraMesh>();
    }
    const FVector Here=S.Marker;
    const double ToGround=(V.Centre-Here).Size2D();
    if(ToGround>56. && (!V.Pending.IsValid()||ToGround>105.))
    {
        V.Centre=Here;
        auto Make=[G,Here](){SolernaLand::FSurface Surface{*G,Here,{},{}};return Surface.Build();};
        if(ToGround>105.)
        {
            V.Pending=TFuture<FSolaraMesh>();
            Make().Submit(Land,0,RockMat);
        }
        else V.Pending=Async(EAsyncExecution::ThreadPool,MoveTemp(Make));
    }
    if((V.Last-Here).Size2D()<62.)return;
    V.First=false;V.Last=Here;
    TSet<int32> Slots;
    for(auto It=V.Loaded.CreateIterator();It;++It)
    {
        if((G->Tiles[It.Key()].Centre-Here).Size2D()>1220.)
        {
            Tiles[It.Value()]->ClearAllMeshSections();
            It.RemoveCurrent();
        }
        else Slots.Add(It.Value());
    }
    for(int32 I=0;I<G->Tiles.Num();++I)
    {
        const auto& Tile=G->Tiles[I];
        if((Tile.Centre-Here).Size2D()>1080.||V.Loaded.Contains(I))continue;
        int32 Slot=0;while(Slots.Contains(Slot))++Slot;
        if(!Tiles.IsValidIndex(Slot))
        {
            auto* Part=NewObject<UProceduralMeshComponent>(this);
            Part->SetupAttachment(GetRootComponent());Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);Part->RegisterComponent();Tiles.Add(Part);
        }
        const auto& E=G->Edges[Tile.Index];
        FSolaraMesh Road,Art;
        int32 Seed=Tile.Index+1==G->Tours[2].Way.Last()?1:Tile.Index+37;
        BuildSolernaPavement(Road,Art,E.P,Tile.First,Tile.Last,E.Kind,Seed,E.Tunnels,Session.bGravel);
        BuildSolernaDecor(Art,E.P,Tile.First,Tile.Last,E.Kind,Seed,E.Tunnels,[&](int32 J,double Lateral)
        {
            const FVector P=E.P[J]*.01+SolaraRoad::RightAt(E.P,J)*Lateral;
            return G->Height(P.X,P.Y);
        });
        Road.Submit(Tiles[Slot],0,RockMat);
        Art.Submit(Tiles[Slot],1,PaintMat);
        Slots.Add(Slot);
        V.Loaded.Add(I,Slot);
    }
}
