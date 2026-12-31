// Oslo. The same DRIV meshes are compiled against the road graph's transform.
// Local site coordinates below are in the Oslo east/south frame, metres.
// Derived from OSM building outlines, with original facades and level of detail.
namespace Capital47
{
namespace DrivScenery
{
static FColor Paint(uint32 RGB,double Gain=1.){return Multiply(Tone(RGB),Gain);}
static FColor Shade(FColor Tint,double Gain){return Multiply(Tint,Gain);}
static FColor Mix(FColor A,FColor B,double T)
{
    return FColor(uint8(A.R+(B.R-A.R)*T),uint8(A.G+(B.G-A.G)*T),uint8(A.B+(B.B-A.B)*T));
}
// Adapter for Kongsveien's centimetre meshes, drawn without another world load.
struct FBatch
{
    Gfx& Mesh;
    V Base,U,W,H;
    FBatch(Gfx& Target,V Datum,V Axis):Mesh(Target),Base(Datum),U(Axis.GetSafeNormal()),
        W(V::CrossProduct(Up,U).GetSafeNormal()),H(V::CrossProduct(U,W)){}
    V Vec(V D) const {return U*D.X+W*D.Y+H*D.Z;}
    V Position(V P) const {return Base+Vec(P)*.01;}
    int32 Vertex(V P,V N,FColor Tint)
    {
        const int32 Index=Mesh.P.Num();
        Mesh.Vertex(Position(P),Vec(N).GetSafeNormal(),Tint);
        return Index;
    }
    void Face(int32 A,int32 B,int32 D){Mesh.I.Append({A,D,B});}
    void Tri(V A,V B,V D,FColor Tint)
    {
        const V P=Position(A),Q=Position(B),R=Position(D);
        Mesh.Tri(P,Q,R,Tint,V::CrossProduct(Q-P,R-P));
    }
    void Quad(V A,V B,V D,V E,FColor Tint)
    {
        const V P=Position(A),Q=Position(B),R=Position(D),S=Position(E);
        Mesh.Quad(P,Q,R,S,V::CrossProduct(R-P,S-Q),Tint,Tint);
    }
    void Box(V P,V Scale,FColor Tint,V Axis=V::ForwardVector)
    {
        Mesh.Box(Position(P),Vec(Axis)*(.005*Scale.X),Vec(V::CrossProduct(Up,Axis))*(.005*Scale.Y),H*(.005*Scale.Z),Tint);
    }
    void Pole(V A,V B,double R,double T,FColor Tint,int Sides=6,bool Cap=false)
    {
        Shaft(Mesh,Position(A),Position(B),R*.01,T*.01,Tint,Sides,Cap);
    }
};
using FKongBatch=FBatch;
}
namespace KongDrivScenery=DrivScenery;
// The original local mesh names also include Snow, Glass, Steel etc.
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable:4459)
#endif
#if __has_include("Kong/KongDrivOpera.inl")
#include "Kong/KongDrivTram.inl"
#include "Kong/KongDrivNisse.inl"
static void OperaMesh(DrivScenery::FBatch& Batch)
#include "Kong/KongDrivOpera.inl"
static void BarcodeMesh(DrivScenery::FBatch& Batch)
#include "Kong/KongDrivBarcode.inl"
static void LibraryAndMuseum(DrivScenery::FBatch& Batch)
#include "Kong/KongDrivBjorvika.inl"
#else
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivTram.inl"
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivNisse.inl"
static void OperaMesh(DrivScenery::FBatch& Batch)
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivOpera.inl"
static void BarcodeMesh(DrivScenery::FBatch& Batch)
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivBarcode.inl"
static void LibraryAndMuseum(DrivScenery::FBatch& Batch)
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivBjorvika.inl"
#endif
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

