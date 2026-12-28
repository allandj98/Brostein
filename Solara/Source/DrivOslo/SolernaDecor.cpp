#include "SolernaDecor.h"
#include "SolaraMesh.h"
#include "Math/RandomStream.h"

namespace SolernaArt
{
    constexpr double Tau=6.283185307179586;
    const FVector Up(0.,0.,1.);
    const FColor Ivory(249,242,217), Coal(36,51,65), Vermilion(230,67,41),
        Lagoon(16,141,151), Brass(245,166,54), Slate(75,90,103), Oak(114,78,51);

    static FVector Right(const FVector& V) { return FVector(-V.Y,V.X,0.); }
    static FVector Ray(double Angle) { return FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.); }
    static FColor Paint(uint32 Hex,double Scale=1.)
    {
        auto Byte=[Scale](uint32 Value) { return uint8(FMath::Min(255.,(Value&255u)*Scale+.5)); };
        return FColor(Byte(Hex>>16),Byte(Hex>>8),Byte(Hex));
    }

    struct FIsland
    {
        FSolaraMesh& M;
        FRandomStream Random{11};
        double Range(double Low=0.,double High=1.) { return Low+(High-Low)*Random.FRand(); }

        // Irregular faceted crowns share vertices around their equators.
        void Tuft(FVector P,double W,double H,uint32 Colour,int32 N=6)
        {
            const double Phase=Range(0.,Tau);
            const int32 Base=M.Vertex(P-Up*H,Paint(Colour,.57),-Up);
            M.Vertex(P+Up*H+Ray(Phase)*(.14*W),Paint(Colour,1.21),Up);
            for(int32 K=0;K<N;++K)
            {
                const FVector D=Ray(Phase+K*Tau/N);
                const double Radius=Range(.81,1.15)*W, Lift=Range(-.2,.24)*H;
                M.Vertex(P+D*Radius+Up*Lift,Paint(Colour,Range(.84,1.07)),D);
            }
            for(int32 K=0;K<N;++K)
            {
                const int32 A=Base+2+K,B=Base+2+(K+1)%N;
                M.Face(A,B,Base+1);
                M.Face(B,A,Base);
            }
        }

        void Palm(FVector P,double H)
        {
            const FVector Drift=Ray(Range(0.,Tau))*(H*.09);
            const FVector Fork=P+Up*(H*.51)+Drift*.23, Crown=P+Up*H+Drift;
            M.Tube(P-Up*.91,Fork,.28,.18,Paint(0x916342),7);
            M.Tube(Fork,Crown,.18,.14,Paint(0xb68154),7);
            Tuft(Crown-Up*.18,.42,.52,0x976032);
            const double Phase=Range(0.,Tau);
            for(int32 J=0;J<12;++J)
            {
                const FVector D=Ray(Phase+2.4*J), Cross=Right(D);
                const double Length=Range(2.1,3.05)-J*.043;
                const uint32 Leaf=J<3?0x738337:(J%2?0x438349:0x79a13b);
                auto Spine=[&](double T)
                {
                    return Crown+Length*T*(D+Up*(.55+.132*J-1.21*T)+Cross*(T*.16));
                };
                for(int32 K=0;K<4;++K)
                {
                    const double T=.25*K;
                    const FVector A=Spine(T), B=Spine(T+.25);
                    const double Width=.07+.28*FMath::Sin((T+.12)*UE_PI);
                    for(double S:{-1.,1.})
                    {
                        const FVector V=(Cross*S-Up*.53)*Width;
                        const FVector C=Spine(T+.08)+V*.77,E=Spine(T+.285)+V;
                        const FColor Tonal=Paint(Leaf,Range(.83,1.17));
                        if(S>0.) M.Quad(A,B,E,C,Tonal);
                        else M.Quad(B,A,C,E,Tonal);
                        M.Tri(C,E,E+V*.29+D*.18,Paint(Leaf,1.1));
                    }
                }
            }
        }

        void Grove(FVector P,bool bCitrus)
        {
            const double H=Range(3.,4.7);
            const FVector Fork=P+Up*(H*.39);
            M.Tube(P-Up*.93,Fork,.23,.15,Oak,6);
            const double A=Range(0.,Tau);
            for(int32 K=0;K<5;++K)
            {
                const FVector D=Ray(A+K*Tau/5.);
                const FVector Top=Fork+(D*.253+Up*Range(.26,.41))*H;
                M.Tube(Fork,Top,.113,.058,Oak,4);
                Tuft(Top,.31*H,H*(bCitrus?.31:.21),bCitrus?0x48783a:0x849251,7);
                Tuft(Top+(D+Up)*(.122*H),.17*H,.144*H,bCitrus?0x6b973d:0xa2ad65);
                if(bCitrus)
                    for(int32 J=-1;J<=1;++J)
                        Tuft(Top+(D*.278+Right(D)*(.135*J)-Up*.082)*H,.089,.093,0xff9e27,4);
            }
            Tuft(Fork+Up*(.45*H),H*.36,H*.23,bCitrus?0x598938:0x8f9d61);
        }

        void Pine(FVector P,double H,bool bCypress)
        {
            M.Tube(P-Up*1.35,P+Up*(.78*H),.023*H,.008*H,Oak,5);
            if(bCypress)
            {
                Tuft(P+Up*(H*.48),.092*H,.37*H,0x325639,8);
                Tuft(P+Up*(H*.70),.067*H,.32*H,0x406744,7);
                return;
            }
            const double Phase=Range(0.,Tau);
            const bool bSnow=P.Z>Range(1530.,1920.);
            for(int32 K=0;K<5;++K)
            {
                const FVector B=P+Up*((.16+K*.148)*H), Top=B+Up*((.39-K*.027)*H);
                const double W=(.20-K*.032)*H;
                const FVector Start=B+Ray(Phase+K)*W;
                FVector Prev=Start;
                for(int32 J=1;J<=9;++J)
                {
                    const FVector D=Ray(Phase+K+J*Tau/9.);
                    const FVector A=J==9?Start:B+(D*Range(.74,1.14)-Up*Range(0.,.29))*W;
                    M.Tri(Prev,A,Top,Paint(K%2?0x2d5a45:0x386149,Range(.76,1.13)));
                    M.Tri(A,Prev,B+Up*.04,Paint(0x233e36));
                    if(bSnow)
                        M.Tri(FMath::Lerp(Prev,Top,.15)+Up*.07,
                              FMath::Lerp(A,Top,.19)+Up*.07,Top+Up*.083,Paint(0xd9e6ed));
                    Prev=A;
                }
            }
        }

        void Verge(FVector P,bool bAlpine)
        {
            const double Size=Range(.29,.76);
            if(bAlpine || Range()<.28)
            {
                Tuft(P,Size,.76*Size,bAlpine?0x7f8185:0xaf9170);
                if(P.Z>1850.) Tuft(P+Up*(.51*Size),.73*Size,.36*Size,0xe2e9ee);
                return;
            }
            Tuft(P+Up*.09,Size,Size*.68,0x577836);
            const uint32 Flower=Range()<.45?0xe64561:0xedb841;
            for(int32 K=0;K<6;++K)
            {
                const FVector D=Ray(K*2.4);
                const FVector B=P+(D*.61+Up*Range(.29,.55))*Size;
                Tuft(B,Size*.39,Size*.29,0x779344,5);
                Tuft(B+(Up+D)*(.16*Size),.087,.078,Flower,4);
            }
        }

        // X runs along a plaster facade. Y faces the rider.
        void Villa(FVector P,FVector X,bool bShop)
        {
            const FVector Y=Right(X);
            const double Yaw=FMath::Atan2(X.Y,X.X);
            const double W=Range(3.62,4.77), D=Range(2.82,3.38);
            const int32 Levels=Random.RandRange(1,3);
            const double Eave=Levels*3.11+.24;
            const FColor Facades[]={Ivory,Paint(0xffe3bc),Paint(0xf2f0e5),Paint(0xefbb8d)};
            const FColor Wood[]={Lagoon,Paint(0x2d597b),Paint(0x4f7452),Paint(0xb85039)};
            const FColor Wall=Facades[Random.RandRange(0,3)], Trim=Wood[Random.RandRange(0,3)];
            auto A=[&](double U,double V,double H) {return P+X*U+Y*V+Up*H;};
            auto Block=[&](double U,double V,double H,double HX,double HY,double HZ,FColor C)
            {
                M.Box(A(U,V,H),FVector(HX,HY,HZ),C,Yaw);
            };
            Block(0.,0.,Eave*.5-2.6,W,D,Eave*.5+2.6,Wall);
            Block(0.,0.,-2.9,W+.25,D+.29,3.,Paint(0xb79e86));
            Block(0.,0.,Eave-.091,W+.19,D+.19,.122,Paint(0xc7916c));
            const double Rise=Range(.89,1.49);
            const FColor Tile=Paint(0xbd5838,Range(.81,1.17));
            for(double S:{-1.,1.})
            {
                M.Tri(A(S*W,-S*D,Eave),A(S*W,S*D,Eave),A(S*W,0.,Eave+Rise),Wall);
                M.Quad(A(-S*(W+.34),0.,Eave+Rise),A(S*(W+.34),0.,Eave+Rise),
                       A(S*(W+.34),S*(D+.34),Eave-.02),A(-S*(W+.34),S*(D+.34),Eave-.02),Tile);
                M.Tube(A(-W-.34,S*(D+.34),Eave),A(W+.34,S*(D+.34),Eave),.083,.083,Tile,5);
                for(int32 Floor=0;Floor<Levels;++Floor)
                {
                    const double Z=1.68+Floor*3.11;
                    Block(S*W,0.,Z,.03,.62,.85,Coal);
                    Block(S*W,0.,Z,.058,.035,.85,Ivory);
                    Block(S*W,0.,Z+.14,.06,.62,.034,Ivory);
                    Block(S*W,0.,Z-.90,.14,.78,.069,Ivory);
                    for(double T:{-1.,1.}) Block(S*W,T*.91,Z,.07,.24,.86,Trim);
                }
            }
            M.Tube(A(-W-.37,0.,Eave+Rise),A(W+.37,0.,Eave+Rise),.13,.13,Tile,6);
            Block(-.58*W,-.63,Eave+Rise,.32,.31,.97,Wall);
            Block(-.58*W,-.63,Eave+Rise+.94,.4,.4,.09,Tile);
            auto Panel=[&](double U,double H,double HX,double HZ,double Depth,FColor C)
            {
                M.Quad(A(U-HX,D+Depth,H-HZ),A(U-HX,D+Depth,H+HZ),
                       A(U+HX,D+Depth,H+HZ),A(U+HX,D+Depth,H-HZ),C);
            };
            for(int32 Floor=0;Floor<Levels;++Floor)
            {
                for(int32 Bay=-1;Bay<=1;++Bay)
                {
                    const double U=.64*W*Bay,Z=1.72+Floor*3.11;
                    if(!Floor && !Bay)
                    {
                        Panel(0.,1.21,.76,1.19,.025,Trim);
                        Panel(0.,1.75,.53,.39,.045,Coal);
                        Block(.56,D+.095,1.02,.063,.074,.063,Brass);
                        for(int32 K=0;K<4;++K) Block(0.,D+.41+K*.32,-1.34-K*.16,1.13,.17,1.47,Ivory);
                        continue;
                    }
                    Panel(U,Z,.59,.87,.027,Coal);
                    Panel(U,Z,.035,.87,.045,Ivory);
                    Panel(U,Z+.22,.59,.035,.051,Ivory);
                    for(double S:{-1.,1.})
                    {
                        Panel(U+S*.89,Z,.24,.87,.049,Trim);
                        for(int32 K=-3;K<=3;++K) Panel(U+S*.89,Z+.208*K,.19,.024,.065,Coal);
                    }
                    Block(U,D+.09,Z-.91,.71,.17,.071,Ivory);
                    if(Range()<.52)
                    {
                        Block(U,D+.16,Z-.76,.57,.17,.1,Tile);
                        for(int32 K=-2;K<=2;++K)
                        {
                            Tuft(A(U+K*.22,D+.29,Z-.58),.2,.16,0x427b41,5);
                            Tuft(A(U+K*.22,D+.41,Z-.50),.1,.09,0xec4165,4);
                        }
                    }
                }
            }
            if(bShop) for(int32 K=0;K<17;++K)
            {
                const double U=(K-8.5)*.104*W,V=U+.104*W;
                const FColor Cloth=K%2?Ivory:Trim;
                M.Quad(A(U,D,3.06),A(V,D,3.06),A(V,D+1.69,2.58),A(U,D+1.69,2.58),Cloth);
                M.Quad(A(U,D+1.69,2.58),A(V,D+1.69,2.58),A(V,D+1.69,2.35),A(U,D+1.69,2.35),Cloth);
            }
        }

        void Balcony(FVector P,double W,int32 Sides,FColor Rail)
        {
            M.Tube(P-Up*.31,P,W,W,Ivory,Sides);
            for(int32 K=0;K<Sides;++K)
            {
                const FVector A=P+Ray(Tau*K/Sides)*(W-.16), B=P+Ray(Tau*(K+1)/Sides)*(W-.16);
                M.Tube(A,A+Up*1.05,.052,.048,Coal,4);
                M.Tube(A+Up*1.05,B+Up*1.05,.071,.071,Rail,5);
                M.Tube(A+Up*.49,B+Up*.49,.035,.035,Slate,4);
            }
        }

        void Beacon(FVector P,FVector Face)
        {
            const double Yaw=FMath::Atan2(Face.Y,Face.X);
            M.Tube(P-Up*8.,P+Up*.26,4.6,4.26,Paint(0xa89078),16);
            M.Tube(P+Up*.26,P+Up*.63,4.36,4.35,Ivory,16);
            for(int32 K=0;K<5;++K)
            {
                const double W=3.25-K*.255;
                M.Tube(P+Up*(K*3.6),P+Up*((K+1)*3.6),W,W-.255,K%2?Vermilion:Ivory,20);
                const FVector Window=P+Up*(K*3.6+1.85)+Face*(W-.12);
                if(K) M.Box(Window,FVector(.112,.37,.59),Coal,Yaw);
                else
                {
                    M.Box(Window,FVector(.27,.84,1.36),Lagoon,Yaw);
                    M.Box(Window+Up*1.46,FVector(.54,1.09,.15),Coal,Yaw);
                }
            }
            const FVector Deck=P+Up*18.52;
            M.Tube(P+Up*17.84,Deck,2.12,2.92,Coal,18);
            Balcony(Deck,3.,18,Vermilion);
            M.Tube(Deck,Deck+Up*.79,1.58,1.58,Coal,12);
            M.Tube(Deck+Up*.79,Deck+Up*2.71,1.56,1.56,Paint(0xffdc7f),12);
            for(int32 K=0;K<12;++K)
            {
                const FVector Bar=Deck+Ray(K*Tau/12.)*1.56;
                M.Tube(Bar,Bar+Up*2.72,.084,.084,Coal,5);
            }
            M.Tube(Deck+Up*2.67,Deck+Up*2.92,2.25,2.25,Coal,16);
            M.Tube(Deck+Up*2.92,Deck+Up*4.35,2.25,.12,Vermilion,16);
            M.Tube(Deck+Up*4.28,Deck+Up*5.52,.11,.044,Brass,6);
        }

        void Sailboat(FVector P,double L,FVector X)
        {
            P.Z=-.18;
            const FVector Y=Right(X);
            const FColor Accent=Range()<.5?Vermilion:Lagoon;
            auto A=[&](double U,double V,double H) { return P+(X*U+Y*V+Up*H)*L; };
            for(double S:{-1.,1.})
            {
                const FVector B=A(-.47,S*.11,.12),C=A(.12,S*.16,.11),D=A(.54,0.,.16);
                M.Quad(A(-.43,S*.08,0.),A(.11,S*.12,0.),C,B,Coal);
                M.Quad(A(.11,S*.12,0.),A(.48,0.,0.),D,C,Coal);
                M.Quad(B,C,C+Up*.18,B+Up*.18,Accent);
                M.Quad(C,D,D+Up*.18,C+Up*.18,Accent);
                M.Quad(B,C,A(.12,0.,.11),A(-.47,0.,.12),Ivory);
                M.Tri(C,D,A(.12,0.,.11),Ivory);
            }
            M.Tube(A(0.,0.,.11),A(0.,0.,1.27),.074,.037,Slate,5);
            M.Tube(A(-.47,0.,.24),A(0.,0.,.24),.075,.075,Slate,5);
            M.Tri(A(0.,0.,1.27),A(-.25,0.,1.22),A(0.,0.,1.18),Accent);
            auto Cloth=[&](double T,double U)
            {
                return A(.025+(.48-.43*T)*U,.13*FMath::Sin(UE_PI*U)*FMath::Sin(UE_PI*T),
                    .29+.88*T-.11*U*(1.-T));
            };
            for(int32 K=0;K<5;++K)
            {
                const double T=.2*K;
                const FVector B=A(0.,0.,.25+.92*T),C=A(0.,0.,.25+.92*(T+.2));
                if(K==4) M.Tri(B,C,B-X*(.092*L),Ivory);
                else M.Quad(B,C,C-X*((.8-T)*.46*L),B-X*((1.-T)*.46*L),K==3?Accent:Ivory);
                for(int32 J=0;J<5;++J)
                {
                    const double U=.2*J;
                    M.Quad(Cloth(T,U),Cloth(T+.2,U),Cloth(T+.2,U+.2),Cloth(T,U+.2),
                           (K==2 || J==0)?Ivory:Accent);
                }
            }
        }

        // A solar telescope in a split, ribbed dome. The viewing deck and slit
        // are angled towards the last bend, visible from both summit roads.
        void Observatory(FVector P,FVector Face)
        {
            const FVector X=Right(Face);
            const double Yaw=FMath::Atan2(Face.Y,Face.X);
            M.Tube(P-Up*12.,P+Up*.68,6.8,6.34,Slate,24);
            M.Tube(P+Up*.68,P+Up*6.81,5.85,5.85,Ivory,24);
            M.Tube(P+Up*6.81,P+Up*9.12,5.83,5.83,Coal,24);
            Balcony(P+Up*6.81,6.68,24,Vermilion);
            for(int32 K=0;K<24;++K)
            {
                const FVector B=P+Ray(K*Tau/24.)*5.84;
                M.Tube(B+Up*6.78,B+Up*9.17,.084,.084,Ivory,4);
            }
            const FVector Gate=P+Face*5.81;
            M.Box(Gate+Up*2.42,FVector(.38,1.86,1.99),Coal,Yaw);
            M.Box(Gate+Face*.41+Up*2.17,FVector(.08,1.2,1.53),Vermilion,Yaw);
            M.Box(Gate+Face*.51+Up*2.73,FVector(.04,1.05,.36),Coal,Yaw);
            M.Box(Gate+Face*.79+Up*4.58,FVector(1.36,2.31,.17),Vermilion,Yaw);
            const FVector Hub=P+Up*9.51;
            M.Tube(Hub-Up*.43,Hub,6.16,6.16,Vermilion,24);
            for(int32 K=0;K<9;++K)
            {
                const double A=K*Tau/36., B=(K+1)*Tau/36.;
                M.Tube(Hub+Up*(6.*FMath::Sin(A)),Hub+Up*(6.*FMath::Sin(B)),
                    6.*FMath::Cos(A),FMath::Max(.01,6.*FMath::Cos(B)),Paint(0xdcecf1),24);
                for(double S:{-1.,1.})
                {
                    auto Arch=[&](double Angle)
                    {
                        return Hub+(Face*FMath::Cos(Angle)+Up*FMath::Sin(Angle))*5.94+X*(1.31*S);
                    };
                    M.Tube(Arch(A),Arch(B),.16,.16,Lagoon,6);
                }
            }
            const FVector Tilt=(Face*.76+Up*.65).GetSafeNormal();
            M.Tube(Hub,Hub+Tilt*6.35,1.28,1.28,Coal,14);
            M.Tube(Hub+Tilt*6.35,Hub+Tilt*9.47,1.05,.88,Slate,14);
            M.Tube(Hub+Tilt*9.47,Hub+Tilt*9.91,1.08,1.08,Vermilion,14);
            M.Tube(Hub+Tilt*9.91,Hub+Tilt*9.94,.89,.89,Coal,14);
        }

        // Double-faced sculptural elevation marker with raised numerals.
        void SummitSign(FVector P,FVector Forward)
        {
            const double Yaw=FMath::Atan2(Forward.Y,Forward.X);
            const FVector Across=Right(Forward);
            M.Box(P-Up*1.38,FVector(.97,3.05,1.74),Slate,Yaw);
            M.Box(P+Up*1.48,FVector(.23,2.86,1.18),Coal,Yaw);
            M.Box(P+Up*2.67,FVector(.24,2.87,.065),Vermilion,Yaw);
            for(double S:{-1.,1.})
            {
                auto Bar=[&](double W,double Z,double HW,double HZ,FColor C)
                {
                    M.Box(P+Forward*(.255*S)-Across*(W*S)+Up*Z,FVector(.034,HW,HZ),C,Yaw);
                };
                for(int32 K=0;K<4;++K)
                {
                    const double W=1.06*(K-1.5)-.31;
                    for(double T:{-1.,1.})
                    {
                        Bar(W,1.52+T*.71,.43,.083,Ivory);
                        if(K<2) Bar(W+T*.35,1.52+T*.35,.08,.35,Ivory);
                        else Bar(W+T*.35,1.52,.08,.71,Ivory);
                    }
                    if(K<2) Bar(W,1.52,.43,.079,Ivory);
                }
                for(int32 K=0;K<3;++K) Bar(1.92+.254*K,1.07,.052,.322,Brass);
                Bar(2.174,1.39,.302,.05,Brass);
            }
        }
    };
}

