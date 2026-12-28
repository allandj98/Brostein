#include "SolernaPavement.h"
#include "SolaraMesh.h"

namespace SolernaRoad
{
    const FVector Z(0.,0.,1.);
    const FColor Chalk(238,237,220), Ink(31,46,62), Amber(247,170,42),
        Alloy(166,177,186), Steel(92,110,124);
    const FColor Districts[]={FColor(23,183,191),FColor(239,151,46),
        FColor(113,184,74),FColor(244,89,52),FColor(70,168,221)};

    static FColor Tone(FColor C,double Light)
    {
        auto Byte=[Light](uint8 V){return uint8(FMath::Clamp(Light*V+.5,0.,255.));};
        return FColor(Byte(C.R),Byte(C.G),Byte(C.B));
    }

    struct FRow
    {
        FVector Centre,Side,Fwd;
        FRow(const TArray<FVector>& Points,int32 Index)
        {
            Centre=Points[Index]*.01;
            Fwd=(Points[FMath::Min(Index+1,Points.Num()-1)]-
                 Points[FMath::Max(0,Index-1)]).GetSafeNormal2D();
            Side=FVector::CrossProduct(Z,Fwd);
        }
        FVector At(double W,double H) const {return Centre+Side*W+Z*H;}
        double Heading() const {return FMath::Atan2(Fwd.Y,Fwd.X);}
        FVector Vault(double R,double Angle) const
        {
            return At(R*FMath::Cos(Angle),2.+R*FMath::Sin(Angle));
        }
    };

    // The first three seams are the paint edges. Adjacent bands share the
    // same crown, avoiding a separate coplanar strip over the tarmac.
    static void Surface(FSolaraMesh& M,const FRow& A,const FRow& B,
        int32 Index,double Turn,bool bOpen,bool bTunnel,double Light,int32 Kind,bool bGravel)
    {
        constexpr double Widths[]={-5.2,-4.20,-3.62,-3.35,-3.16,-3.04,-2.42,
            -1.91,-1.52,-1.07,-.63,-.063,.063,.63,1.07,1.52,1.91,2.42,3.04,
            3.16,3.35,3.62,4.20,5.2};
        auto Crown=[](double W)
        {
            const double V=FMath::Abs(W);
            if(V<=3.35) return -.006*FMath::Square(V/1.52);
            return -.006*FMath::Square(3.35/1.52)-.151*(V-3.35)/1.85;
        };
        const double Shade=.987+.013*FMath::Cos(Index*.036)+.009*FMath::Sin(Index*.081);
        const FColor Stone=Kind==0?FColor(190,158,114):
            (A.Centre.Z>1800.?FColor(172,179,185):FColor(154,141,118));
        for(int32 K=1;K<int32(UE_ARRAY_COUNT(Widths));++K)
        {
            const double L=Widths[K-1],R=Widths[K],W=FMath::Abs(.5*(L+R));
            const double H=Crown(L),T=Crown(R);
            const bool bRoll=(W>.65 && W<1.08) || (W>1.91 && W<2.42);
            const bool bLine=W==0. && (bTunnel || FMath::Abs(Turn)>.014 || Index%6<2);
            const int32 V=(bRoll?-3:0)+(W>=2.42?2:0);
            FColor C(82+V,86+V,93+V);
            if(W>3.35) C=W<3.62?FColor(117,119,118):
                (W<=4.20?FColor(155,151,140):Stone);
            if(bOpen && (bLine || (W>3.04 && W<3.16))) C=bTunnel?FColor(247,230,180):Chalk;
            if(bGravel && W<=3.35)
            {
                const int32 G=(Index*41+K*17)%9-(bRoll?14:0);
                C=FColor(171+G,144+G,110+G);
            }
            M.Quad(A.At(L,H),B.At(L,H),B.At(R,T),A.At(R,T),Tone(C,Light*Shade));
        }
    }