static V Along(V Normal){return V::CrossProduct(Normal,Up).GetSafeNormal();}
static void Mast(Gfx& G,V A,V Axis,double Tall,double Wide)
{
    const V Top=A+Up*Tall;
    const V N=Along(Axis);
    Shaft(G,A,Top+Up*.3,.085,.046,Snow,6,true);
    Shaft(G,Top+Up*.24,Top+Up*.44,.105,.07,Sun,6,true);
    auto P=[&](double X,double Y){return Top+(Axis*X-Up*(Y+X*X*.09)+N*(.083*X*std::sin(8.*X+Y*3.)))*(Wide/22.);};
    auto Ripple=[&](double X,double Y){return P(X,Y)+N*(.015*Wide*std::sin(.64*X+.14*Y));};
    // 6:1:2:1:12 by 6:1:2:1:6, with the reverse side of the banner visible.
    constexpr double Cut[]={0.,3.,6.,7.,9.,10.,14.,18.,22.};
    for(int I=0;I<8;++I)for(int J=0;J<5;++J)
    {
        const double Y=J==0?0.:Cut[J+1],Z=J==4?16.:Cut[J+2];
        const C Dye=(I==3||J==2)?Tone(0x172a54):(I==2||I==4||J==1||J==3)?Snow:Tone(0xc82137);
        for(int S:{-1,1})G.Quad(Ripple(Cut[I],Y),Ripple(Cut[I+1],Y),Ripple(Cut[I+1],Z),Ripple(Cut[I],Z),N*S,Dye,Multiply(Dye,.91));
    }
}
static void Civic(Gfx& G,V O,V N,int Style)
{
    const V R=Along(N);
    const bool Royal=Style==0,Drama=Style==2;
    const C Wall=Tone(Royal?0xe3c487:Drama?0x9f5034:0xe6d4ac);
    const C Trim=Tone(Royal?0xffedc2:0xd7c4a3);
    const C Tile=Tone(Drama?0x416d62:0x43484c);
    const double H=Royal?18.:Drama?14.:12.5;
    const double W=Royal?47.:Drama?34.:32.;
    const double D=Royal?13.:Drama?14.:12.;
    const V FaceAt=O+N*(D+.045);
    G.Box(O+Up*((H-6.)*.5),R*W,N*D,Up*((H+6.)*.5),Wall);
    G.Box(O+Up*(H+.48),R*(W+.54),N*(D+.56),Up*.51,Trim);
    G.Box(O+Up*.28,R*(W+.17),N*(D+.18),Up*.64,Steel);
    G.Box(O+Up*5.4,R*(W+.16),N*(D+.17),Up*.16,Trim);
    for(int S:{-1,1})
    {
        const V E=O+N*(S*(D+.34))+Up*(H+.93),K=O+Up*(H+4.);
        G.Quad(E-R*(W+.34),E+R*(W+.34),K+R*(W-D),K-R*(W-D),Up,Tile,Multiply(Tile,1.21));
        const V T=O+R*(S*(W+.34))+Up*(H+.93);
        G.Tri(T+N*(D+.34),T-N*(D+.34),K+R*((W-D)*S),Tile,Up);
    }
    for(int I=-9;I<=9;++I)
    {
        const V P=FaceAt+R*(W*I/9.75);
        if(FMath::Abs(I)>3)
        {
            for(int L=0;L<(Royal?3:2);++L)Window(G,P+Up*(3.+L*5.35),N,R,1.02,L==1?1.87:1.33,(I+L)%5==0,false);
            if(Drama)G.Box(P+R*1.51+Up*7.3,R*.19,N*.24,Up*6.8,Trim);
        }
        else if(!(I%2))Arch(G,P+Up*.35,N,R,1.27,4.9,Ink);
    }
    const int Count=Royal?6:Drama?4:6;
    const double Span=Royal?11.4:Drama?8.4:10.8;
    const V Porch=FaceAt+N*4.7;
    for(int K=0;K<6;++K)G.Box(Porch+Up*(K*.215-.52)-N*(K*.34),R*(Span+2.8-K*.26),N*(3.8-K*.34),Up*.68,Steel);
    for(int I=0;I<Count;++I)
    {
        const V Q=Porch+R*(Span*(2.*I/(Count-1)-1.));
        Shaft(G,Q+Up*1.,Q+Up*1.77,1.17,1.08,Trim,8);
        Shaft(G,Q+Up*1.77,Q+Up*(H-1.72),.86,.73,Snow,10);
        Shaft(G,Q+Up*(H-1.72),Q+Up*(H-.93),.79,1.16,Trim,8);
        G.Box(Q+Up*(H-.8),R*1.05,N*1.04,Up*.23,Trim);
    }
    const V E=Porch+Up*H;
    G.Box(E-N*2.1,R*(Span+1.76),N*3.7,Up*.85,Trim);
    G.Tri(E+N*1.69+R*(Span+1.82)+Up*.8,E+N*1.69-R*(Span+1.82)+Up*.8,E+N*1.69+Up*5.47,Wall,N);
    for(int S:{-1,1})
    {
        const V Beam=R*(S*(Span+1.86))+Up*.78;
        G.Quad(E+N*2.+Beam,E-N*6.+Beam,E-N*6.+Up*5.53,E+N*2.+Up*5.53,Up,Tile,Tile);
        G.Box(E+N*1.83+(Beam+Up*5.53)*.5,(Beam-Up*5.53)*.51,N*.24,Up*.19,Snow);
    }
    if(Royal)
    {
        Mast(G,O+Up*(H+3.6),R,10.,5.);
        Shaft(G,E+N*1.75+Up*2.47,E+N*1.97+Up*2.47,1.19,1.19,Sun,10,true);
        const V Plinth=O+N*44.;
        G.Box(Plinth+Up*.62,N*3.4,R*1.93,Up*1.4,Slate);
        G.Box(Plinth+Up*2.8,N*2.55,R*1.32,Up*1.38,Steel);
        const C Bronze=Tone(0x325746);
        for(int J:{-1,1})for(int K:{-1,1})Shaft(G,Plinth+Up*4.+N*(J*1.42)+R*(K*.46),Plinth+Up*6.14+N*(J*1.22)+R*(K*.39),.13,.22,Bronze);
        Shaft(G,Plinth-N*1.45+Up*6.16,Plinth+N*1.54+Up*6.33,.67,.62,Bronze,9,true);
        Shaft(G,Plinth+N*1.25+Up*6.,Plinth+N*1.82+Up*7.55,.54,.35,Bronze);
        Shaft(G,Plinth+N*1.73+Up*7.62,Plinth+N*2.6+Up*7.39,.36,.21,Bronze,7,true);
        Shaft(G,Plinth+Up*6.54,Plinth+Up*8.1,.47,.32,Bronze,7,true);
        Shaft(G,Plinth+Up*8.1,Plinth+Up*8.67,.25,.24,Bronze,7,true);
    }
    else Label(G,E+N*1.67,R,N,Drama?TEXT("NATIONALTHEATRET"):TEXT("UNIVERSITETET"),Span*1.7,.84,Ink);
}
static void Parliament(Gfx& G)
{
    const V O(-555.,-334.,9.),N(-.8660,-.5,0.),R=Along(N);
    const C Brick=Tone(0xd9a74d),Pale=Tone(0xf1d390),Tile=Tone(0x3b5456);
    G.Box(O-N*8.+Up*7.,R*25.,N*12.,Up*12.,Brick);
    for(int S:{-1,1})
    {
        const V W=O+R*(23.5*S);
        G.Box(W+Up*7.,N*25.,R*4.8,Up*11.,Brick);
        G.Box(W+Up*18.,N*25.3,R*5.1,Up*.58,Tile);
        for(int K=-4;K<=4;++K)Arch(G,W+N*(5.1*K)+R*(S*4.89)+Up*8.,R*S,N,1.35,7.43,Glass);
        const V T=W+N*19.;
        Shaft(G,T-Up*2.,T+Up*16.6,5.87,5.87,Brick,10,true);
        Shaft(G,T+Up*16.6,T+Up*20.,6.31,2.4,Tile,10,true);
    }
    const V Q=O+N*8.;
    Shaft(G,Q-Up*4.,Q+Up*23.,15.6,15.6,Brick,32,true);
    for(double H:{6.,18.9,20.1,22.7})Shaft(G,Q+Up*H,Q+Up*(H+.54),16.08,16.08,Pale,32,true);
    for(int J=-6;J<=6;++J)
    {
        const double T=J*.24;const V U=N*std::cos(T)+R*std::sin(T),B=Along(U);
        const V A=Q+U*15.8;
        Arch(G,A+Up*7.37,U,B,1.11,10.48,Glass);
        Arch(G,A+Up*.19,U,B,1.12,4.88,Oak);
        Shaft(G,A+Up*7.+B*1.56,A+Up*18.9+B*1.56,.24,.23,Pale,6);
    }
    Shaft(G,Q+Up*23.,Q+Up*26.,16.4,10.,Tile,32,true);
    Mast(G,Q+Up*26.,R,8.2,3.42);
}
static void Radhus(Gfx& G)
{
    const V O(-913.,-228.,4.),N(-.4216,.9063,0.),R=Along(N);
    const C Brick=Tone(0x914c3b),Bronze=Tone(0x447462);
    G.Box(O+Up*10.,R*32.,N*27.,Up*15.,Brick);
    G.Box(O+Up*25.,R*32.5,N*27.1,Up*.49,Bronze);
    for(int J=-5;J<=5;++J)Arch(G,O+N*27.2+R*(J*3.24)+Up*1.5,N,R,1.13,8.,Ink);
    for(int S:{-1,1})
    {
        const V A=O+R*(S*28.6),B=A+N*16.35;
        const double Height=S>0?66.:63.;
        G.Box(A+Up*((Height-5.)*.5),R*10.82,N*16.3,Up*((Height+5.)*.5),Brick);
        G.Box(A+Up*Height,R*11.,N*16.52,Up*.52,Bronze);
        for(int K=0;K<13;++K)for(int J=-2;J<=2;++J)
        {
            if(S>0&&K>9)continue;
            const V P=B+R*(J*3.68)+Up*(9.+4.04*K);
            G.Panel(P,R*.75,Up*1.23,N,Ink,(K*5+J)%9==2?Tone(0xffd499):Glass);
            Face(G,P+N*.065,R*.053,Up*1.23,N,Sand);
        }
        if(S>0)Clock(G,B+Up*56.2,N,R,6.5);
        else
        {
            for(int K=-3;K<=3;++K)G.Box(A+Up*65.84+R*(2.25*K),R*.21,N*8.35,Up*2.65,Bronze);
            G.Box(A+Up*68.61,R*7.56,N*8.8,Up*.53,Bronze);
        }
    }
}

