// Included by FlandersWorld.inl after SpainPlaces.inl. Geometry lives only
// for the current streaming window. All decisions use absolute station.
#include "FlandersArtCore.inl"
#include "FlandersArtMarkt.inl"
#include "FlandersArtRace.inl"

namespace DrivFlanders::Art
{
static void Plaque(Gfx& G,const Frame& F,int Side,const FString& Name,bool Summit,C Loop)
{
    const V N=(-F.X-F.Y*(.32*Side)).GetSafeNormal(),Y=V::CrossProduct(N,Up);
    const V Base=F.Edge(Side,1.63),P=Base+Up*2.36;
    const C Paint=Summit?Ink:Snow;
    const double W=FMath::Clamp(.134*Name.Len(),1.14,1.77);
    for(int I:{-1,1})Shaft(G,Base+Y*(I*.68*W)-Up*.58,P+Y*(I*.68*W),.043,.045,Steel);
    G.Box(P,N*.068,Y*W,Up*.427,Paint);
    G.Box(P+Up*.487,N*.069,Y*W,Up*.093,Summit?Sun:Loop);
    Label(G,P+N*.081,Y,N,Name,W*1.83,.425,Summit?Snow:Ink);
    for(int I:{-1,1})Face(G,P+N*.08+Up*.487+Y*(I*W*.86),Y*.068,Up*.068,N,Snow);
}

static void LoopSign(Gfx& G,const Frame& F,C Loop)
{
    const V P=F.Edge(1,.68)+Up*1.61,N=-F.X,Y=F.Y;
    Shaft(G,P-Up*2.14,P,.036,.034,Steel);
    G.Box(P,N*.042,Y*.272,Up*.303,Snow);
    Face(G,P+N*.046-Up*.221,Y*.258,Up*.064,N,Ink);
    Label(G,P+N*.049-Up*.221,Y,N,TEXT("RVV"),.423,.092,Snow);
    const V A=P+N*.047;
    Face(G,A+Up*.016,Up*.123,Y*.056,N,Loop);
    G.Tri(A-Y*.176+Up*.089,A+Y*.176+Up*.089,A+Up*.259,Loop,N);
}

static void Castle(Gfx& G,V O,V N,V Y)
{
    Ridge(G,O,Y,N,6.13,14.41,9.61,4.73,Tone(0xe3cfa6),Slate);
    for(int J=-4;J<=4;++J)
    {
        const V P=O+N*6.19+Y*(J*2.68);
        if(!J)Arch(G,P,N,Y,1.26,4.35,Oak);
        else Window(G,P+Up*2.41,N,Y,.79,1.38,false);
        Window(G,P+Up*6.82,N,Y,.79,1.36,false);
    }
    const V Cornice=O+N*6.21+Up*9.76;
    G.Tri(Cornice-Y*5.68,Cornice+Y*5.68,Cornice+Up*3.35,Sand,N);
    for(int J=-2;J<=2;++J)
        Shaft(G,O+Y*(J*2.51)+N*7.23-Up*.53,Cornice+Y*(J*2.51)+N*1.02,.328,.29,Snow,8);
    G.Box(Cornice,Y*5.76,N*1.62,Up*.266,Sand);
}

static void Memorial(Gfx& G,V O,V N,V Y)
{
    G.Box(O+Up*.244,N*1.28,Y*1.26,Up*.488,Slate);
    G.Box(O+Up*1.14,N*.68,Y*.6,Up*.74,Steel);
    G.Box(O+Up*1.91,N*.76,Y*.72,Up*.081,Sand);
    Face(G,O+N*.692+Up*1.16,Y*.48,Up*.372,N,Ink);
    for(int J=0;J<3;++J)Face(G,O+N*.707+Up*(1.23+J*.083),Y*(.35-.05*J),Up*.015,N,Sand);
    Shaft(G,O+Up*1.98,O+Up*3.32,.453,.267,Tone(0x576f65),8,true);
    Shaft(G,O+Up*3.32,O+Up*3.78,.181,.212,Tone(0x50625a),8,true);
}

// Test the oriented footprint against nearby bends before filling terraces.
// This avoids clipping through the next street at very tight village turns.
static bool ClearPlot(const TArray<V>& Path,double S,V O,V N,V Y,double D,double W,double Buffer)
{
    // France also places houses here, without a Flanders course.
    if(Drawing && !Drawing->Pavement.Clear(O.X,O.Y,O.Z,D,W,N.X,N.Y))return false;
    const int Count=Path.Num()-1;
    for(int J=-33;J<=33;++J)
    {
        const V Delta=Path[(int(S*.5)+J+Count)%Count]*.01-O;
        if(FMath::Abs(Delta.Z)>9.)continue;
        if(FMath::Abs(V::DotProduct(Delta,N))<D+Buffer && FMath::Abs(V::DotProduct(Delta,Y))<W+Buffer)return false;
    }
    return true;
}

static void Landmarks(Gfx& G,const TArray<V>& Path,double Start,double Finish,C Loop)
{
    for(const auto& Item:Places())
    {
        const auto& Kind=Item.Type;
        const double S=Item.S;
        if(S>=Finish)continue;
        const int Side=Item.Side<0.?-1:1;
        const double Lateral=FMath::Abs(Item.Side);
        if(Kind==TEXT("street"))
        {
            constexpr double Step=7.74;
            const double Last=S+FMath::Min(10000.,FCString::Atod(*Item.Name));
            if(Last<=Start)continue;
            const int First=FMath::Max(0,int(std::floor((Start-S)/Step)));
            for(double T=S+Step*(First+.5);T<Finish && T<Last;T+=Step)
            {
                if(T<Start)continue;
                const Frame F=At(Path,T);
                const V N=F.Y*(-Side),Y=V::CrossProduct(N,Up);
                const int ID=int(T*3.)+4+Side;
                const V O=F.P-N*FMath::Max(Lateral,F.W+7.44+(ID%4)*.148);
                if(!ClearPlot(Path,T,O,N,Y,4.81,3.82,F.W+.4))continue;
                bool Gap=false;
                for(const auto& Other:Places())
                {
                    if(Other.Side*Side<0. || FMath::Abs(Other.S-T)>24. || Other.Type==TEXT("street") ||
                       Other.Type==TEXT("climb") || Other.Type==TEXT("town"))continue;
                    const double Sep=Other.Type==TEXT("crvv")?14.:Other.Type==TEXT("belfry") ||
                             Other.Type==TEXT("church")?21.:9.;
                    if(FMath::Abs(Other.S-T)<Sep && FMath::Abs(FMath::Abs(Other.Side)-Lateral)<17.){Gap=true;break;}
                }
                if(!Gap)House(G,O,N,Y,3.8,ID,FString(),false);
            }
            continue;
        }
        if(S<Start)continue;
        const Frame F=At(Path,S);
        const V N=F.Y*(-Side),Y=V::CrossProduct(N,Up);
        if(Kind==TEXT("climb") || Kind==TEXT("town") || Kind==TEXT("sign") || Kind==TEXT("village"))
        {
            Plaque(G,F,Side,Item.Name,Kind==TEXT("climb"),Loop);
            continue;
        }
        double W=4.14,D=4.75;
        const bool Church=Kind==TEXT("church"),Hall=Kind==TEXT("belfry"),Abbey=Kind==TEXT("abbey");
        const bool Large=Church && Item.Name.Contains(TEXT("Walburga"));
        const bool Whitewashed=Item.Name.Contains(TEXT("Kwaremont")) || Item.Name.Contains(TEXT("Amandus")) ||
            Item.Name.Contains(TEXT("Laurentius")) || Item.Name.Contains(TEXT("Ename"));
        const bool Modern=Kind==TEXT("chapel") && Item.Name.Contains(TEXT("Kerselare"));
        const bool Lookout=Kind==TEXT("windmill") && Item.Name.Contains(TEXT("Hotond"));
        const bool Shop=Kind==TEXT("shop") || Kind==TEXT("cafe") || Kind==TEXT("bar") || Kind==TEXT("bakery");
        if(Church || Hall || Abbey){W=Large?21.:Hall?15.:12.;D=Large?9.1:Hall?7.8:6.;}
        if(Kind==TEXT("crvv")){W=10.3;D=7.62;}
        if(Kind==TEXT("barn")){W=7.3;D=6.;}
        if(Kind==TEXT("castle")){W=14.7;D=8.;}
        if(Kind==TEXT("windmill")){W=9.1;D=4.62;}
        if(Kind==TEXT("muur")){W=5.3;D=7.52;}
        if(Kind==TEXT("chapel")){W=2.15;D=2.95;}
        if(Kind==TEXT("monument")){W=1.44;D=1.4;}
        if(Modern){W=9.;D=9.3;}
        if(Lookout){W=5.6;D=9.;}
        V O=F.P-N*FMath::Max(Lateral,F.W+D+2.74);
        for(int K=0;K<12 && !ClearPlot(Path,S,O,N,Y,D,W,F.W+.47);++K)O-=N*2.21;
        if(!ClearPlot(Path,S,O,N,Y,D,W,F.W+.4))continue;
        if(Church || Hall || Abbey)Gothic(G,O,N,Y,Hall,Large,Abbey,Whitewashed);
        else if(Modern)Kerselare(G,O,N,Y);
        else if(Lookout)Hotond(G,O,N,Y);
        else if(Kind==TEXT("crvv"))Museum(G,O,N,Y);
        else if(Kind==TEXT("muur") || Kind==TEXT("chapel"))Chapel(G,O,N,Y,Kind==TEXT("muur"));
        else if(Kind==TEXT("windmill"))Mill(G,O,N,Y);
        else if(Kind==TEXT("castle"))Castle(G,O,N,Y);
        else if(Kind==TEXT("monument"))Memorial(G,O,N,Y);
        else if(Shop || Kind==TEXT("house") || Kind==TEXT("barn") || Kind==TEXT("farm"))
            House(G,O,N,Y,W,int(S*2.)+3,Shop?Item.Name:FString(),Kind==TEXT("cafe") || Kind==TEXT("bar"),Kind==TEXT("barn"));
    }
}

static void Verge(Gfx& G,V O,V X,V Y,int ID)
{
    const C Leaf=ID%3?Tone(0x778d3c):Tone(0x516832);
    for(int J=0;J<16;++J)
    {
        const V Q=O+X*(J*.21)+Y*(.31+.28*std::sin(J*7.+ID));
        const V Tip=Q+Up*(.203+.13*std::sin(ID+J*1.7))+Y*(.15*std::cos(ID+J));
        G.Tri(Q-X*.053-Up*.19,Q+X*.053-Up*.19,Tip,Multiply(Leaf,.93+.19*std::cos(ID+J*3.)),-Y);
        if((ID+J)%6==0)Face(G,Tip,X*.034,Up*.033,-Y,ID%2?Sun:Snow);
    }
}
}