    // The outside of a bend is opposite the turn. Back-to-back panels give
    // each approach its own mirror-correct arrow even on reversed edges.
    static void Bend(FSolaraMesh& M,const FRow& A,double S)
    {
        const FVector P=A.At(S*4.59,1.44);
        M.Tube(A.At(S*4.59,-.33),P,.047,.041,Steel,5);
        M.Box(P,FVector(.057,.43,.36),Ink,A.Heading());
        for(double D:{-1.,1.})
        {
            const FVector Tip=P+A.Fwd*(.064*D)-A.Side*(.14*S);
            const FVector V=A.Side*.116;
            for(double Alt:{-1.,1.})
            {
                const FVector End=Tip+A.Side*(.284*S)+Z*(.286*Alt);
                M.Quad(Tip-V*Alt*D,Tip+V*Alt*D,End+V*Alt*D,End-V*Alt*D,Amber);
            }
        }
    }

    static void Shoulder(FSolaraMesh& M,const FRow& A,const FRow& B,
        int32 Index,int32 Kind,double Turn,int32 District)
    {
        for(double S:{-1.,1.})
        {
            const bool bBend=S*Turn>.018;
            const bool bDrop=S*FVector::DotProduct(A.Centre,A.Side)>0.;
            const bool bStone=(Kind==0 && S<0. && District%4!=1) ||
                (Kind==4 && bDrop && District%5==0);
            const bool bSteel=!bStone && (bBend || (Kind==0 && S<0.) ||
                (Kind>=2 && bDrop && (Kind==3 || District%3!=0)));
            auto Band=[&](double W0,double H0,double W1,double H1,FColor C)
            {
                const FVector P=A.At(S*W0,H0),Q=B.At(S*W0,H0);
                const FVector U=A.At(S*W1,H1),V=B.At(S*W1,H1);
                if(S>0.) M.Quad(P,Q,V,U,C); else M.Quad(U,V,Q,P,C);
            };
            if(bStone)
            {
                const int32 Grain=Index*37%17;
                const FColor Block(164+Grain,149+Grain,127+Grain);
                Band(3.76,-.19,3.76,.405,Block);
                Band(4.16,.405,4.16,-.19,Block);
                Band(3.72,.405,3.72,.54,Chalk);
                Band(3.72,.54,4.2,.54,Chalk);
                Band(4.2,.54,4.2,.405,FColor(188,176,158));
                Band(3.753,.16,3.753,.179,FColor(123,111,94));
                const double Cut=(Index%2)?.36:.58;
                const FVector Seam=FMath::Lerp(A.At(S*3.751,.173),B.At(S*3.751,.173),Cut);
                M.Tube(Seam,Seam+Z*.235,.009,.009,FColor(116,102,88),3);
                for(const FRow* End:{&A,&B})
                    M.Quad(End->At(S*3.76,-.19),End->At(S*4.16,-.19),
                           End->At(S*4.16,.53),End->At(S*3.76,.53),Block);
            }
            else if(bSteel)
            {
                // Pressed W-section steel, with post-mounted reflectors.
                Band(3.99,.38,3.86,.44,Alloy);
                Band(3.86,.44,3.94,.55,Steel);
                Band(3.94,.55,3.86,.66,Alloy);
                Band(3.86,.66,4.02,.73,FColor(205,214,222));
                if(Index%2==0)
                {
                    M.Box(A.At(S*4.02,.26),FVector(.075,.075,.45),Steel,A.Heading());
                    if(Index%6==0)
                    {
                        M.Box(A.At(S*3.96,.754),FVector(.052,.081,.077),Ink,A.Heading());
                        M.Box(A.At(S*3.96,.758),FVector(.057,.055,.048),Amber,A.Heading());
                    }
                }
            }
            else if(Index%23==0)
            {
                const double H=A.Centre.Z>1590.?1.32:.89;
                M.Box(A.At(S*4.18,.5*H-.11),FVector(.061,.073,.5*H+.08),Chalk,A.Heading());
                M.Box(A.At(S*4.18,H-.21),FVector(.063,.075,.118),Ink,A.Heading());
                M.Box(A.At(S*4.18,H-.18),FVector(.069,.047,.042),Amber,A.Heading());
            }
            if(bBend && Index%8==0) Bend(M,A,S);
        }
    }

