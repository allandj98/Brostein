// DVG1. Tree points/rows and planted parcels are anchored in the same
// projected map as the town shells. Near details follow 160 m road tiles.
namespace DrivAxarquia
{
namespace Grove
{
using namespace Town;
static V Heading(double A){return V(FMath::Cos(A),FMath::Sin(A),0.);}

static void Timber(Geometry& G,V A,V B,double L,double H,C Shade,C Sun,int32 M=5)
{
    for(int32 J=0;J<M;++J){
        const V D=Heading(J*UE_TWO_PI/M),E=Heading((J+1)*UE_TWO_PI/M);
        G.Quad(A+D*L,A+E*L,B+E*H,B+D*H,D+E,Shade,Sun);
    }
}

// Irregular lower lip, shoulder and crest. Vary the crown depth independently
// of width, so the silhouette of an umbrella pine differs from a fruit tree.
static void Crown(Geometry& G,V O,double W,double H,double A,C Base,int32 M)
{
    const C Mid=Multiply(Base,.81),Dark=Multiply(Base,.60);
    auto Low=[&](int32 J){
        const double B=A+J*UE_TWO_PI/M;
        return O+Heading(B)*(W*(.77+.10*FMath::Sin(5.*B)))+Z*(H*(-.42+.15*FMath::Cos(3.*B)));
    };
    auto High=[&](int32 J){
        const double B=A+J*UE_TWO_PI/M;
        return O+Heading(B)*(W*(.88+.14*FMath::Cos(3.*B)))+Z*(H*(.30+.14*FMath::Sin(4.*B)));
    };
    for(int32 J=0;J<M;++J){
        const V L=Low(J),R=Low(J+1),U=High(J),T=High(J+1);
        G.Tri(O-Z*(H*.86),R,L,Dark,-Z);
        G.Quad(L,R,T,U,(L+R)*.5-O+Z*(H*.43),Mid,Base);
        G.Tri(U,T,O+Z*H,Multiply(Base,1.+.09*FMath::Sin(A+J)),Z);
    }
}

static void Palm(Geometry& G,V P,double S,double A)
{
    const double H=(8.6+1.4*FMath::Sin(5.*A))*S;
    const V Lean=Heading(A)*(.45*S);
    const V Tip=P+Z*H+Lean;
    for(int32 J=0;J<7;++J){
        auto Centre=[&](double T){return P+Z*(T*(H+.35)-.35)+Lean*(T*T);};
        const double F=J/7.,B=(J+1)/7.;
        Timber(G,Centre(F),Centre(B),S*(.205+.062*F+.18*(J==0)),S*(.18+.061*F),
               Tone(0x705039),Tone(0xBC9871),7);
    }
    Crown(G,Tip-Z*(S*.57),.56*S,.87*S,A,Tone(0xA3713A),7);
    // Two-sided folded leaves, bent in three segments. Lower tiers turn
    // downwards and older fronds tip out to ochre instead of neon green.
    for(int32 J=0;J<14;++J){
        const double B=A+J*2.39996,T=J/13.;
        const V Along=Heading(B),Side=V::CrossProduct(Along,Z);
        const double Length=(2.35+.8*FMath::Sin(T*3.)+.36*FMath::Cos(3.*B))*S;
        const C Base=Tone(J<3?0x858837:J<9?0x44752A:0x80A336);
        auto Stalk=[&](double F){
            return Tip+Along*(F*Length)+Side*(.28*S*F*F*FMath::Sin(3.*B))
                   +Z*(S*(F*(2.1+2.35*T)-F*F*(3.9-1.58*T)));
        };
        // Keep the folded leaf for the distant silhouette. The outer
        // pinnae split into individual pointed leaflets on the sun side.
        if(J%2==0 && G.P.Num()<96000){
            for(int32 K=0;K<7;++K){
                const double F=.33+.081*K;
                const double Width=S*(.018+.36*FMath::Sin(F*UE_PI));
                const V Centre=Stalk(F);
                for(int32 Sig:{-1,1}){
                    const V BasePoint=Centre+(Side*Sig-Z*.56-Along*.32)*(.77*Width);
                    const V LeafEnd=BasePoint+Along*(.24*S)+(Side*Sig-Z*(.78+.16*FMath::Cos(K+B)))*Width;
                    G.Tri(BasePoint-Along*(.105*S),BasePoint+Along*(.107*S),LeafEnd,
                          Multiply(Base,.86+.23*FMath::Cos(K*1.52+B)),Z);
                }
            }
        }
        for(int32 K=0;K<3;++K){
            const double F=K/3.,L=(K+1)/3.;
            for(int32 Sig:{-1,1}){
                auto Lip=[&](double X){
                    const double W=S*(.018+.36*FMath::Sin(X*3.14159265));
                    return Stalk(X)+(Side*Sig-Z*.56-Along*.32)*W;
                };
                const V U=Stalk(F),R=Stalk(L),D=Lip(L),E=Lip(F);
                const C Bright=Multiply(Base,Sig==-1?1.1:.94);
                const V Face=Z+Along*(2.*L-1.);
                G.Quad(U,R,D,E,Face,Bright,Multiply(Bright,.84));
                G.Quad(U,R,D,E,-Face,Multiply(Bright,.79),Multiply(Bright,.70));
            }
        }
    }
}

static void Canopy(Geometry& G,V P,double S,double A,uint32 Type,bool Far)
{
    const bool Pine=Type==2u;
    const C Green=Tone(Pine?0x416634:Type==4u?0x839152:0x628437);
    const double Habit=.5+.31*FMath::Cos(3.*A)+.19*FMath::Sin(P.X*.19+P.Y*.072);
    const C Base=Multiply(Green,.76+.32*Habit);
    const double H=(Pine?6.8:3.05)*S,W=(Pine?3.48:2.19)*S;
    const V O=P+Z*H+Heading(A)*(.28*S);
    Timber(G,P-Z*(.9*S),O-Z*(H*.14),S*(Pine?.35:.25),.14*S,Tone(0x614531),Tone(0x8A6B4E),Far?3:6);
    if(Far){Crown(G,O,W*1.24,H*(Pine?.35:.71),A,Base,4);return;}
    for(int32 J=0;J<3;++J){
        const double B=A+J*UE_TWO_PI/3.;
        const V Cluster=O+Heading(B)*(W*.45)+Z*(H*(.058*J-.06));
        Timber(G,O-Z*(H*.47),Cluster,.115*S,.065*S,Tone(0x684732),Tone(0x966F50),4);
        Crown(G,Cluster,W*.68,H*(Pine?.235:.52),B,Multiply(Base,.9+.105*J),6);
        if(G.P.Num()<84000){
            const V Twig=Cluster+Heading(B+.39)*(W*.38)+Z*(H*(Pine?.13:.24));
            Crown(G,Twig,W*(.27+Habit*.07),H*(Pine?.119:.27),B+1.33,Multiply(Base,1.04+.065*J),5);
            if(Type==3u && S>.86 && Habit>.52){
                for(int32 K=0;K<3;++K){
                    const V Peel=Cluster+Heading(B+.58*(K-1))*(W*.60)+Z*(.23*S*FMath::Cos(K+B));
                    Crown(G,Peel,.070*S,.074*S,B+K,Tone(K==1?0xEA8822:0xFFAF2F),4);
                }
            }
        }
    }
}

static void Beach(Geometry& G,V P,double S,double A)
{
    const V Top=P+Z*(2.22*S);
    const C White=Tone(0xFAEED2);
    const C Band=Tone(A<1.35?0x298497:A<2.4?0xD2713E:0xBE9C5D);
    Timber(G,P-Z*.4,Top,.042,.038,Tone(0xB59B77),White,5);
    for(int32 K=0;K<10;++K){
        const V U=Top+Heading(A+K*UE_TWO_PI/10.)*S-Z*(.41*S);
        const V B=Top+Heading(A+(K+1)*UE_TWO_PI/10.)*S-Z*(.41*S);
        const C Ink=K%2?White:Band;
        G.Tri(Top,U,B,Ink,Z);
        G.Tri(Top,U,B,Multiply(Ink,.84),-Z);
        G.Quad(U,B,B-Z*.12,U-Z*.12,(U+B)*.5-Top+Z*(.41*S),Ink,Ink);
    }
    const V Long=Heading(.18*FMath::Cos(A)),Right=V::CrossProduct(Long,Z);
    for(int32 K:{-1,1}){
        const V Q=P+Right*(K*.72)+Z*.25-Long*.32;
        G.Box(Q,Right*.32,Long*.86,Z*.05,White);
        G.Box(Q+Z*.067,Right*.286,Long*.80,Z*.02,Band);
        for(int32 J:{-1,1})G.Box(Q+Long*(.68*J)-Z*.16,Right*.29,Long*.024,Z*.19,White);
    }
}

// W546706095. Leave the entrance and the main carriageway open. The sign
// faces the approach, with the reception on the right of the service lane.
static void Camp(Geometry& G,V O,V Forward,const uint8* Sign,uint32 N,uint32 M)
{
    const V R=V::CrossProduct(Forward,Z);
    const C Ivory=Tone(0xF5E7C8),Pine=Tone(0x1E5944),Blue=Tone(0x265386),Roof=Tone(0xB36442);
    // The outbound driveway is upstream of the entrance. Reception sits
    // between the two lanes, with the sign facing riders from the north.
    const V Front=(-R*.76-Forward*.66).GetSafeNormal(),A=V::CrossProduct(Front,Z);
    const V Board=O+R*5.12+Z*3.44;
    for(int32 S:{-1,1})G.Box(Board+A*(2.82*S)-Z*1.67,A*.138,Front*.14,Z*2.54,Pine);
    G.Box(Board,A*3.44,Front*.12,Z*.68,Ivory);
    G.Panel(Board+Front*.133,A*3.35,Z*.59,Front,Pine,Pine);
    Lettering(G,Board+Front*.133,Front,6.55,.059,Sign,N/4u,Ivory);
    G.Box(Board+Z*.74,A*3.59,Front*.35,Z*.09,Roof);
    const V Cabin=O-R*6.4+Forward*3.8;
    G.Box(Cabin+Z*1.15,R*2.88,Forward*3.39,Z*1.98,Tone(0xDBCE9B));
    G.Box(Cabin-Z*.24,R*2.91,Forward*3.42,Z*.91,Tone(0xB79979));
    for(int32 S:{-1,1}){
        const V Wall=Cabin-Forward*3.416+R*(S*1.36);
        G.Panel(Wall+Z*1.72,R*.94,Z*.78,-Forward,Pine,Pine);
        G.Panel(Wall+Z*1.72-Forward*.02,R*.82,Z*.65,-Forward,Tone(0x354951),Tone(0x679498));
        G.Box(Wall+Z*1.72-Forward*.045,R*.036,Forward*.035,Z*.64,Ivory);
        const V Window=Cabin+R*2.903+Forward*(S*1.62)+Z*1.68;
        G.Panel(Window,Forward*1.34,Z*.81,R,Pine,Pine);
        G.Panel(Window+R*.016,Forward*1.2,Z*.68,R,Tone(0x31454A),Tone(0x628992));
        G.Box(Window+R*.04,Forward*.05,R*.03,Z*.68,Ivory);
    }
    const V Label=Cabin-Forward*3.48+Z*2.82;
    G.Panel(Label,R*1.55,Z*.246,-Forward,Blue,Blue);
    Lettering(G,Label,-Forward,2.92,.036,Sign+N,M/4u,Ivory);
    G.Box(Cabin+Z*3.15,R*3.33,Forward*3.88,Z*.084,Ivory);
    const V Centre=Cabin+Z*3.23;
    for(int32 S:{-1,1}){
        auto Top=[&](int32 I,int32 J){return Centre+R*(3.35*I)+Forward*(3.9*J);};
        const V Apex=Centre+Z*1.47;
        G.Tri(Top(S,-1),Top(S,1),Apex,Roof,Z);
        G.Tri(Top(-1,S),Top(1,S),Apex,Multiply(Roof,.94),Z);
        G.Box(O+R*(S*3.)+Z*.32,R*.19,Forward*.2,Z*.86,Ivory);
        G.Box(O+R*(S*3.)+Z*1.22,R*.24,Forward*.24,Z*.07,Pine);
    }
    const V Tree=O+R*9.6+Forward*6.4;
    Timber(G,Tree-Z*1.8,Tree+Z*13.6,.35,.09,Tone(0x68523D),Tone(0x906F54),8);
    for(int32 J=0;J<8;++J)
        Crown(G,Tree+Z*(4.8+1.28*J),4.35-.44*J,.95,.68*J,Multiply(Pine,.7+.055*J),9);
    for(int32 S:{-1,1}){
        const V Foot=O+R*(S*3.16)-Forward*1.8;
        Timber(G,Foot-Z*1.2,Foot+Z*3.5,.075,.062,Tone(0x66382e),Tone(0x754338));
        Crown(G,Foot+Z*3.61,.235,.254,0.,Ivory,8);
    }
    const V Pole=O+R*8.52-Forward*.9;
    Timber(G,Pole-Z*1.4,Pole+Z*6.84,.06,.041,Tone(0x75777a),Ivory);
    for(int32 J=0;J<5;++J){
        auto Flag=[&](int32 U,int32 K){
            return Pole+R*(U*.32)+Forward*(.19*FMath::Sin(1.7*U))+Z*(6.81-.26*K-.027*U);
        };
        for(int32 K=0;K<4;++K){
            const C Band=Tone((K==0 || K==3)?0xbd322a:0xffc431);
            G.Quad(Flag(J,K),Flag(J+1,K),Flag(J+1,K+1),Flag(J,K+1),-Forward,Band,Band);
        }
    }
    // Raised striped boom. Never stretches over the through road.
    for(int32 J=0;J<8;++J)
        G.Box(O+R*2.72+Z*(1.12+.41*J),R*.052,Forward*.062,Z*.205,J%2?Ivory:Tone(0xD33F36));
}

static bool Add(Geometry& G,const uint8* Q,bool Far,const uint8* Sign=nullptr,uint32 N=0,uint32 M=0)
{
    const uint32 Kind=U32(Q);
    const V O=Point(Q+4);
    const double S=Number(Q+16),A=Number(Q+20);
    if(!Bounded(O) || !(S>=.5 && S<=1.5 && A>=-3.15 && A<6.29))return false;
    switch(Kind)
    {
        case 1: if(Far)return false;Palm(G,O,S,A);break;
        case 2:case 3:case 4: Canopy(G,O,S,A,Kind,Far);break;
        case 5:
            if(Far)return false;
            Crown(G,O+Z*(.31*S),1.39*S,.81*S,A,Tone(A<3.2?0x778B3F:0x948642),6);
            Crown(G,O+Heading(A)*(.84*S)+Z*(.17*S),.82*S,.59*S,A,Tone(0x9EA357),5);
            if(A>4.6){
                for(int32 J=0;J<4;++J){
                    const V Petals=O+(Heading(A+J*1.57)*.54+Z*(.95+.07*(J%2)))*S;
                    Crown(G,Petals,.179*S,.153*S,A,Tone(A>5.6?0xF3E1BC:0xE47E88),4);
                }
            }
            break;
        case 6: if(Far)return false;Beach(G,O,S,A);break;
        case 7: if(!Sign || !Far)return false;Camp(G,O,Heading(A),Sign,N,M);break;
        default:return false;
    }
    return true;
}
} // namespace Grove

static bool LoadGreen(const FString& Course,TArray<uint8>& Bytes,int32 Tiles,bool Split,
                      UProceduralMeshComponent* Surface,UMaterialInterface* Paint)
{
    using namespace Town;
    if(!Surface || !Paint || Tiles<1 || Tiles>3000)return false;
    const FString Name=Course+(Split?TEXT("-green.base"):TEXT("-green.bin"));
    FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData")/Name;
    if(!FPaths::FileExists(File)) File=FPaths::ProjectContentDir()/TEXT("DrivData")/Name;
    const int64 Size=IFileManager::Get().FileSize(*File);
    if(Size<24+4*Tiles || Size>14000000 || !FFileHelper::LoadFileToArray(Bytes,*File) ||
       Bytes.Num()!=Size)return false;
    const uint8* D=Bytes.GetData();
    if(U32(D)!=0x31475644u || U32(D+4)!=uint32(Tiles))return false;
    const uint32 Permanent=U32(D+8),N=U32(D+12),M=U32(D+16);
    const uint32 Header=24u+4u*uint32(Tiles);
    if(Permanent>13000u || N>1020u || M>1020u || (N%4u) || (M%4u) ||
       U32(D+20)!=Header+N+M+24u*Permanent || U32(D+20+4*Tiles)!=uint32(Size))return false;
    for(int32 J=0;J<Tiles;++J){
        const uint32 A=U32(D+20+4*J),B=U32(D+24+4*J);
        if(B>uint32(Size) || A>B || (B-A)%24u || B-A>144u*24u)return false;
    }
    Geometry G;
    const auto Submit=[&](){
        if(G.P.IsEmpty())return;
        auto* Block=NewObject<UProceduralMeshComponent>(Surface->GetOwner());
        Block->SetupAttachment(Surface);
        Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Block->SetCanEverAffectNavigation(false);
        Block->SetCastShadow(false);
        G.Submit(Block,0,Paint);
        Block->RegisterComponent();
    };
    const uint8* Sign=D+Header;
    const uint8* Records=Sign+N+M;
    uint32 Gates=0;
    V Origin(0.,0.,0.);
    for(uint32 J=0;J<Permanent;++J){
        const uint8* Q=Records+24u*J;
        const V PointHere=Point(Q+4);
        if(U32(Q)==7u && ++Gates>1u)return false;
        if((PointHere-Origin).SizeSquared()>1000.*1000. || G.P.Num()>64000)Submit();
        if(G.P.IsEmpty())Origin=PointHere;
        if(!Grove::Add(G,Q,true,Sign,N,M))return false;
    }
    Submit();
    return true;
}

static bool Green(const TArray<uint8>& Bytes,int32 TileIndex,UProceduralMeshComponent* Destination,
                  const FDrivDetailCell* Detail=nullptr)
{
    using namespace Town;
    const uint8* Base=Bytes.GetData();
    if(Bytes.Num()<24 || !Destination || uint32(TileIndex)>=U32(Base+4) ||
        U32(Base+4)>uint32(Bytes.Num()-24)/4u)return false;
    const uint8* D=Detail?Detail->Plants.GetData():Base;
    const uint32 Size=uint32(Detail?Detail->Plants.Num():Bytes.Num());
    const uint32 A=Detail?0u:U32(Base+20+4*TileIndex),B=Detail?Size:U32(Base+24+4*TileIndex);
    if(A>B || B>Size || (B-A)%24u || B-A>144u*24u)return false;
    Geometry G;
    for(uint32 J=A;J<B;J+=24u)
        if(!Grove::Add(G,D+J,false))return false;
    G.Submit(Destination,4,Destination->GetMaterial(0));
    return true;
}
} // namespace DrivAxarquia