void BuildSolernaDecor(FSolaraMesh& M, const TArray<FVector>& P, int32 First,
    int32 Last, int32 Kind, int32 Seed, const TArray<FIntPoint>& Tunnels,
    TFunctionRef<double(int32,double)> Ground)
{
    using namespace SolernaArt;
    if(P.Num()<3) return;
    const int32 End=P.Num()-1;
    First=FMath::Max(First,1);
    Last=FMath::Min(Last,End);
    const bool bCoast=Kind==0, bMountain=Kind==3, bVillage=Kind==1;
    const bool bSummit=bMountain && Seed==1 && P[End].Z>219990.;
    FIsland Scene{M};

    // All geometry belongs to one canonical edge sample. Integer hashing keeps
    // every district stable across tile boundaries, directions and U-turns.
    for(int32 I=First;I<Last;++I)
    {
        const int32 Remain=End-I;
        const bool bMarker=bSummit && Remain==5;
        const bool bDome=bSummit && Remain==28;
        if(!bMarker && !bDome)
        {
            if(I<18 || Remain<18 || (I%2!=0 && I%5!=0)) continue;
            if((I<60 && FMath::Abs(P[0].Z-128500.)<200.) ||
               (Remain<60 && FMath::Abs(P[End].Z-128500.)<200.)) continue;
            if(bMountain && P[I].Z>219250.) continue;
        }
        if(Tunnels.ContainsByPredicate([I](const FIntPoint& T)
            {return I>=T.X-9 && I<T.Y+9;})) continue;
        Scene.Random.Initialize(int32(uint32(Seed)*1957349u+uint32(I)*27491u+1117u));
        const FVector F=(P[I+1]-P[I-1]).GetSafeNormal2D();
        const FVector Side=Right(F), C=P[I]*.01;
        auto Foot=[&](double Offset)
        {
            FVector V=C+Side*Offset;
            V.Z=Ground(I,Offset);
            return V;
        };
        if(bMarker)
        {
            Scene.SummitSign(Foot(-10.65)+Up*.85,F);
            continue;
        }
        if(bDome)
        {
            FVector Site=Foot(16.45);
            Site.Z=FMath::Max(C.Z-.24,Site.Z);
            Scene.Observatory(Site,(-Side-F*.72).GetSafeNormal());
            continue;
        }
        const bool bAlpine=C.Z>1770.+105.*FMath::Sin(.024*I);
        const double Zone=I*.013+Seed*.91;
        const double Density=.58+.26*FMath::Cos(Zone)+.17*FMath::Sin(Zone*2.67);
        if(I%2==0 && Scene.Range()<.64*Density)
        {
            const double W=Scene.Range(6.56,7.65);
            Scene.Verge(Foot(Scene.Range()<.5?W:-W),bAlpine);
        }
        if(I%5) continue;
        const int32 Plot=I/5;
        const bool bTown=(bCoast || bVillage || Kind==4) &&
            (I<114 || Remain<78 || FMath::Sin(Zone*.45)>.914);
        const bool bCitrus=bVillage && FMath::Cos(Zone*.63)>.1;
        const bool bHigh=bMountain || C.Z>780.;
        if(bCoast)
        {
            // Leave the panorama open between waterfront promenades.
            if((bTown && Plot%2) || (!bTown && Density>.53 && Scene.Range()<.23))
                Scene.Palm(Foot(-9.78),Scene.Range(5.43,8.13));
            if(Plot%49==8 || Plot%49==13)
            {
                const FVector Position=Foot(-Scene.Range(197.,322.));
                if(Position.Z<=.5)
                {
                    const double Angle=FMath::Atan2(F.Y,F.X)+Scene.Range(-.46,.46);
                    Scene.Sailboat(Position,Scene.Range(10.,17.),Ray(Angle));
                }
            }
            const bool bPort=FMath::Abs(P[0].X)<200. && P[0].Y>0.;
            const int32 LightPlot=bPort?16:79+int32(uint32(Seed)%91u);
            if(Plot==LightPlot && (bPort || Seed%3==0))
            {
                FVector L=Foot(-13.26);
                L.Z=FMath::Max(C.Z-.46,L.Z);
                Scene.Beacon(L,(Side-F*.76).GetSafeNormal());
            }
        }
        // Small groves and rocky outcrops beyond the manicured verge.
        // Keep the inside of hairpins and junction sight triangles clear.
        const double Turn=(P[I+1]+P[I-1]-2.*P[I]).Size2D();
        if(!bTown && I>=75 && Remain>=75 && Turn<3.2 && Plot%3==1)
        {
            for(double Sign:{-1.,1.})
            {
                if(bCoast&&Sign<0.)continue;
                const double W=Scene.Range(15.,22.);
                const FVector Site=Foot(Sign*W);
                if(Site.Z<=2.)continue;
                if(bAlpine||Site.Z>C.Z+4.)
                {
                    const double Scale=Scene.Range(1.,3.2);
                    Scene.Tuft(Site,Scale,Scale*Scene.Range(.66,1.55),0x716a65,7);
                    Scene.Tuft(Site+F*Scale*1.2,Scale*.85,Scale*.52,0x988875,6);
                    if(Site.Z>1900.)Scene.Tuft(Site+Up*Scale*.76,Scale*.92,Scale*.48,0xf2f4fa,6);
                }
                else if(bHigh || Kind==4)
                {
                    Scene.Pine(Site,Scene.Range(8.,13.),false);
                    Scene.Pine(Foot(Sign*(W+3.4))+F*2.,Scene.Range(6.,9.),false);
                }
            }
        }
        if(bAlpine) continue;
        for(double Sign:{-1.,1.})
        {
            if(bCoast && Sign<0.) continue;
            if(bTown)
            {
                if(Plot%2==0 && (Sign>0. || Scene.Range()<.51))
                {
                    FVector L=Foot(Sign*12.26);
                    L.Z=FMath::Max(C.Z-.25,L.Z)+.18;
                    Scene.Villa(L,-Sign*F,bCoast || Scene.Range()<.38);
                }
                else if(Plot%2 && Scene.Range()<.79)
                    Scene.Pine(Foot(Sign*8.41),Scene.Range(6.38,9.16),true);
                continue;
            }
            if(Scene.Range()>(bHigh?.81:1.)*Density) continue;
            const double Offset=Scene.Range(8.5,13.1)*Sign;
            const FVector L=Foot(Offset);
            if(bHigh && L.Z<C.Z-.3 && Scene.Range()<.76) continue;
            if(bHigh) Scene.Pine(L,Scene.Range(6.9,12.75),false);
            else if((Kind==4 || Kind==2) && Scene.Range()<.6)
                Scene.Pine(L,Scene.Range(7.1,10.7),true);
            else Scene.Grove(L,bCitrus);
            if(!bMountain && Density>.65 && (bVillage || Kind==2))
                Scene.Grove(Foot(Sign*Scene.Range(17.1,22.8)),bCitrus);
        }
    }
}