    // The length plate is geometry so it stays readable at either entrance
    // without relying on a font asset being loaded on the streaming thread.
    static void Portal(FSolaraMesh& M,const FRow& A,double Into,int32 Metres,FColor Accent)
    {
        const FVector Look=A.Fwd*Into, Right=A.Side*Into;
        const double Yaw=A.Heading();
        const FColor Masonry(157,153,144), Coping(221,215,196);
        auto Panel=[&](double U,double H,double W,double HalfH,double D,FColor C)
        {
            const FVector P=A.Centre+Right*U+Z*H-Look*D;
            M.Quad(P-Right*W-Z*HalfH,P-Right*W+Z*HalfH,
                   P+Right*W+Z*HalfH,P+Right*W-Z*HalfH,C);
        };
        for(double S:{-1.,1.})
        {
            // Stepped retaining wings anchor the portal into the cut.
            const FVector Along=Look*1.6;
            for(int32 J=0;J<4;++J)
            {
                const double Offset=8.9+.74*J;
                const double Alt=6.6-1.32*J;
                const FVector Foot=A.At(S*Offset,-3.2)-Along*(J+.22);
                M.Box(Foot+Z*((Alt+3.2)*.5),FVector(.91,.81,(Alt+3.2)*.5),Tone(Masonry,1.-.035*J),Yaw);
                M.Box(Foot+Z*(Alt+3.31),FVector(.99,.88,.12),Coping,Yaw);
            }
            M.Box(A.At(S*6.52,3.49)+Look*.34,FVector(.38,2.12,4.08),Masonry,Yaw);
            M.Box(A.At(S*4.661,.91)-Look*.23,FVector(.25,.26,1.09),Coping,Yaw);
            M.Box(A.At(S*6.92,3.32)-Look*.10,FVector(.23,.42,3.83),Coping,Yaw);
            M.Box(A.At(S*6.92,7.07)-Look*.105,FVector(.31,.58,.25),Ink,Yaw);
            for(int32 K=0;K<6;++K) Panel(4.664*S,.16+.28*K,.152,.14,.497,K%2?Ink:Amber);
            for(int32 K=0;K<4;++K) Panel(6.92*S,2.19+1.21*K,.153,.48,.349,Accent);
        }
        constexpr int32 N=24;
        FRow Facing=A;
        Facing.Side=Right;
        for(int32 K=0;K<N;++K)
        {
            const double U=UE_DOUBLE_PI*K/N,V=UE_DOUBLE_PI*(K+1)/N;
            const FVector P=Facing.Vault(4.4,U),Q=Facing.Vault(4.4,V);
            const FVector T=Facing.At(4.4*FMath::Cos(U),7.53),B=Facing.At(4.4*FMath::Cos(V),7.53);
            M.Quad(P,Q,B,T,Masonry);
            M.Quad(P,Q,Q-Look*.48,P-Look*.48,Coping);
            M.Quad(P-Look*.48,Q-Look*.48,Facing.Vault(4.95,V)-Look*.48,
                   Facing.Vault(4.95,U)-Look*.48,K%2?Coping:Tone(Coping,.90));
            M.Quad(Facing.Vault(4.95,V),Facing.Vault(4.95,U),
                   Facing.Vault(4.95,U)-Look*.48,Facing.Vault(4.95,V)-Look*.48,Coping);
        }
        M.Box(A.At(0.,7.66)+Look*.21,FVector(.71,8.8,.18),Coping,Yaw);
        M.Box(A.At(0.,7.92)+Look*.23,FVector(.53,8.62,.082),Accent,Yaw);
        M.Box(A.At(0.,7.27)-Look*.49,FVector(.112,1.57,.466),Ink,Yaw);
        Panel(0.,7.656,1.52,.032,.615,Accent);
        constexpr int32 Segments[]={63,6,91,79,102,109,125,7,127,111};
        const int32 Digits=Metres>=1000?4:3;
        int32 Value=Metres;
        for(int32 K=0;K<Digits;++K)
        {
            const int32 Bits=Segments[Value%10];
            const double Mid=(.5*(Digits-1)-K)*.485-.24;
            Value/=10;
            for(int32 J=0;J<7;++J)
            {
                if(!(Bits&(1<<J))) continue;
                const bool bBar=J==0 || J==3 || J==6;
                const double U=bBar?0.:(J<3?.153:-.153);
                const double H=bBar?(J==0?.275:(J==3?-.275:0.)):((J==1 || J==5)?.142:-.142);
                Panel(Mid+U,7.25+H,bBar?.177:.032,bBar?.032:.132,.62,Chalk);
            }
        }
        const double Unit=Digits*.242;
        for(int32 J=-1;J<=1;++J) Panel(Unit+.175*J,7.12,.031,.17,.62,Chalk);
        Panel(Unit,7.29,.204,.031,.62,Chalk);
    }