static void Church(Gfx& G,bool OldAker)
{
    const V O=OldAker?V(-160.,-1527.,48.):V(-176.,-284.,10.);
    const V N=OldAker?V(-1.,0.,0.):V(-.906,-.422,0.),R=Along(N);
    const C Rock=Tone(OldAker?0x948778:0x954b34),Tile=Tone(OldAker?0x293337:0x36736a);
    const double L=OldAker?16.:24.,W=OldAker?6.8:9.4,H=OldAker?8.4:12.;
    Ridge(G,O,N,R,W,L,H,W*.94,Rock,Tile);
    Ridge(G,O-N*4.,R,N,W*.54,W*(OldAker?1.32:2.04),H-.7,W*.81,Rock,Tile);
    G.Box(O-Up*2.,N*L,R*W,Up*2.5,Slate);
    for(int J:{-1,1})for(int I=-3;I<=3;++I)
    {
        if(I==0||I==-1)continue;
        const V From=O+R*(J*(W+.075))+N*(I*L/4.18)+Up*1.71;
        Arch(G,From,R*J,N,.83,H-2.54,Glass);
        Face(G,From+R*(J*.055)+Up*(H*.39),N*.05,Up*(H*.31),R*J,Ink);
    }
    const double Z=OldAker?19.2:27.8;
    const V Tower=O+N*(OldAker?1.4:18.);
    G.Box(Tower+Up*(Z*.5-1.1),N*5.3,R*5.3,Up*(Z*.5+1.1),Rock);
    for(V U:{N,R,-N,-R})
    {
        const V B=Along(U),A=Tower+U*5.4;
        for(int J:{-1,1})Arch(G,A+B*(J*1.57)+Up*(Z-5.9),U,B,1.03,4.33,Ink);
        if(!OldAker)Clock(G,A+Up*(Z-9.15),U,B,2.27);
    }
    G.Box(Tower+Up*Z,N*5.76,R*5.76,Up*.35,Slate);
    const V Top=Tower+Up*Z;
    if(OldAker)Spire(G,Top,7.89,10.64);
    else
    {
        Shaft(G,Top,Top+Up*4.,7.54,4.1,Tile,8);
        Shaft(G,Top+Up*4.,Top+Up*8.,4.1,3.9,Tile,8);
        Shaft(G,Top+Up*8.,Top+Up*11.,4.53,2.8,Tile,8);
        Shaft(G,Top+Up*11.,Top+Up*15.,2.8,1.25,Tile,8);
        Shaft(G,Top+Up*15.,Top+Up*20.,1.25,.12,Tile,8);
        Shaft(G,Top+Up*20.,Top+Up*23.,.12,.10,Sun);
        G.Box(Top+Up*22.,N*1.,R*.13,Up*.12,Sun);
    }
}
static void Fortress(Gfx& G,Frame F,double Side,bool Castle)
{
    const V N=F.Y*(-Side),R=Along(N);
    const V CenterPoint=F.P-N*(F.W+(Castle?19.:13.));
    const C Stone=Tone(0x786e60),Pale=Tone(0xb6ae95),Brick=Tone(0x9a4435),Tile=Tone(0x45635c);
    // Batter, courses and coping over the granite outcrop toward Pipervika.
    const double Height=Castle?13.1:8.75,Width=Castle?46.:35.;
    for(int J=0;J<9;++J)
    {
        const V A=CenterPoint+R*((J-4)*Width*.216);
        const double T=J*.25;
        G.Box(A+Up*(Height*.5-2.),N*(7.2+.38*std::sin(T*5.2)),R*(Width*.11),Up*(Height*.5+2.),Multiply(Stone,.94+.06*std::sin(J*1.14)));
        G.Box(A+Up*(Height+.34),N*7.87,R*(Width*.11),Up*.41,Pale);
        for(int K=1;K<11;++K)
        {
            const V B=A+Up*(K*Height/11.)+N*(7.23+.38*std::sin(T*5.2));
            Face(G,B,R*(Width*.107),Up*.033,N,Multiply(Stone,.69));
            for(int M=-1;M<=1;++M)Face(G,B+R*(M*2.9+.75*(K%2))+Up*(Height/22.),R*.023,Up*(Height/22.),N,Multiply(Stone,.79));
        }
        if(J%3==1)Face(G,A+N*7.6+Up*(Height*.78),R*.19,Up*.49,N,Ink);
    }
    const V Crest=CenterPoint+Up*(Height+.68);
    if(!Castle)
    {
        Ridge(G,Crest-N*7.,R,N,5.8,22.,6.2,3.27,Brick,Tile);
        for(int J=-5;J<=5;++J)Window(G,Crest-N*1.12+R*(J*3.63)+Up*2.72,N,R,.61,1.15,J%4==0);
        Mast(G,Crest+N*3.2,R,9.,3.4);
        return;
    }
    Ridge(G,Crest-N*6.,R,N,7.4,27.,13.4,8.61,Brick,Tile);
    for(int J=-6;J<=6;++J)for(int K=0;K<2;++K)Window(G,Crest+N*1.49+R*(J*3.86)+Up*(3.8+K*6.),N,R,.68,1.18,J%5==0);
    for(int S:{-1,1})
    {
        const V A=Crest+R*(S*20.)-N*6.;
        const double Z=S>0?19.8:15.5;
        G.Box(A+Up*(Z*.5),N*8.52,R*5.32,Up*(Z*.5),Brick);
        G.Box(A+Up*Z,N*8.84,R*5.6,Up*.39,Pale);
        for(int J=-1;J<=1;++J)Arch(G,A+N*8.6+R*(J*2.8)+Up*(Z-4.9),N,R,.69,3.28,Glass);
        Shaft(G,A+Up*(Z+.1),A+Up*(Z+5.),9.7,5.,Tile,8);
        Shaft(G,A+Up*(Z+5.),A+Up*(Z+8.7),5.,2.73,Tile,8);
        Shaft(G,A+Up*(Z+8.7),A+Up*(Z+11.7),2.73,2.73,Brick,8);
        Shaft(G,A+Up*(Z+11.7),A+Up*(Z+22.),3.6,0.,Tile,8);
        Shaft(G,A+Up*(Z+21.),A+Up*(Z+24.),.076,.045,Sun);
    }
    Mast(G,Crest-N*9.+R*34.,R,16.,4.97);
}
static void Timber(Gfx& G,Frame F,double Side,int Variant)
{
    // Terraced, painted houses. Each small foundation rests on its own grade.
    const V N=F.Y*(-Side),Y=Along(N);
    const C Palette[]={Tone(0xb9432a),Tone(0xe4ad49),Tone(0xf3ebd6),Tone(0xc88f68),Tone(0x815e50)};
    for(int J=-1;J<=1;++J)
    {
        const int K=(Variant+J+6)%5;
        const double H=K%2?4.12:5.14;
        const V O=F.P-N*(F.W+6.22)+Y*(8.55*J)-Up*(1.07*J*Side);
        const C Wall=Palette[K];
        Ridge(G,O,Y,N,3.91,4.1,H,2.16,Wall,K%2?Slate:Tone(0x8e3f2c));
        const V A=O+N*3.942;
        G.Box(O+Up*(-1.35),Y*4.18,N*4.02,Up*1.67,Tone(0x827970));
        for(int I=-11;I<=11;++I)Face(G,A+Y*(I*.36)+Up*(H*.5+.17),Y*.022,Up*(H*.5-.24),N,Multiply(Wall,.76));
        for(int I:{-1,1})
        {
            G.Box(A+Y*(I*4.)+Up*(H*.5),Y*.103,N*.075,Up*(H*.5),Snow);
            Window(G,A+N*.08+Y*(I*2.32)+Up*2.04,N,Y,.59,.86,(K+I)%2==0);
            G.Box(A+N*.22+Y*(I*2.32)+Up*1.06,Y*.79,N*.21,Up*.14,Tone(0x556341));
            for(int T=-2;T<=2;++T)Shaft(G,A+N*.22+Y*(I*2.32+T*.28)+Up*1.16,A+N*.22+Y*(I*2.32+T*.28)+Up*(1.34+(T%2)*.06),.13,.078,T%2?Red:Sun,5,true);
        }
        G.Box(A+N*.07+Up*1.45,Y*.81,N*.13,Up*1.25,Snow);
        Face(G,A+N*.214+Up*1.47,Y*.68,Up*1.15,N,K%2?Tone(0x1e413e):Tone(0x364150));
        Face(G,A+N*.226+Up*2.09,Y*.49,Up*.33,N,Glass);
        Face(G,A+N*.251+Up*1.32+Y*.51,Y*.078,Up*.046,N,Sun);
        G.Box(A+Up*H,Y*4.2,N*.094,Up*.112,Snow);
        G.Box(O+Y*2.48+Up*(H+2.03),Y*.39,N*.35,Up*1.06,Tone(0x753d31));
        G.Box(O+Y*2.48+Up*(H+3.07),Y*.45,N*.41,Up*.065,Steel);
    }
}
static void Hand(Gfx& G)
{
    // Hansken is on the inside of the traffic island north of the race line.
    const V P(-583.1,-23.8,7.1),N(.91,.417,0.),R=Along(N);
    const C Copper=Tone(0x45746a);
    Shaft(G,P-Up*1.3,P+Up*.34,3.15,3.15,Slate,20,true);
    Shaft(G,P+Up*.32,P+Up*.4,2.94,2.94,Tone(0x488b9a),20,true);
    const V Wrist=P-N*.64+Up*3.71;
    Shaft(G,P-N*1.28+Up*4.85,Wrist,1.45,.66,Copper,10,true);
    Shaft(G,Wrist,P+N*.52+Up*2.85,.66,.86,Copper,9,true);
    for(int J=-1;J<=1;++J)
    {
        const V Q=P+N*.77+R*(J*.43)+Up*2.78;
        Shaft(G,Q-N*.45,Q+N*.28-Up*.84,.27,.24,Copper,7,true);
        Shaft(G,Q+N*.28-Up*.84,Q-N*.13-Up*1.34,.24,.18,Copper,7,true);
    }
    Shaft(G,P+R*.71+Up*3.11,P+R*1.19+Up*2.22,.34,.23,Copper,7,true);
    Shaft(G,P+N*.99-R*.65+Up*2.81,P+N*1.39-R*.67+Up*.84,.24,.14,Copper,7,true);
    for(int J=0;J<14;++J)
    {
        const V U=N*std::cos(J*UE_TWO_PI/14.)+R*std::sin(J*UE_TWO_PI/14.);
        Shaft(G,P+U*2.61+Up*.34,P+U*2.31+Up*.8,.035,.015,Tone(0xa2d1da),4);
    }
}
static void Tram(Gfx& G,Frame F,double Side)
{
    const V Y=F.Y*Side,X=(F.X+Up*.053).GetSafeNormal(),Z=V::CrossProduct(X,F.Y).GetSafeNormal();
    const V A=F.P+Y*(F.W+5.52)+Up*1.21;
    G.Box(A-Z*2.25,X*28.,F.Y*2.4,Z*2.21,Slate);
    for(int J=-35;J<=35;++J)G.Box(A+X*(J*.78),X*.125,F.Y*1.04,Z*.084,Oak);
    for(int S:{-1,1})G.Box(A+F.Y*(S*.718)+Z*.145,X*27.92,F.Y*.066,Z*.068,Steel);
    for(int J=-1;J<=1;++J)
    {
        const V Base=A+X*(J*23.4)+Y*2.24;
        Shaft(G,Base-Z*.3,Base+Z*6.85,.125,.083,Ink);
        G.Box(Base+Z*6.12-Y*1.4,Y*1.54,X*.047,Z*.047,Steel);
    }
    G.Box(A+Z*5.66,X*27.6,F.Y*.015,Z*.015,Ink);
    constexpr double Centers[]={13.085,5.69,0.,-5.69,-13.085};
    for(int I=0;I<5;++I)
    {
        DrivScenery::FBatch Part(G,A+X*Centers[I]+Z*.218,X);
        MakeOsloTram(Part,I,true);
    }
}
}
static void CitySite(Gfx& G,Frame F,const FString& Kind,const FString& Name,double Side)
{
    using namespace Capital47;
    if(Kind==TEXT("opera") || Kind==TEXT("munch") || Kind==TEXT("barcode"))
    {
        Capital47::DrivScenery::FBatch Quay(G,V(-1.29149,223.76687,0.),V(0.,-1.,0.));
        if(Kind==TEXT("opera"))OperaMesh(Quay);
        else if(Kind==TEXT("barcode"))BarcodeMesh(Quay);
        else LibraryAndMuseum(Quay);
    }
    else if(Kind==TEXT("santa"))
    {
        const V Island(953.13,845.63,13.42);
        Shaft(G,Island-Up*2.4,Island,4.38,4.35,Steel,24,true);
        Shaft(G,Island,Island+Up*.15,4.2,4.15,Tone(0x607e4a),24,true);
        Shaft(G,Island+Up*.15,Island+Up*.45,2.3,2.14,Slate,22,true);
        Capital47::DrivScenery::FBatch Figure(G,Island+Up*.45,V(0.,-1.,0.));
        MakeOsloSanta(Figure,.28);
    }
    else if(Kind==TEXT("tram"))Tram(G,F,Side);
    else if(Kind==TEXT("wood"))Timber(G,F,Side,Name.EndsWith(TEXT("1"))?1:Name.EndsWith(TEXT("2"))?3:5);
    else if(Kind==TEXT("hand"))Hand(G);
    else if(Kind==TEXT("cityhall"))Radhus(G);
    else if(Kind==TEXT("palace"))Civic(G,V(-1271.,-800.,31.7),V(.866,.5,0.),0);
    else if(Kind==TEXT("university"))Civic(G,V(-809.,-630.,9.2),V(-.5,.866,0.),1);
    else if(Kind==TEXT("theatre"))Civic(G,V(-880.,-489.,8.),V(.5,-.866,0.),2);
    else if(Kind==TEXT("parliament"))Parliament(G);
    else if(Kind==TEXT("church"))Church(G,Name.Contains(TEXT("Aker")));
    else if(Kind==TEXT("fortress"))Fortress(G,F,Side,Name.Contains(TEXT("slott")));
    else if(Kind==TEXT("park"))
    {
        const V N=-F.Y*Side,R=Along(N),O=F.P-N*(F.W+14.);
        const bool Pond=Name.Contains(TEXT("Spiker"));
        if(Pond)
        {
            G.Box(O-Up*1.21,N*6.92,R*24.17,Up*1.16,Steel);
            G.Box(O-Up*.13,N*6.44,R*23.4,Up*.15,Tone(0x50818c));
            for(int K=-3;K<=3;++K)Shaft(G,O+R*(K*3.4),O+R*(K*3.4)+Up*(2.95-FMath::Abs(K)*.43),.22,.047,Tone(0xc3e2e4),5);
        }
        for(int I=-3;I<=3;++I)for(int S:{-1,1})
        {
            const int ID=(I+5)*3+S;
            const V T=O+R*(I*7.22)+N*(S*8.6);
            DrivFlanders::Polder::Poplar(G,T,R,N,ID,false);
            if(S>0&&I%2==0)
            {
                G.Box(T+R*2.29+Up*.42,R*1.2,N*.27,Up*.08,Oak);
                G.Box(T+R*2.29-N*.28+Up*.78,R*1.2,N*.073,Up*.26,Oak);
                for(int J:{-1,1})G.Box(T+R*(2.29+.92*J)+Up*.17,R*.06,N*.26,Up*.244,Ink);
            }
        }
    }
    else if(Kind==TEXT("bridge") && !Name.Contains(TEXT("tangent")))
    {
        for(int S:{-1,1})
        {
            const V U=F.Y*S,A=F.P+U*(F.W+1.22);
            for(int K=-6;K<=6;++K)G.Box(A+F.X*(K*1.9)+Up*.44,F.X*.073,U*.061,Up*.77,Slate);
            for(double H:{.31,.68,1.16})G.Box(A+Up*H,F.X*11.58,U*.072,Up*.05,Steel);
        }
    }
}




