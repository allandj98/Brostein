#include "FtpLandmarks.h"
#include "FtpCourse.h"
#include "FtpLandscape.h"
#include "SolaraMesh.h"
#include "SolaraRoad.h"
#include "Math/RandomStream.h"
#include <cmath>

namespace FtpScenery
{
constexpr double Tau=6.283185307179586;
const FVector Z(0.,0.,1.);
const FColor Navy(20,39,55), Cream(252,245,222), Red(242,73,37), Ice(218,235,243);
const FColor Teal(5,165,164), Amber(255,180,52), Iron(66,78,89);
FVector Rad(double Angle) { return FVector(std::cos(Angle),std::sin(Angle),0.); }
FVector Rot(const FVector& V) { return FVector(-V.Y,V.X,0.); }
FColor Tint(uint32 RGB,double Exposure=1.)
{
    auto Byte=[Exposure](uint32 V){return uint8(FMath::Min((V&255)*Exposure+.5,255.));};
    return FColor(Byte(RGB>>16),Byte(RGB>>8),Byte(RGB));
}

// Continuous strokes in a 6 x 9 cell. Geometry rather than textures keeps the
// lettering independent of UI resolution, font cooking and temporal mip bias.
const char* Letter(TCHAR Ch)
{
    switch(Ch)
    {
        case 'A': return "00294960 1353";
        case 'F': return "000969 0454";
        case 'H': return "0009 0464 6069";
        case 'I': return "1959 3930 1050";
        case 'L': return "090060";
        case 'O': case '0': return "100108195968615010";
        case 'P': return "00095968655404";
        case 'R': return "00095968655404 3460";
        case 'S': return "685919080615546361501001";
        case 'T': return "0969 3930";
        case 'M': return "0009356960";
        case 'K': return "0009 0269 2460";
        case '1': return "173930 1050";
        case '2': return "070819596866010060";
        case '3': return "08195968665424 24546361501001";
        case '4': return "490363 5950";
        case '5': return "6909055564615000";
        case '6': return "6959190702105061645505";
        case '%': return "0069 0907272909 4262604042";
        case ':': return "3636 3232";
        default: return "";
    }
}
struct FDetail
{
    FSolaraMesh& M;
    const TArray<FVector>& Path;
    FRandomStream Seed{17};

    double R(double Min=0.,double Max=1.) { return Min+(Max-Min)*Seed.FRand(); }
    void Gradient(FVector A,FVector B,FVector C,FColor Base,FColor Tip)
    {
        const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        const int32 I=M.Vertex(A,Base,N); M.Vertex(B,Base,N); M.Vertex(C,Tip,N);
        M.Face(I,I+1,I+2);
    }
    void Text(FVector P,FVector Right,const TCHAR* Label,double Height,FColor C)
    {
        const double Unit=Height/10.6;
        P-=Right*((FCString::Strlen(Label)-1)*4.65+3.)*Unit+Z*(4.5*Unit);
        for(; *Label; ++Label,P+=Right*(9.3*Unit))
        {
            const char* D=Letter(*Label);
            FVector Prev=FVector::ZeroVector;
            bool bJoin=false;
            while(*D)
            {
                if(*D==' ') { bJoin=false; ++D; continue; }
                const FVector Here=P+(Right*(D[0]-'0')+Z*(D[1]-'0'))*Unit;
                if(bJoin)
                {
                    const FVector V=Here-Prev;
                    const double H=FVector::DotProduct(V,Right);
                    const FVector Direction=V.IsNearlyZero()?Right:V.GetSafeNormal();
                    const FVector W=(V.IsNearlyZero()?Z:(Right*(-V.Z)+Z*H).GetSafeNormal())*(Unit*.81);
                    const FVector A=Prev-Direction*(.73*Unit), B=Here+Direction*(.73*Unit);
                    M.Quad(A-W,A+W,B+W,B-W,C);
                }
                Prev=Here; bJoin=true; D+=2;
            }
        }
    }
    // Local x points uphill along the course, y toward the sea. All offsets
    // and details are in metres. The path itself is in engine centimetres.
    struct FFrame
    {
        FVector P,F,Y;
        double Along,Yaw;
        FFrame(const TArray<FVector>& Samples,int32 I)
        {
            P=Samples[I]*.01;
            Y=SolaraRoad::RightAt(Samples,I);
            F=-Rot(Y);
            Yaw=std::atan2(F.Y,F.X); Along=I*2.;
        }
        FVector At(double X,double Side,double H) const { return P+F*X+Y*Side+Z*H; }
        FVector Ground(double Side) const
        {
            FVector Pt=P+Y*Side;
            Pt.Z=FtpHeight(P,Y,Along,Side);
            return Pt;
        }
    };