    // A continuous outcrop closes the bore as seen from neighbouring roads.
    // Its profile is keyed to station so adjacent streaming tiles meet exactly.
    static void Outcrop(FSolaraMesh& M,const FRow& A,const FRow& B,
        int32 Index,const FIntPoint& Interval,int32 Kind)
    {
        constexpr double W[]={-10.84,-9.28,-8.0,-5.22,-1.8,1.63,4.82,7.68,9.29,10.84};
        constexpr double H[]={-2.4,3.93,7.56,8.06,8.12,8.12,8.06,7.62,3.73,-2.4};
        auto Ridge=[&](const FRow& Row,int32 I,int32 K)
        {
            const int32 D=FMath::Min(I-Interval.X,Interval.Y-I);
            const double Rise=FMath::SmoothStep(0.,8.,double(D));
            const double Cut=FMath::Sin(.13*I+.94*K)+.37*FMath::Cos(.42*I-1.77*K);
            const double Lift=Rise*FMath::Max(0.,1.-.002*W[K]*W[K])*
                (6.5+3.23*Cut+4.6*FMath::Sin(I*.043+K*.51)+FMath::SmoothStep(3.,17.,double(D))*7.);
            return Row.At(W[K]+Rise*.42*Cut,H[K]+Lift);
        };
        const bool bFrost=A.Centre.Z>1750.;
        const FColor Stone=Kind==0?FColor(170,137,107):FColor(119,116,112);
        for(int32 K=0;K<int32(UE_ARRAY_COUNT(W))-1;++K)
        {
            const FVector P=Ridge(A,Index,K),Q=Ridge(B,Index+1,K);
            const FVector T=Ridge(A,Index,K+1),V=Ridge(B,Index+1,K+1);
            const FColor C=(K>=3 && K<=5)?(bFrost?Chalk:FColor(88,122,66)):Stone;
            const double Light=.96+.09*FMath::Cos(.29*Index+1.75*K);
            M.Tri(P,Q,V,Tone(C,Light));
            M.Tri(P,V,T,Tone(C,Light*.93));
            // Seal only the strip outside the portal. The bottom of the
            // infill must never dip into the 6.4 m clear arch.
            for(int32 S:{1,-1})
            {
                if(S>0 ? Index!=Interval.X : Index+1!=Interval.Y) continue;
                const FRow& Edge=S>0?A:B;
                const FVector E=S>0?P:T,F=S>0?T:P;
                const double Y1=S>0?W[K]:W[K+1],Y2=S>0?W[K+1]:W[K];
                const double H1=FMath::Abs(Y1)>8.5?-2.65:7.1;
                const double H2=FMath::Abs(Y2)>8.5?-2.65:7.1;
                const FVector U=S>0?E:V,R=S>0?F:Q;
                M.Quad(U,R,Edge.At(Y2,H2),Edge.At(Y1,H1),Tone(Stone,.86));
            }
        }
    }