namespace DrivFlanders
{
static void Scene(DrivAxarquia::Town::Geometry& G,const TArray<FVector>& Path,int32 Begin,int32 End,const FString& Course)
{
    using namespace Art;
    const C Loop=Course==TEXT("rvvblue")?Tone(0x1476e4):Course==TEXT("rvvred")?Red:Sun;
    Landmarks(G,Path,Begin*2.,End*2.,Loop);
    const double Length=2.*(Path.Num()-1);
    if(Begin==0){
        Gate(G,At(Path,24.),Loop);
        // Markt and the shopfronts facing the church. The centre line runs west.
        const Frame Town=At(Path,17.);
        for(int J=0;J<11;++J){
            const V O=Town.P+V(-42.-J*7.83,-29.-J*1.33,-.28);
            if(Drawing->Pavement.Clear(O.X,O.Y,O.Z,3.91+1.5,4.68+1.5))
                House(G,O,V(0.,1.,0.),V(1.,0.,0.),3.91,212+J,FString(),false);
        }
        for(int J=0;J<9;++J){
            const V O=Town.P+V(-39.-J*8.11,31.+J*1.75,-.34);
            if(Drawing->Pavement.Clear(O.X,O.Y,O.Z,4.03+1.5,4.68+1.5))
                House(G,O,V(0.,-1.,0.),V(-1.,0.,0.),4.03,286+J,FString(),false);
        }
    }
    for(int I=Begin;I<End;++I)
    {
        if(I%2)continue;
        const int ID=I/2;
        const double S=I*2.;
        const bool Markt=S<98. || S>Length-174.;
        const bool Centre=Race(S+2.) || Markt;
        const bool Cobble=Stones(S+2.);
        const Frame F=At(Path,S);
        if(!Centre && ID%103==11)LoopSign(G,F,Loop);
        const bool Local=ID%347<5 || (Cobble && ID%39<6);
        if(!Local && !Centre)
        {
            const int Terrain=Drawing->Land[I];
            for(int Side:{-1,1}){
                if(Terrain&(1|(Side>0?16:32)))continue;
                const int Seed=ID+Side;
                if(Seed%3!=0)Verge(G,F.Edge(Side,.34),F.X,F.Y*Side,Seed);
                if(Seed%5==2){
                    const V Root=F.Edge(Side,2.4+.83*std::sin(Seed));
                    if(!Drawing->Pavement.Clear(Root.X,Root.Y,Root.Z,.52,.52))continue;
                    const double H=.37+.19*std::cos(Seed*1.8);
                    DrivAxarquia::Grove::Crown(G,Root+Up*(H*.48),H*1.27,H,Seed,Tone(Seed%2?0x617938:0x859043),6);
                }
            }
            continue;
        }
        const Frame Next=At(Path,FMath::Min(S+4.,Length));
        for(int Side:{-1,1})
        {
            const V N=-F.Y*Side;
            const int Seed=ID*13+Side*5+19;
            const bool Open=!Centre && ((ID/19)%2==(Side+1)/2);
            if(Open || (Path.Num()==40201 && (S<100. || S>Length-100.) && Side<0))continue;
            // Test the entire four-metre spectator row, including flags
            // and the second row. The return leg shares part of the Markt.
            const V A=F.Edge(Side,.34),B=Next.Edge(Side,.34);
            const V Plot=(A+B)*.5-N*.84;
            if(!Drawing->Pavement.Clear(Plot.X,Plot.Y,Plot.Z,1.36,2.64,N.X,N.Y,I))continue;
            if(Centre)Fence(G,A,B,N,ID/2+(Side+1));
            const int Count=Centre?4+(Seed%2):2;
            for(int J=0;J<Count;++J)
            {
                const int K=Seed+J*7;
                const double P=S+(J+.46+.084*std::sin(K*1.15))*4./Count;
                if(P>=Length || P<1.62 || P>Length-1.62)continue;
                const Frame Row=At(Path,P);
                const V Look=(-Row.X*(.22+.16*std::cos(K))-Row.Y*Side).GetSafeNormal();
                const V Crowd=Row.Edge(Side,.925+.115*std::sin(K*4.8));
                Fan(G,Crowd,Look,K,false);
                if(Centre && K%3==1 && Seed%6!=1)Fan(G,Crowd+Row.Y*(Side*.695)+Row.X*.28,Look,K+32,true);
            }
            if(Seed%7==1 || (Centre && Seed%5==2))
            {
                const V Base=F.Edge(Side,1.98),Top=Base+Up*(3.29+.31*(Seed%5))+N*.78;
                Shaft(G,Base-Up*.27,Top,.027,.017,Steel);
                Flag(G,Top,(N-F.X*.29).GetSafeNormal(),1.13+.29*(Seed%4),Seed,Seed%4==0);
            }
            if(Centre && Seed%4==0)Feather(G,F.Edge(Side,1.78),F.X,N,Seed);
            if(Centre && !Markt && Seed%31==0 && !(Path.Num()==57901 && S>53950. && S<54280.))
            {
                const V Base=F.Edge(Side,6.11);
                if(ClearPlot(Path,S,Base,N,F.X,3.18,3.18,F.W+.33))Marquee(G,Base,N,F.X);
            }
        }
    }
}
}