    void Arch(const FFrame& A,bool bHill,bool bTop)
    {
        const FColor Accent=bTop?Red:bHill?Amber:Teal;
        const double Span=3.84;
        auto Box=[&](double X,double Y,double H,double W,double D,double T,FColor C)
        {
            M.Box(A.At(X,Y,H),FVector(W,D,T),C,A.Yaw);
        };
        for(double S:{-1.,1.})
        {
            const double Edge=S*Span;
            Box(0.,Edge,.14,.59,.38,.32,Iron);
            Box(0.,Edge,2.05,.245,.236,1.96,Navy);
            Box(-.263,Edge,2.25,.024,.16,1.71,Accent);
            Box(0.,Edge,.68,.265,.258,.44,Accent);
            for(int32 K=0;K<3;++K)
            {
                const FVector Q=A.At(-.298,Edge,.55+.205*K);
                const FVector Arm=A.Y*.148;
                M.Quad(Q-Arm,Q+Z*.104,Q+Z*.17,Q-Arm+Z*.066,Cream);
                M.Quad(Q+Arm,Q+Z*.104,Q+Z*.17,Q+Arm+Z*.066,Cream);
            }
            for(double X:{-.18,.18})
                M.Tube(A.At(X,Edge,3.02),A.At(X,S*2.69,4.08),.092,.092,Accent,6);
            for(int32 J=0;J<6;++J)
            {
                const FVector T=A.At(.38,Edge,1.12+.5*J);
                M.Tube(T,T+A.Y*((J%2?.31:-.31)*S)+Z*.49,.034,.034,Ice,4);
            }
            Box(.38,Edge,2.56,.038,.044,1.48,Iron);
        }
        Box(0.,0.,4.42,.301,4.14,.574,Navy);
        Box(0.,0.,4.99,.327,4.16,.045,Accent);
        Box(0.,0.,3.88,.327,4.16,.054,Accent);
        for(double S:{-1.,1.})
        {
            if(bTop)
            {
                for(int32 J=0;J<5;++J)
                    for(int32 K=0;K<4;++K)
                        if((J+K)%2==0) Box(-.315,S*(2.98+.236*K),4.049+.188*J,.018,.118,.094,Cream);
            }
            else
            {
                for(int32 J=0;J<3;++J)
                {
                    const FVector Q=A.At(-.327,S*(2.77+.35*J),4.44);
                    const FVector E=A.Y*S;
                    for(double K:{-1.,1.})
                        M.Quad(Q,Q+E*.19,Q+E*.47+Z*(K*.421),Q+E*.28+Z*(K*.421),J==0?Cream:Accent);
                }
            }
        }
        Text(A.At(-.335,0.,4.453),A.Y,bHill?TEXT("FTP HILL"):TEXT("SOLARA"),.765,Cream);
        if(bTop) Box(0.,.05,5.07,.352,4.13,.064,Ice);
        // Follow the crowned tarmac under the timing stripe, including the
        // abrupt switch from ascent to descent at the pass.
        for(int32 J=0;J<30;++J)
        {
            const double V=(J-15)*.20, W=V+.20;
            const auto Point=[&](double X,double Y)
            {
                return A.At(X,Y,.032-.028*FMath::Square(Y/3.35));
            };
            for(int32 K=0;K<2;++K)
            {
                const double X=(K-1)*.2;
                M.Quad(Point(X,V),Point(X+.2,V),Point(X+.2,W),Point(X,W),(J+K)%2?Cream:Navy);
            }
        }
    }

    void Board(const FFrame& A,const TCHAR* Label,FColor Accent)
    {
        // A clear line of sight from the right-hand lane without projecting
        // the lower edge of the board or its bracket over the pavement.
        const double W=FMath::Max(.68,FCString::Strlen(Label)*.173+.14);
        const FVector Q=A.At(0.,4.11+W,1.93);
        M.Box(Q,FVector(.067,W,.345),Navy,A.Yaw);
        M.Box(Q+Z*.349,FVector(.08,W,.049),Accent,A.Yaw);
        Text(Q-A.F*.08,A.Y,Label,.35,Cream);
        for(double S:{-1.,1.})
        {
            const FVector Foot=Q+A.Y*(S*W*.74)+A.F*.05;
            M.Tube(Foot-Z*2.37,Foot-Z*.276,.043,.043,Iron,5);
        }
    }

    void Pennant(const FFrame& A,double Side,FColor C)
    {
        const FVector Base=A.At(0.,Side*4.36,-.15);
        M.Tube(Base,Base+Z*3.45,.043,.022,Navy,5);
        const FVector Turn=A.Y*(Side*.82)+A.F*.49;
        const auto Edge=[&](double T)
        {
            return Base+Z*(.57+2.88*T)+Turn*(.49+.21*std::sin(3.35*T))
                   +A.F*(.079*std::sin(T*10.7)+.155*T);
        };
        for(int32 K=0;K<9;++K)
        {
            const double U=K/9., V=(K+1)/9.;
            const FVector B=Base+Z*(.57+2.88*U), D=B+Z*.32;
            M.Quad(B,D,Edge(V),Edge(U),K==6?Cream:K>6?Navy:C);
        }
    }