    static void Bore(FSolaraMesh& M,FSolaraMesh& Art,const FRow& A,const FRow& B,
        int32 Index,const FIntPoint& Interval,int32 Kind,double Light)
    {
        const FColor Accent=Districts[Kind];
        const int32 Pos=Index-Interval.X;
        const int32 Length=(Interval.Y-Interval.X)*2;
        if(Index==Interval.X) Portal(Art,A,1.,Length,Accent);
        if(Index+1==Interval.Y) Portal(Art,B,-1.,Length,Accent);
        Outcrop(M,A,B,Index,Interval,Kind);
        const bool bRib=Pos%12==0;
        const bool bLight=Pos%8<2;
        const bool bStripe=Pos%30<2;
        const FColor Wall=Tone(FColor(185,190,189),Light);
        for(double S:{-1.,1.})
        {
            auto Band=[&](double W0,double H0,double W1,double H1,FColor C)
            {
                const FVector P=A.At(S*W0,H0),Q=B.At(S*W0,H0);
                const FVector U=A.At(S*W1,H1),V=B.At(S*W1,H1);
                if(S>0.) Art.Quad(P,Q,V,U,C); else Art.Quad(U,V,Q,P,C);
            };
            Band(3.48,-.175,3.52,.14,Pos%4?Alloy:Chalk);
            Band(3.52,.14,4.4,.14,Steel);
            Band(4.4,.14,4.4,.67,Ink);
            Band(4.4,.67,4.4,.84,Accent);
            Band(4.4,.84,4.4,.96,Ink);
            Band(4.4,.96,4.4,1.76,Wall);
            Band(4.4,1.76,4.4,1.92,bLight?Chalk:Accent);
            Band(4.4,1.92,4.4,2.,Ink);
            if(Pos%3==0)
                Art.Box(A.At(S*3.72,.224),FVector(.063,.17,.085),S>0.?Amber:Chalk,A.Heading());
            if(bRib)
                Art.Box(A.At(S*4.33,1.03),FVector(.117,.082,.97),Steel,A.Heading());
            if(bStripe)
                Band(4.342,.96,4.342,1.76,Accent);
        }
        constexpr int32 N=24;
        for(int32 K=0;K<N;++K)
        {
            const double U=UE_DOUBLE_PI*K/N,V=UE_DOUBLE_PI*(K+1)/N;
            const int32 Band=FMath::Min(K,N-1-K);
            const bool bLamp=Band==7 && bLight;
            FColor Tile=Tone(FColor(143,154,165),Light*(Band<=5?1.17:.91));
            if(Band==7) Tile=bLamp?FColor(255,242,190):Ink;
            else if(Band==8 || Band==6) Tile=bLamp?FColor(214,205,178):Steel;
            else if(Band==1 || (bStripe && Band<7)) Tile=Accent;
            Art.Quad(A.Vault(4.4,U),B.Vault(4.4,U),B.Vault(4.4,V),A.Vault(4.4,V),Tile);
            if(bRib)
                Art.Tube(A.Vault(4.39,U),A.Vault(4.39,V),.118,.118,Steel,5);
        }
    }
}

void BuildSolernaPavement(FSolaraMesh& M, FSolaraMesh& Art,
    const TArray<FVector>& P, int32 First, int32 Last, int32 Kind,
    int32 Seed, const TArray<FIntPoint>& Tunnels, bool bGravel)
{
    using namespace SolernaRoad;
    const int32 End=P.Num()-1;
    First=FMath::Max(0,First);
    Last=FMath::Min(End,Last);
    if(First>=Last || Kind<0 || Kind>=int32(UE_ARRAY_COUNT(Districts))) return;
    const int32 BeginClear=FMath::Abs(P[0].Z-128500.)<200.?22:7;
    const int32 EndClear=FMath::Abs(P[End].Z-128500.)<200.?22:7;
    FRow A(P,First);
    for(int32 I=First;I<Last;++I)
    {
        const FRow B(P,I+1);
        const FIntPoint* T=Tunnels.FindByPredicate([I](const FIntPoint& Pair)
            {return I>=Pair.X && I<Pair.Y;});
        const bool bOpen=I>=BeginClear && I<End-EndClear;
        const double Turn=FVector::DotProduct(A.Fwd,B.Side);
        double Light=1.;
        if(T)
        {
            // Continuous pools of warm light under the two luminaires,
            // with a daylight transition at both ends of the bore.
            const int32 Depth=FMath::Min(I-T->X,T->Y-1-I);
            const double Pool=FMath::Cos((I-T->X-.5)*UE_DOUBLE_PI*.25);
            Light+=FMath::SmoothStep(0.,11.,double(Depth))*(-.22+.135*Pool);
        }
        Surface(M,A,B,I,Turn,bOpen,T!=nullptr,Light,Kind,bGravel);
        if(T) Bore(M,Art,A,B,I,*T,Kind,Light);
        else if(bOpen) Shoulder(Art,A,B,I,Kind,Turn,I/112+Seed);
        A=B;
    }
}
