// Position and gradient are shared across the 180 m mesh batches. A tile owns
// its four original surveyed elevations, but the shading belongs to the land.
struct FOsloTerrain
{
    struct Corner {
        V Normal=V::ZeroVector,Colour=V::ZeroVector;
        double Weight=0.;
    };
    TMap<FIntPoint,Corner> Corners;
    static FIntPoint Key(const V& Q){
        return FIntPoint(FMath::RoundToInt(10.*Q.X),FMath::RoundToInt(10.*Q.Y));
    }
    static void Points(const Prop& A,V (&Q)[4]){
        Q[0]=A.P;
        Q[1]=V(A.P.X+A.Yaw,A.P.Y,A.A);
        Q[2]=V(A.P.X+A.Yaw,A.P.Y+A.Yaw,A.B);
        Q[3]=V(A.P.X,A.P.Y+A.Yaw,A.C);
    }
    explicit FOsloTerrain(const TArray<Prop>& Scene){
        constexpr uint32 Meadow[]={0x718947,0x3a5940,0x99a34f,0x60853d,0x75984a,
                                   0x87a951,0xcdb681,0x467a89,0x7c904f,0x667b50,0x879846};
        for(const auto& A:Scene){
            if(A.Kind!=19)continue;
            const int Kind=FMath::Clamp(FCString::Atoi(*A.Label),0,10);
            if(Kind==7)continue;
            V Q[4]; Points(A,Q);
            const Tint Green=Col(Meadow[Kind]);
            const V Colour(Green.R,Green.G,Green.B);
            for(int I=0;I<4;I++){
                Corner& C=Corners.FindOrAdd(Key(Q[I]));
                const V N=V::CrossProduct(Q[(I+1)%4]-Q[I],Q[(I+3)%4]-Q[I]).GetSafeNormal();
                C.Normal+=N;
                C.Colour+=Colour;
                C.Weight+=1.;
            }
        }
        for(auto& It:Corners){
            Corner& C=It.Value;
            C.Normal=C.Normal.GetSafeNormal(1.e-6,Z);
            const double X=It.Key.X*.1,Y=It.Key.Y*.1;
            const double Grove=.050*std::sin(.019*X-.042*Y)+.037*std::cos(.032*X+.064*Y);
            const double Grain=.034*std::cos(.213*X-.135*Y)+.025*std::sin(.163*X+.311*Y);
            const double Stone=FMath::SmoothStep(.15,.54,1.-C.Normal.Z);
            C.Colour=FMath::Lerp(C.Colour/C.Weight,V(112.,109.,98.),Stone)*(.985+Grove+Grain);
        }
    }
    void Draw(Batch& Soil,const Prop& A)const{
        if(A.Label==TEXT("7")){tile(Soil,A);return;}
        V Q[4];Points(A,Q);
        const double U=std::floor(A.P.X/5.12),W=std::floor(A.P.Y/5.12);
        const int Base=Soil.P.Num();
        for(const V& P:Q){
            const Corner* C=Corners.Find(Key(P));
            const V Colour=C?C->Colour:V(92.,121.,66.);
            Soil.Vertex(P,C?C->Normal:Z,Tint(uint8(Colour.X),uint8(Colour.Y),uint8(Colour.Z),0),
                        FVector2D(P.X/5.12-U,P.Y/5.12-W));
        }
        Soil.Face(Base,Base+1,Base+2);
        Soil.Face(Base,Base+2,Base+3);
    }
};

// Side streets start flush with the main road and taper over the shoulder.
// The return faces close the cut on downhill plots.
static void OsloSideStreet(Batch& B,const Prop& A,const FOsloFrame& F)
{
    const V Side=Dir(A.Yaw);
    const double S=V::DotProduct(Side,F.Y)>0.?1.:-1.;
    const V Outer=V::CrossProduct(Z,Side)*(A.B*.50),Entry=F.X*(-.65*S*A.B);
    const V First=A.P+F.Y*(S*.21)-Z*.007,Last=A.P+Side*A.A+Z*A.C;
    auto Edge=[&](double T,double D){
        return FMath::Lerp(First,Last,T)+FMath::Lerp(Entry,Outer,FMath::SmoothStep(0.,.3,T))*D;
    };
    for(int J=0;J<4;J++){
        const double T=.25*J,U=.25*(J+1);
        B.Quad(Edge(T,-1.),Edge(U,-1.),Edge(U,1.),Edge(T,1.),Col(0x54575b));
        for(double K:{-1.,1.}){
            const V L=Edge(T,K),R=Edge(U,K);
            B.Quad(L,R,Edge(U,K*1.12)-Z*.048,Edge(T,K*1.12)-Z*.048,Col(0x908878));
            const V H=Z*FMath::Min(11.,3.+std::abs(A.C));
            const V P=Edge(T,K*1.12)-Z*.048,Q=Edge(U,K*1.12)-Z*.048;
            if(K>0.)B.Quad(Q,P,P-H,Q-H,Col(0x666c50));
            else B.Quad(P,Q,Q-H,P-H,Col(0x666c50));
        }
    }
    const V EndL=Edge(1.,-1.12)-Z*.047,EndR=Edge(1.,1.12)-Z*.047;
    B.Quad(EndL-Z*8.,EndR-Z*8.,EndR,EndL,Col(0x6e754d));
    if(A.A>7. && A.B>=4.2){
        const double U=2.15/A.A;
        for(int I=0;I<4;I++){
            const double D=.11+.204*I;
            B.Tri(Edge(U,D-.084)+Z*.021,Edge(U+.38/A.A,D)+Z*.021,Edge(U,D+.084)+Z*.021,Col(0xe6e3d7));
        }
    }
}