    // Irregular, drooping branch whorls. Snow sits on separate shelves that
    // stop before the dark tips, leaving shadow gaps between the boughs.
    void Fir(FVector Base,double H,bool bClose)
    {
        const FVector Lean=Rad(R(0.,Tau))*R(.0,.042);
        const double Spin=R(0.,Tau), Snow=FMath::Clamp((Base.Z-R(291.,328.))/79.,0.,1.);
        const uint32 FirColour=R()<.53?0x305951:0x295547;
        const int32 Layers=bClose?9:6;
        const int32 Count=bClose?7:6;
        const double Girth=H*R(.117,.202), Brightness=R(.77,1.16);
        M.Tube(Base-Z*.83,Base+(Z+Lean)*H,.017*H,.009,Tint(0x684f40),6);
        for(int32 L=0;L<Layers;++L)
        {
            const double T=double(L)/Layers;
            const double Radius=Girth*(1.-.84*T)*R(.9,1.08);
            const double U=.16+.78*T;
            const FVector Pivot=Base+(Z+Lean)*(H*U);
            const FVector Top=Pivot+Z*(H*FMath::Min(.22-.074*T,1.-U));
            for(int32 J=0;J<Count;++J)
            {
                const FVector D=Rad(Spin+L*1.64+(J+R(-.13,.13))*Tau/Count);
                const FVector W=Rot(D)*(.53*Radius);
                const FVector Tip=Pivot+D*Radius*R(.91,1.29)-Z*(H*R(.039,.096)*(1.-.55*T));
                const FVector Edge=Pivot+D*Radius*.69;
                const FVector A=Edge+W-Z*(H*R(.003,.045)),B=Edge-W-Z*(H*R(.008,.054));
                const double Bright=Brightness*R(.85,1.17)*(.93+T*.27);
                const FColor Green=Tint(FirColour,Bright),Shade=Tint(FirColour,.58*Brightness);
                Gradient(Top,B,Tip,Shade,Green);
                Gradient(Top,Tip,A,Shade,Green);
                if(bClose)
                {
                    const FVector Fringe=Tip-W*.34-Z*(H*.018);
                    Gradient(Top,B,Fringe,Shade,Tint(0x416955,Bright));
                    Gradient(A,Tip,Tip+W*.4+Z*(H*.014),Green,Tint(0x558363,Bright));
                    Gradient(A,B,Pivot,Shade,Shade);
                }
                if(Snow>R(.015,.72))
                {
                    const FVector Crest=Top+Z*R(.034,.098);
                    const FVector End=Tip+(Top-Tip)*R(.06,.24)+Z*.065;
                    const FVector V=(Crest+End)*.5+Z*(H*.025);
                    const FVector U1=A+Z*.05,U2=B+Z*.05;
                    const FColor Frost=Tint(0xe7f2fb,R(.92,1.05));
                    Gradient(Crest,U2,V,Ice,Frost);
                    Gradient(V,U2,End,Frost,Tint(0xbad1e4));
                    Gradient(Crest,V,U1,Ice,Frost);
                    Gradient(U1,V,End,Frost,Tint(0xbad1e4));
                }
            }
        }
    }
    void Palm(FVector Base,double H,FVector Inland)
    {
        // Sweep toward the sea and fan the fronds along curved, split ribs.
        const FVector Lean=Rad(R(0.,Tau))*R(.03,.146)-Inland*.044;
        const auto Stem=[&](double T){ return Base+Z*((H+.45)*T-.45)+Lean*(T*T*H); };
        for(int32 J=0;J<9;++J)
        {
            const double T=J/9.;
            const double Width=H*(.032-.016*T);
            M.Tube(Stem(T),Stem(T+1./9.),Width+.012,Width-.019,Tint(0x986d4c,R(.82,1.14)),7);
        }
        const FVector Hub=Stem(1.);
        const double Angle=R(0.,Tau);
        for(int32 J=0;J<14;++J)
        {
            const FVector D=Rad(Angle+J*2.39996), W=Rot(D);
            const double Raise=J/13., Length=H*(.419-.146*Raise)*R(.81,1.18);
            const auto Curve=[&](double T)
            {
                return Hub+(D*T+W*(.134*T*T)+Z*((1.614*Raise+.56)*T-.984*T*T))*Length;
            };
            const double Hue=R(.85,1.14);
            const uint32 Pigment=J<2?0x938145:J%3==0?0x899a45:0x4b823c;
            for(int32 K=0;K<6;++K)
            {
                const double T=K/6., V=(K+1)/6.;
                const FVector A=Curve(T),B=Curve(V);
                for(double S:{-1.,1.})
                {
                    const auto Edge=[&](double U)
                    {
                        const double Scale=.123*std::sin(U*3.137)+.015;
                        return Curve(U+.1)+(W*S-Z*.73)*(Scale*Length);
                    };
                    const FVector U1=Edge(T),U2=Edge(V);
                    M.Quad(A,B,U2,U1,Tint(Pigment,Hue*(.83+K*.042)));
                    Gradient(U1,U2,U2+(D*.65+W*S-Z*.4)*(R(.023,.072)*Length),
                             Tint(Pigment,Hue),Tint(Pigment,Hue*1.21));
                }
            }
        }
    }
    void Cypress(FVector Base,double H)
    {
        const FVector Lean=Rad(R(0.,Tau))*R(.018,.059);
        const uint32 Leaf=R()<.5?0x385e38:0x335645;
        const double Spin=R(0.,Tau);
        M.Tube(Base-Z*.63,Base+Z*(H*.37),H*.018,H*.011,Tint(0x65533d),6);
        constexpr double Width[]={.023,.078,.096,.084,.072,.045,.021,.001};
        const auto Point=[&](int32 J,int32 K)
        {
            const double T=J/7., A=Spin+K*Tau/8.;
            return Base+H*(Z*(.12+.88*T)+Lean*T*T+Rad(A)*(Width[J]*(1.+.138*std::sin(J*1.25+3.*A))));
        };
        for(int32 J=0;J<7;++J)
            for(int32 K=0;K<8;++K)
            {
                const FVector A=Point(J,K),B=Point(J,K+1),C=Point(J+1,K+1),D=Point(J+1,K);
                M.Quad(A,B,C,D,Tint(Leaf,R(.72,.94)+J*.055));
                if(J>0 && J<6)
                    M.Tri(A,B,(D+C)*.5+Rad(Spin+(K+.5)*Tau/8.)*(.021*H),Tint(Leaf,R(.88,1.26)));
            }
    }
    void FlowerBox(FVector P,const FVector& X,double Angle,double Size)
    {
        M.Box(P,FVector(Size,.21,.145),Tint(0xaf563a),Angle);
        M.Box(P+Z*.122,FVector(Size+.035,.233,.047),Tint(0xda8a5d),Angle);
        const uint32 Blossom=R()<.56?0xe5335d:0xf79d42;
        for(int32 J=0;J<15;++J)
        {
            const FVector Start=P+X*R(-Size,Size)+Rot(X)*R(-.162,.162)+Z*.139;
            const FVector Bud=Start+Z*R(.09,.36)+Rad(Tau*R())*.155;
            const FVector W=Rad(Tau*R())*.147;
            Gradient(Start-W,Start+W,Bud,Tint(0x224d37),Tint(0x769441));
            Gradient(Start-Rot(W),Start+Rot(W),Bud-Z*.04,Tint(0x1e4a38),Tint(0x577e34));
            if(J%3)
            {
                const FVector U=W*.54,V=(Z+Rot(W)*2.)*.074;
                M.Quad(Bud-U,Bud+V,Bud+U,Bud-V,Tint(Blossom,R(.79,1.14)));
                M.Tri(Bud+U,Bud+V,Bud+Rot(U),Tint(Blossom,1.22));
            }
        }
    }

    void House(const FFrame& A,bool bLodge)
    {
        const double W=bLodge?5.5:R(3.89,5.76), D=bLodge?3.21:R(2.74,3.3);
        const int32 Floors=bLodge?2:Seed.RandRange(1,3);
        const double Eave=Floors*3.04+.18, Rise=bLodge?2.57:D*.428;
        const FVector X=A.F,Y=A.Y;
        const FVector P=A.Ground(-10.67)+Z*.26;
        const bool Snow=P.Z>320.;
        constexpr uint32 Plaster[]={0xffebcc,0xfff7e1,0xe39874,0xffd192,0xf1c9b2};
        constexpr uint32 Trim[]={0x1c6d72,0x314e6c,0x366455,0x974731,0x146d8f};
        const FColor Walls=Tint(bLodge?0xb1825b:Plaster[Seed.RandRange(0,4)]);
        const FColor Paint=Tint(bLodge?0x674437:Trim[Seed.RandRange(0,4)]);
        const FColor Roof=Tint(Snow?0xeaf3fb:bLodge?0x5a514d:0xbf5833);
        const FColor Frame=Tint(bLodge?0x493432:0x81523f);
        auto At=[&](double U,double V,double H){ return P+X*U+Y*V+Z*H; };
        auto Box=[&](double U,double V,double H,double Length,double Depth,double Height,FColor C)
        {
            M.Box(At(U,V,H),FVector(Length,Depth,Height),C,A.Yaw);
        };
        Box(0.,0.,Eave*.5-.1,W,D,Eave*.5+.1,Walls);
        Box(0.,0.,-1.93,W+.14,D+.16,2.06,Tint(0xa28f7c));
        Box(0.,0.,Eave-.09,W+.27,D+.28,.126,Frame);
        const double Lip=W+.49;
        for(double S:{-1.,1.})
        {
            M.Tri(At(W*S,D,Eave),At(W*S,-D,Eave),At(W*S,0.,Eave+Rise),Walls);
            const FVector U=At(-Lip,0.,Eave+Rise),V=At(Lip,0.,Eave+Rise);
            const FVector B=At(Lip,S*(D+.62),Eave-.15),C=At(-Lip,S*(D+.62),Eave-.15);
            M.Quad(U,V,B,C,Roof);
            const FVector Edge=Z*(Snow?.26:.126);
            M.Quad(B,C,C-Edge,B-Edge,Snow?Tint(0xbdd0e0):Frame);
            M.Quad(U,C,C-Edge,U-Edge,Snow?Ice:Frame);
            M.Quad(V,B,B-Edge,V-Edge,Snow?Ice:Frame);
            M.Tube(B-Edge,C-Edge,.076,.076,Frame,6);
            if(!bLodge && S>0.)
                for(double K=-Lip+.08;K<Lip;K+=.292)
                {
                    const FVector T=At(K,0.,Eave+Rise),G=At(K,D+.63,Eave-.15);
                    M.Quad(T-X*.108,G-X*.11,G+Z*.086,T+Z*.067,Tint(0xc25832,R(.76,1.01)));
                    M.Quad(T+X*.108,G+X*.11,G+Z*.086,T+Z*.067,Tint(0xdf7241,R(.85,1.08)));
                    M.Tri(G-X*.11,G+X*.11,G+Z*.086,Frame);
                }
            M.Tube(At(W*S,D+.13,-1.),At(W*S,D+.13,Eave-.1),.074,.074,Frame,6);
            for(int32 J=0;J<Floors;++J)
            {
                const double H=J*3.04+1.72;
                for(double Side:{-1.,1.})
                {
                    const FVector Q=At((W+.036)*S,Side*D*.51,H);
                    M.Box(Q,FVector(.046,.52,.74),Navy,A.Yaw);
                    M.Box(Q+X*S*.061+Z*.11,FVector(.038,.54,.036),Cream,A.Yaw);
                    M.Box(Q+X*S*.061,FVector(.038,.033,.74),Cream,A.Yaw);
                    M.Box(Q-Z*.79,FVector(.141,.638,.054),Cream,A.Yaw);
                    for(double L:{-1.,1.})
                        M.Box(Q+Y*(L*.75),FVector(.074,.172,.76),Paint,A.Yaw);
                }
            }
        }
        Box(W*.6,-.72,Eave+Rise-.25,.316,.334,1.19,Paint);
        Box(W*.6,-.72,Eave+Rise+.94,.418,.423,.119,Roof);
        if(bLodge)
            for(double H=.32;H<Eave;H+=.286)
                Box(0.,D+.006,H,W,.014,.018,Tint(0x94684c));
        for(int32 J=0;J<Floors;++J)
        {
            const double H=1.67+J*3.04;
            for(int32 K=-1;K<=1;++K)
            {
                const double U=K*W*.65;
                if(!K && !J)
                {
                    Box(0.,D+.056,1.14,.76,.061,1.14,Paint);
                    Box(0.,D+.132,1.75,.589,.033,.322,Navy);
                    Box(.47,D+.179,1.08,.052,.041,.12,Amber);
                    Box(0.,D+.139,2.39,.926,.19,.097,Frame);
                    for(int32 T=0;T<4;++T)
                        Box(0.,D+.33+T*.314,-1.33-.155*T,1.06+.069*T,.175,1.43,Cream);
                    continue;
                }
                Box(U,D+.031,H,.666,.051,.841,Cream);
                Box(U,D+.087,H,.582,.052,.786,(bLodge && R()<.6)?Tint(0xffb95a):Tint(0x305369));
                Box(U,D+.159,H,.037,.022,.786,Cream);
                Box(U,D+.159,H+.175,.582,.022,.037,Cream);
                for(double S:{-1.,1.})
                {
                    const double G=U+.912*S;
                    Box(G,D+.068,H,.206,.067,.857,Paint);
                    for(int32 L=0;L<6;++L)
                    {
                        const FVector Q=At(G,D+.14,H-.65+.252*L);
                        M.Quad(Q-X*.172,Q+X*.172,Q+X*.172+Z*.033,Q-X*.172+Z*.033,Navy);
                    }
                }
                Box(U,D+.105,H-.88,.767,.193,.069,Cream);
                if(!bLodge && (K || J) && R()<.55)
                    FlowerBox(At(U,D+.36,H-.677),X,A.Yaw,.536);
            }
            if(J==1 && (bLodge || R()<.54))
            {
                Box(0.,D+.61,3.26,W+.14,.689,.128,Frame);
                Box(0.,D+1.23,4.24,W,.067,.054,Snow?Ice:Frame);
                for(double L=-W;L<=W;L+=.26)
                    M.Tube(At(L,D+1.23,3.35),At(L,D+1.23,4.21),bLodge?.085:.029,bLodge?.085:.029,Frame,4);
            }
        }
        if(!bLodge && R()<.76)
        {
            for(int32 J=0;J<21;++J)
            {
                const double U=.9*W*(2.*J/21.-1.),V=U+1.8*W/21.;
                const FColor Canvas=J%2?Cream:Paint;
                M.Quad(At(U,D,2.97),At(V,D,2.97),At(V,D+1.84,2.53),At(U,D+1.84,2.53),Canvas);
                M.Quad(At(U,D+1.84,2.53),At(V,D+1.84,2.53),At(V,D+1.84,2.338),At(U,D+1.84,2.338),Canvas);
            }
        }
        if(!bLodge)
            for(double Side:{-1.,1.})
            {
                Box(Side*W*.68,D+1.62,-.38,1.21,.364,.73,Tint(0xc3a17e));
                FlowerBox(At(Side*W*.68,D+1.62,.48),X,A.Yaw,1.06);
            }
    }

    void Beacon(const FFrame& A)
    {
        const FVector P=A.Ground(11.)+Z*.59;
        M.Tube(P-Z*5.6,P,4.31,4.18,Tint(0x998269),18);
        M.Tube(P,P+Z*.23,4.2,4.2,Cream,18);
        for(int32 K=0;K<6;++K)
        {
            const double H=3.*K;
            M.Tube(P+Z*H,P+Z*(H+3.),3.11-.212*K,2.898-.212*K,K%2?Red:Cream,22);
            for(int32 L=0;L<3;++L)
            {
                const double Angle=L*Tau/3.+.52;
                const FVector Q=P+Z*(H+1.56)+Rad(Angle)*(3.-.212*K);
                M.Box(Q,FVector(.086,.266,.586),Navy,Angle);
                M.Box(Q-Z*.586,FVector(.128,.346,.095),Cream,Angle);
            }
        }
        const FVector Deck=P+Z*18.33;
        M.Tube(Deck-Z*.52,Deck,2.04,2.73,Navy,18);
        M.Tube(Deck,Deck+Z*2.63,1.52,1.52,Tint(0xffdd7b),12);
        for(int32 J=0;J<14;++J)
        {
            const FVector F=Rad(J*Tau/14.),G=Rad((J+1)*Tau/14.);
            M.Tube(Deck+F*1.53,Deck+F*1.53+Z*2.63,.082,.082,Navy,5);
            M.Tube(Deck+F*2.59,Deck+F*2.59+Z*1.08,.046,.046,Cream,5);
            for(double H:{.51,1.08}) M.Tube(Deck+F*2.59+Z*H,Deck+G*2.59+Z*H,.045,.045,Cream,5);
        }
        M.Tube(Deck+Z*2.63,Deck+Z*4.08,2.153,.163,Red,18);
        M.Tube(Deck+Z*4.08,Deck+Z*5.41,.094,.047,Navy,5);
    }
    void Sail(const FFrame& A,double Offset,double Length)
    {
        FVector Base=A.P+A.Y*Offset;
        Base.Z=-.12;
        const FVector X=Rad(A.Yaw+R(-.7,.7))*Length,Y=Rot(X),Up=Z*Length;
        const FColor Stripe=R()<.47?Red:Teal;
        for(double S:{-1.,1.})
        {
            const FVector Tail=Base-X*.45+Y*(S*.095);
            const FVector Belly=Base+Y*(S*.152);
            const FVector Bow=Base+X*.558;
            const FVector Q=Tail+Up*.12,T=Belly+Up*.106,W=Bow+Up*.163;
            M.Quad(Tail,Belly,T,Q,Navy); M.Quad(Belly,Bow,W,T,Navy);
            M.Quad(Q,T,T+Up*.021,Q+Up*.021,Stripe);
            M.Quad(T,W,W+Up*.021,T+Up*.021,Stripe);
            M.Quad(Q,T,Base+Up*.112,Base-X*.45+Up*.12,Cream);
            M.Tri(T,W,Base+Up*.112,Cream);
        }
        M.Tube(Base,Base+Up*1.283,.053,.032,Iron,6);
        M.Tube(Base+Up*.216,Base+Up*.195-X*.508,.047,.047,Iron,5);
        M.Tri(Base+Up*.216,Base+Up*1.22,Base+Up*.195-X*.508,Cream);
        const auto SailPoint=[&](double T,double U)
        {
            const double Curve=.152*std::sin(UE_PI*T)*std::sin(UE_PI*U);
            return Base+X*(.058+U*(.485-.447*T))+Up*(.256+.943*T-.109*U*(1.-T))-Y*Curve;
        };
        for(int32 K=0;K<6;++K)
            for(int32 J=0;J<4;++J)
            {
                const double U=.25*J,T=K/6.;
                M.Quad(SailPoint(T,U),SailPoint(T+1./6.,U),SailPoint(T+1./6.,U+.25),SailPoint(T,U+.25),K==2||J==0?Cream:Stripe);
            }
        M.Tri(Base+Up*1.283,Base+Up*1.209,Base+Up*1.245-X*.21,Red);
    }

    void Gondola(const FFrame& A)
    {
        // Both anchors and the suspended cabin are owned by the crossing tile.
        auto Cable=[&](double T){ return A.At(0.,-24.+T*48.,24.-12.*T-7.*T*(1.-T)); };
        for(double T:{0.,1.})
        {
            const FVector Foot=A.Ground(-24.+T*48.), Top=Cable(T);
            M.Tube(Foot-Z*1.28,Foot+Z*1.23,1.45,1.28,Tint(0xb6b7b3),8);
            M.Tube(Foot,Top,.69,.31,Iron,9);
            M.Box(Top,FVector(3.71,.38,.252),Red,A.Yaw);
            for(double S:{-1.,1.})
            {
                M.Tube(Top-Z*3.1,Top+A.F*(S*2.76),.116,.116,Iron,6);
                M.Box(Top+A.F*(S*2.74)+Z*.172,FVector(.282,1.45,.216),Navy,A.Yaw);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector Offset=A.F*(S*2.74)+Z*.48;
            for(int32 J=0;J<16;++J)
                M.Tube(Cable(J/16.)+Offset,Cable((J+1)/16.)+Offset,.048,.048,Iron,4);
            const FVector T=Cable(S>0.?.454:.746)+Offset;
            const FVector Q=T-Z*3.42;
            M.Tube(T,Q,.089,.089,Navy,6);
            M.Box(Q,FVector(1.15,1.36,1.11),Navy,A.Yaw);
            M.Box(Q-Z*.744,FVector(1.21,1.42,.384),Red,A.Yaw);
            M.Box(Q+Z*1.073,FVector(1.27,1.46,.12),Ice,A.Yaw);
            for(double G:{-1.,1.})
                for(int32 K=-1;K<=1;++K)
                    M.Box(Q+A.F*(G*1.165)+A.Y*(K*.81)+Z*.364,FVector(.035,.366,.512),
                          Tint(K?0x41607a:0x6e91a1),A.Yaw);
        }
    }
    void Barrier(const FFrame& A,const FFrame& B,int32 D)
    {
        const bool Coast=A.P.Z<20.,High=A.P.Z>305.;
        const double Edge=3.875;
        if(Coast)
        {
            if((D/188)%4==1) return;
            // Alternating warm limestone coping stones on the sea wall.
            const FColor Stone=Tint(0xbfa583,R(.91,1.08));
            const FColor Top=Tint(0xe4cda7,R(.94,1.05));
            const auto Strip=[&](double V,double H,double W,double T,FColor C)
            {
                M.Quad(A.At(0.,V,H),B.At(0.,V,H),B.At(0.,W,T),A.At(0.,W,T),C);
            };
            Strip(Edge-.19,-.102,Edge-.19,.47,Stone);
            Strip(Edge+.19,.47,Edge+.19,-.102,Stone);
            Strip(Edge-.212,.395,Edge-.212,.512,Top);
            Strip(Edge-.212,.512,Edge+.212,.512,Top);
            Strip(Edge+.212,.512,Edge+.212,.395,Top);
            for(const FFrame* L:{&A,&B})
                M.Quad(L->At(0.,Edge-.19,-.09),L->At(0.,Edge+.19,-.09),
                       L->At(0.,Edge+.19,.51),L->At(0.,Edge-.19,.51),Stone);
            const FColor Joint=Tint(0x8f795e);
            M.Tube(A.At(0.,Edge-.19,.162),B.At(0.,Edge-.19,.162),.012,.012,Joint,4);
            for(int32 K=0;K<2;++K)
            {
                const double T=K?.268:.761;
                const FVector Q=A.At(0.,Edge-.19,.04+K*.24)*(1.-T)+B.At(0.,Edge-.19,.04+K*.24)*T;
                M.Tube(Q-Z*.118,Q+Z*.118,.012,.012,Joint,4);
            }
        }
        else if(A.P.Z>90. || D/172%3!=0)
        {
            const FColor Metal=High?Tint(0x8197aa):Tint(0xa6aeaf);
            for(int32 K=0;K<4;++K)
            {
                const double H=.405+K*.077;
                const double V=Edge+(K%2?.067:0.);
                const double W=Edge+(K%2?0.:.067);
                M.Quad(A.At(0.,V,H),B.At(0.,V,H),B.At(0.,W,H+.077),A.At(0.,W,H+.077),K%2?Metal:Iron);
            }
            M.Tube(A.At(0.,Edge,.724),B.At(0.,Edge,.724),.039,.039,High?Ice:Metal,5);
            if(D%4==0) M.Box(A.At(0.,Edge+.131,.32),FVector(.07,.061,.437),Iron,A.Yaw);
        }
        if(D%32==0)
            for(double S:{-1.,1.})
            {
                const double Height=High?1.84:.93;
                const FVector P=A.At(0.,S*4.19,Height);
                M.Tube(P-Z*(Height+.19),P,.063,.048,Cream,5);
                M.Tube(P-Z*.232,P,.067,.062,Navy,5);
                M.Box(P-A.F*.062-Z*.106,FVector(.02,.041,.064),S>0.?Amber:Cream,A.Yaw);
                if(High)
                    for(int32 J=0;J<3;++J)
                        M.Tube(P-Z*(.392+.41*J),P-Z*(.214+.41*J),.063,.063,Red,5);
            }
    }

    void District(const FFrame& A,int32 D)
    {
        using namespace FtpHill;
        const int32 Town=D<360 || D>Finish-250 ? 1 :
            (D>2460 && D<2670) || (D>8100 && D<8310) ||
            (D>HillStart-334 && D<HillStart-100) ||
            (D>Coast+1160 && D<Coast+1390) || (D>Finish-3700 && D<Finish-3490) ? 2 : 0;
        const double H=A.P.Z;
        const bool Coastline=H<22.;
        const bool BeaconArea=D<134 || (D>Finish-3620 && D<Finish-3460);
        if(Town && D%20==0)
        {
            if(R()<.77 || D<80) House(A,false);
            else Cypress(A.Ground(-7.12),R(6.,11.9));
            if(Coastline && (!BeaconArea || D<40))
                Palm(A.Ground(7.6),R(6.2,8.7),-A.Y);
        }
        if(Town || D%10!=0) return;
        const double Density=.52+.21*std::sin(.023*D)+.16*std::cos(.0056*D);
        if(Coastline)
        {
            if(R()<Density+.14)
            {
                if(R()<.51) Palm(A.Ground(R(-11.7,-6.48)),R(5.8,9.6),-A.Y);
                else Cypress(A.Ground(R(-10.3,-6.2)),R(5.7,11.6));
            }
            if(R()<Density) Cypress(A.Ground(R(-22.6,-15.5)),R(6.9,12.8));
            if(!BeaconArea && R()<.47*Density)
                Palm(A.Ground(R(6.98,12.33)),R(5.5,8.5),-A.Y);
            return;
        }
        if(std::abs(D-Summit)<45. || std::abs(D-Summit+1040.)<21. ||
           std::abs(D-Summit-2520.)<17. || std::abs(D-HillStart-2340.)<17.) return;
        const double Height=H>372.?R(4.5,8.1):R(6.,13.4);
        if(R()<Density+.11)
        {
            if(H<R(64.,113.)) Cypress(A.Ground(R(-10.7,-6.8)),Height);
            else Fir(A.Ground(R(-9.8,-7.38)),Height,true);
        }
        if(R()<Density) Fir(A.Ground(R(-24.,-15.)),R(7.,15.3),false);
        if(R()<.54*Density)
            Fir(A.Ground(R(7.8,15.7)),Height,false);
    }

    void Build(int32 First,int32 Last)
    {
        using namespace FtpHill;
        const int32 Length=FMath::RoundToInt(Finish);
        for(int32 I=First;I<Last;++I)
        {
            const int32 D=((I-64)*2+Length)%Length;
            const FFrame A(Path,I);
            Seed.Initialize(971*D+1471);
            const auto Near=[D](double Station){return std::abs(D-Station)<1.;};
            const bool bFinish=D==0;
            if(bFinish || Near(HillStart) || Near(Summit)) Arch(A,!bFinish,Near(Summit));
            if(Near(WarmEnd)) Board(A,TEXT("5%"),Amber);
            if(Near(RiseEnd)) Board(A,TEXT("0%"),Teal);
            if(Near(HillStart-1000.)) Board(A,TEXT("1 KM"),Amber);
            if(Near(HillStart-500.)) Board(A,TEXT("500 M"),Amber);
            if(Near(HillStart-100.)) Board(A,TEXT("100 M"),Amber);
            if(Near(HillStart+20.)) Board(A,TEXT("6%"),Amber);
            if(Near(Summit-4500.)) Board(A,TEXT("15:00"),Amber);
            if(Near(Summit-3000.)) Board(A,TEXT("10:00"),Amber);
            if(Near(Summit-1500.)) Board(A,TEXT("5:00"),Red);
            if(Near(Summit-600.)) Board(A,TEXT("2:00"),Red);
            if(Near(Summit-300.)) Board(A,TEXT("1:00"),Red);
            if(Near(Summit-150.)) Board(A,TEXT("0:30"),Red);
            if(Near(Coast)) Board(A,TEXT("0%"),Teal);
            if(Near(Finish-1000.)) Board(A,TEXT("1 KM"),Teal);
            if(Near(Finish-500.)) Board(A,TEXT("500 M"),Teal);
            if(Near(Finish-100.)) Board(A,TEXT("100 M"),Teal);
            const int32 StartDist=FMath::Min(D,Length-D);
            const double Gap=FMath::Min3(double(StartDist),std::abs(D-HillStart),std::abs(D-Summit));
            if(Gap>=2. && Gap<=64. && int32(Gap)%10==0 && !Near(HillStart+20.))
                for(double Side:{-1.,1.})
                    Pennant(A,Side,StartDist<=64?Teal:(D<Summit-100.?Amber:Red));
            if(Gap>2. && Path.IsValidIndex(I+1)) Barrier(A,FFrame(Path,I+1),D);
            if(Near(84.) || Near(Finish-3500.)) Beacon(A);
            if(A.P.Z<11. && (D%670==160 || D%1230==340)) Sail(A,R(59.,139.),R(10.3,16.8));
            if(Near(Summit-1040.)) Gondola(A);
            if(Near(Summit+24.) || Near(HillStart+2340.) || Near(Summit+2520.)) House(A,true);
            Seed.Initialize(719*D+413);
            District(A,D);
        }
    }
};
}

void BuildFtpLandmarks(FSolaraMesh& Mesh,const TArray<FVector>& PathCm,int32 First,int32 Last)
{
    if(First<0 || Last<=First || Last>=PathCm.Num()) return;
    FtpScenery::FDetail{Mesh,PathCm}.Build(First,Last);
}
