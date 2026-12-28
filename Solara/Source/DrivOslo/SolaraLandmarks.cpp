#include "SolaraLandmarks.h"
#include "SolaraMesh.h"
#include "SolaraTerrain.h"
#include "Math/RandomStream.h"
#include <cmath>

namespace SolaraArt
{
constexpr double Tau = 6.283185307179586;
static const FVector Z(0.,0.,1.);
static FVector Rad(double A) { return FVector(std::cos(A), std::sin(A), 0.); }
static FVector Left90(const FVector& Axis) { return FVector(-Axis.Y,Axis.X,0.); }
static FColor Ink(uint32 RGB, double Light=1.)
{
    const auto Byte = [Light](uint32 V) { return uint8(FMath::Min(255., (V&255u)*Light + .5)); };
    return FColor(Byte(RGB>>16),Byte(RGB>>8),Byte(RGB),255);
}

struct FAtelier
{
    FSolaraMesh& M;
    const int32 Route;
    const TArray<FVector>& Path;
    FRandomStream Rng;
    FAtelier(FSolaraMesh& Mesh,int32 Id,const TArray<FVector>& Samples)
        : M(Mesh), Route(Id), Path(Samples), Rng(0) {}

    double R() { return Rng.FRand(); }
    double Range(double A,double B) { return A+(B-A)*R(); }
    FVector Along(int32 I) const
    {
        return (Path[FMath::Min(I+1,Path.Num()-1)] - Path[FMath::Max(0,I-1)]).GetSafeNormal2D();
    }
    FVector Ground(int32 I,double Off) const
    {
        const FVector Centre=Path[I]*.01, Side=Left90(Along(I));
        FVector Point=Centre+Side*Off;
        Point.Z=SolaraHeight(Route,Centre,Side,2.*I,Off);
        return Point;
    }
    void TintTri(FVector A,FVector B,FVector C,FColor Base,FColor Tip)
    {
        const FVector Normal=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        const int32 I=M.Vertex(A,Base,Normal);
        M.Vertex(B,Base,Normal); M.Vertex(C,Tip,Normal);
        M.Face(I,I+1,I+2);
    }
    // Wind-carved clumps with a darker underside. Also used for the broken
    // silhouette of alpine talus and the flowering banks below the shutters.
    void Crown(FVector P,double W,double H,uint32 Pigment,double Light=1.,int32 Sides=7)
    {
        const double Angle=Tau*R();
        const FVector Top=P+Z*H+Rad(Angle)*(.21*W);
        const FVector Base=P-Z*(.83*H);
        FVector A=P+Rad(Angle)*W;
        for (int32 J=1;J<=Sides;++J)
        {
            const FVector B=J==Sides ? P+Rad(Angle)*W :
                P+Rad(Angle+J*Tau/Sides)*(W*Range(.75,1.22))+ Z*(H*Range(-.25,.28));
            const FColor Mid=Ink(Pigment,Light*Range(.80,1.08));
            TintTri(A,B,Top,Mid,Ink(Pigment,1.25*Light));
            TintTri(B,A,Base,Mid,Ink(Pigment,.46*Light));
            A=B;
        }
    }
    // Small, slanted corollas keep their colour in profile as well as from
    // above. Two crossed leaf silhouettes break the outline below each cup.
    void Blossom(FVector P,double W,double A,uint32 Pigment)
    {
        const FVector D=Rad(A),X=Left90(D);
        const FVector Face=(Z*.65+D*.76).GetSafeNormal();
        const FVector Y=FVector::CrossProduct(Face,X);
        const FVector Core=P+Face*(.32*W);
        for(int32 J=0;J<5;++J)
        {
            const double T=A+J*Tau/5.;
            const FVector Along=X*std::cos(T)+Y*std::sin(T);
            const FVector Edge=X*std::sin(T)-Y*std::cos(T);
            const FVector Tip=Core+Along*W;
            TintTri(Tip-Edge*(W*.52),Tip+Edge*(W*.52),P,
                    Ink(Pigment,1.+.04*J),Ink(Pigment,.71));
        }
        M.Tri(Core-X*(W*.34),Core+X*(W*.34),Core+Y*(W*.32),Ink(0xffbf42));
        for(double S:{-1.,1.})
        {
            const FVector Leaf=P+(X*S*2.3+D*.96-Z*.78)*W;
            TintTri(P-Z*(W*2.7),P-Z*(W*.31),Leaf,Ink(0x255538),Ink(0x90ab52));
        }
    }
    void Garden(FVector P,double W,bool bHedge,uint32 Petals)
    {
        const double Phase=R()*Tau;
        Crown(P,W*.85,W*.66,0x315937,1.,6);
        const int32 Count=bHedge?9:4;
        for(int32 K=0;K<Count;++K)
        {
            const double A=K*2.4+Phase;
            const double U=(K+.5)/Count;
            const FVector Q=P+W*(Rad(A)*(.73*std::sqrt(U))+Z*(.58-.61*U+Range(-.11,.12)));
            const double H=W*Range(.29,.455);
            Crown(Q,H*1.23,H,0x537d43,Range(.8,1.27),5);
            for(int32 N=0;N<(bHedge?3:2);++N)
            {
                const double T=A+N*2.093;
                const FVector Bud=Q+(Rad(T)*.63+Z*Range(.53,.85))*H;
                Blossom(Bud,Range(.042,.078),T,Petals);
            }
        }
    }
    void Palm(FVector Foot,double H)
    {
        const FVector Lean=Rad(Tau*R())*Range(.08,.2);
        const FVector Root=Foot-Z*.43;
        const auto Stem=[&](double U) { return Root+Z*((H+.43)*U)+Lean*(H*U*U); };
        for (int32 J=0;J<8;++J)
        {
            const double U=J/8.;
            const double Radius=(.032-.013*U)*H;
            M.Tube(Stem(U),Stem(U+.125),Radius+.016,Radius-.01,Ink(0xa57953,Range(.85,1.06)),6);
        }
        const FVector Hub=Stem(1.);
        Crown(Hub,.50,.47,0x765430);
        const double Spin=Tau*R();
        for (int32 J=0;J<14;++J)
        {
            const FVector D=Rad(Spin+2.4*J);
            const FVector Cross=Left90(D);
            const double Raise=double(J)/13.;
            const double L=H*Range(.32,.47)*(1.-.29*Raise);
            const auto Curve=[&](double U)
            {
                return Hub + L*(U*D + Z*(U*(.66+1.24*Raise)-1.19*U*U) + .13*U*U*Cross);
            };
            const uint32 Leaf=J<2 ? 0x879240 : (J%3 ? 0x568442 : 0x94ab4f);
            for (int32 K=0;K<4;++K)
            {
                const double T=K*.25;
                const FVector A=Curve(T),B=Curve(T+.25);
                for (const double Sign : {-1.,1.})
                {
                    const FVector Rib=Cross*(Sign*L)-Z*(.42*L);
                    const FVector SideA=Curve(T+.09)+Rib*(.031+.085*std::sin(3.14*T));
                    const FVector SideB=Curve(T+.30)+Rib*(.12*std::sin(3.14*(T+.24)));
                    M.Quad(A,B,SideB,SideA,Ink(Leaf,Range(.83,1.15)));
                    // Separate fingers create fine gaps against the sky.
                    M.Tri(SideA,SideB,SideB+Rib*Range(.025,.078)+D*.16,Ink(Leaf,Range(.83,1.24)));
                }
            }
        }
    }
    void Hardwood(FVector Foot,double H,bool bOlive)
    {
        const FVector Lean=Rad(R()*Tau);
        const FVector Fork=Foot+(Z*.42+Lean*.065)*H;
        const double Size=bOlive ? .058 : .027;
        M.Tube(Foot-Z*.48,Fork,H*Size,H*Size*.61,Ink(bOlive?0x6c6052:0x865544),6);
        const uint32 Pigment=bOlive?0x829155:(R()>.5?0x446535:0x567e3f);
        const double Start=R()*Tau;
        for (int32 J=0;J<6;++J)
        {
            const FVector D=Rad(Start+Tau*J/6.);
            const FVector Branch=Fork+(D*Range(.08,.16)+Z*Range(.15,.27))*H;
            const FVector Tip=Branch+(D*Range(.07,.18)+Z*Range(.06,.18))*H;
            M.Tube(Fork,Branch,.014*H,.01*H,Ink(0x745345),4);
            M.Tube(Branch,Tip,.01*H,.006*H,Ink(0x685446),4);
            Crown(Tip,H*Range(.15,.22),H*(bOlive?.21:.133),Pigment,Range(.81,1.18));
            Crown(Tip+(D*.08+Left90(D)*.09)*H,H*.114,H*.085,Pigment,Range(.95,1.27),5);
        }
        Crown(Fork+Z*(H*.45),H*.28,H*.16,Pigment,1.12);
    }
    void Evergreen(FVector Foot,double H,bool bSpire)
    {
        const double Phase=Tau*R();
        const bool bFrost=!bSpire && Foot.Z>Range(1650.,2120.);
        const uint32 Needles=bSpire ? 0x305239 : (R()<.62 ? 0x245549 : 0x365e42);
        M.Tube(Foot-Z*.6,Foot+Z*(H*.86),.018*H,.005*H,Ink(0x665347),5);
        if (bSpire)
        {
            // Narrow Mediterranean cypresses with an unbroken tapered crown.
            constexpr double Radius[]={.033,.075,.084,.077,.068,.046,.028,.002};
            constexpr double Level[]={.095,.16,.29,.49,.66,.83,.92,1.};
            const auto Rim=[&](int32 I,int32 K)
            {
                const double A=Phase+Tau*K/8.;
                const double Width=Radius[I]*(1.+.126*std::sin(I*2.23+3.*A));
                return Foot+H*(Rad(A)*Width+Z*(Level[I]+.009*std::sin(I+2.*A))+
                    Rad(Phase)*(.035*Level[I]*Level[I]));
            };
            for(int32 I=0;I<7;++I)
                for(int32 K=0;K<8;++K)
                {
                    const FVector A=Rim(I,K),B=Rim(I,K+1),C=Rim(I+1,K+1),D=Rim(I+1,K);
                    M.Quad(A,B,C,D,Ink(Needles,.76+I*.058+.071*std::sin(I+K*5.)));
                    if(I>0 && I<6 && (K+I)%2)
                        M.Tri(A,B,(C+D)*.5+Rad(Phase+Tau*(K+.5)/8.)*(H*.016),
                              Ink(Needles,.96+I*.055));
                }
            return;
        }
        constexpr int32 Levels=6;
        for (int32 J=0;J<Levels;++J)
        {
            const double T=double(J)/Levels;
            const double W=.216*(1.-.78*T)*H;
            const FVector P=Foot+Z*(H*(.11+.75*T));
            const FVector Tip=P+Z*(H*(.4-.176*T));
            const double Angle=Phase+J*1.2;
            FVector A=P+Rad(Angle)*W;
            for (int32 K=1;K<=9;++K)
            {
                const FVector D=Rad(Angle+Tau*K/9.);
                const FVector B=K==9?P+Rad(Angle)*W:P+D*(Range(.78,1.19)*W)+Z*(H*Range(-.06,.038));
                const double Light=Range(.78,1.18)+T*.12;
                TintTri(A,B,Tip,Ink(Needles,Light),Ink(Needles,.63));
                const FVector Spray=(A+B)*.5+D*(.26*W)-Z*(H*.043);
                TintTri(A,B,Spray,Ink(Needles,.8),Ink(Needles,Light));
                if (bFrost)
                    TintTri(A+Z*.06,B+Z*.06,Tip+Z*.095,Ink(0xbed1db),Ink(0xf9fcff));
                A=B;
            }
        }
    }

    void Plant(int32 I,double Offset,bool bBoulevard)
    {
        const FVector P=Ground(I,Offset);
        if (P.Z>2230. || (P.Z>1800. && P.Z>Range(1800.,2230.))) return;
        if (Route<=3 && (bBoulevard || Offset>0. || R()<.36)) Palm(P,Range(5.,9.1));
        else if (Route>6 && P.Z>Range(470.,895.)) Evergreen(P,Range(6.,14.),false);
        else if (bBoulevard || R()<.18) Evergreen(P,Range(6.,12.),true);
        else if (R()<.52) Hardwood(P,Range(3.,5.2),true);
        else Hardwood(P,Range(6.,10.),false);
    }

    void House(FVector P,FVector X)
    {
        // Y always points at the road. The foundation disappears into its bank.
        const FVector Y=Left90(X);
        const double Yaw=std::atan2(X.Y,X.X);
        const double W=Range(3.45,5.45), D=Range(2.4,3.38);
        const bool bChalet=P.Z>800.;
        const int32 Storeys=bChalet ? 2 : Rng.RandRange(1,3);
        const double Eave=3.08*Storeys+.26;
        const double Rise=D*(bChalet?.87:.45);
        const uint32 Walls[]={0xfff6da,0xffdfb6,0xe9ded1,0xffeddb,0xe9bd8f,0xfffaf1};
        const uint32 Shutters[]={0x006b73,0x456f63,0x1e567c,0x9e4739,0x487a96,0x326250};
        const uint32 Wall=bChalet?0xd6c2a3:Walls[Rng.RandRange(0,5)];
        const uint32 Accent=bChalet?0x663a2d:Shutters[Rng.RandRange(0,5)];
        const uint32 Tiles=P.Z>1800.?0xe0edf4:(bChalet?0x544342:0xb85735);
        auto At=[&](double U,double V,double Height){return P+X*U+Y*V+Z*Height;};
        auto Box=[&](double U,double V,double Height,double A,double B,double C,FColor Col)
        {
            M.Box(At(U,V,Height),FVector(A,B,C),Col,Yaw);
        };
        Box(0.,0.,Eave*.5-1.5,W,D,Eave*.5+1.5,Ink(Wall));
        Box(0.,0.,-2.83,W+.18,D+.28,3.,Ink(0xa3947f));
        for (int32 J=0;J<5;++J)
            Box(0.,D+.39+J*.34,-2.81-J*.149,1.18+.084*J,.189,2.99,Ink(0xc9b598,1.-.029*J));
        Box(0.,0.,Eave-.065,W+.27,D+.22,.113,Ink(0x6b4c3d));
        const double Over=W+.36;
        for (double S:{-1.,1.})
        {
            const double Drain=S*(W-.175);
            M.Tube(At(Drain,D+.1,-1.7),At(Drain,D+.1,Eave-.045),.062,.062,Ink(0x706154),5);
            M.Tri(At(S*W,-D,Eave),At(S*W,D,Eave),At(S*W,0.,Eave+Rise),Ink(bChalet?Accent:Wall));
            M.Quad(At(-Over,0.,Eave+Rise),At(Over,0.,Eave+Rise),
                   At(Over,S*(D+.4),Eave-.14),At(-Over,S*(D+.4),Eave-.14),Ink(Tiles));
            // Round barrel tiles overhanging the eaves on the sunny facade.
            if (!bChalet && S>0.)
            {
                for (double U=-Over+.09;U<Over;U+=.245)
                {
                    const FVector A=At(U,0.,Eave+Rise),B=At(U,D+.45,Eave-.14);
                    const FColor Glaze=Ink(Tiles,Range(.94,1.21));
                    for (double Sign:{-1.,1.})
                        M.Quad(A+X*(Sign*.081),B+X*(Sign*.088),B+Z*.073,A+Z*.062,Glaze);
                    M.Tri(B-X*.088,B+X*.088,B+Z*.073,Ink(Tiles,.57));
                }
            }
            // Narrow vents cut into the gables, seen on the approach.
            for (int32 J=0;J<Storeys;++J)
            {
                const double Mid=J*3.08+1.68;
                Box(S*(W+.014),0.,Mid,.023,.61,.86,Ink(0x364955));
                Box(S*(W+.045),0.,Mid+.16,.024,.61,.036,Ink(0xe1d2b7));
                Box(S*(W+.06),0.,J*3.08+.78,.135,.73,.075,Ink(0xfff1d4));
                Box(S*(W+.05),0.,J*3.08+1.68,.025,.034,.86,Ink(0xe6d6be));
                Box(S*(W+.057),0.,Mid+.91,.128,.78,.084,Ink(Wall,.78));
                for (double Side:{-1.,1.})
                {
                    const double V=Side*.895;
                    const double U=S*(W+.076);
                    M.Quad(At(U,V-.24,Mid-.86),At(U,V+.24,Mid-.86),At(U,V+.24,Mid+.86),
                           At(U,V-.24,Mid+.86),Ink(Accent));
                    for(int32 L=0;L<7;++L)
                    {
                        const double H=Mid-.66+.217*L;
                        M.Quad(At(U,V-.19,H),At(U,V+.19,H),At(U+S*.046,V+.19,H+.062),
                               At(U+S*.046,V-.19,H+.062),Ink(Accent,.66));
                    }
                }
            }
        }
        Box(W*.54,-.67,Eave+Rise-.15,.33,.33,1.16,Ink(Wall,.88));
        Box(W*.54,-.67,Eave+Rise+1.,.43,.45,.1,Ink(Tiles));
        M.Tube(At(-Over,0.,Eave+Rise),At(Over,0.,Eave+Rise),.13,.13,Ink(Tiles,.88),7);
        const auto Panel=[&](double U,double H,double A,double B,double Lift,uint32 Hex)
        {
            M.Quad(At(U-A,D+Lift,H-B),At(U-A,D+Lift,H+B),At(U+A,D+Lift,H+B),
                   At(U+A,D+Lift,H-B),Ink(Hex));
        };
        for (int32 J=0;J<Storeys;++J)
        {
            const double H=1.72+J*3.08;
            for (int32 K=-1;K<=1;++K)
            {
                const double U=K*W*.65;
                if (!J && !K)
                {
                    Panel(0.,1.13,.77,1.12,.034,Accent);
                    Panel(0.,1.78,.59,.32,.052,0x31444e);
                    for (int32 T=0;T<9;++T)
                    {
                        const double A=T*Tau/18.,B=(T+1)*Tau/18.;
                        M.Tri(At(0.,D+.035,2.23),At(.77*std::cos(A),D+.035,2.23+.57*std::sin(A)),
                              At(.77*std::cos(B),D+.035,2.23+.57*std::sin(B)),Ink(Accent));
                    }
                    continue;
                }
                Panel(U,H,.59,.84,.033,0x2a4953);
                Panel(U,H,.031,.84,.055,0xffecd2);
                Panel(U,H+.2,.59,.03,.053,0xffecd2);
                for (double S:{-1.,1.})
                {
                    Panel(U+S*.848,H,.219,.855,.067,Accent);
                    for (int32 L=0;L<6;++L)
                        Panel(U+S*.848,H-.663+.26*L,.177,.029,.085,0x263f42);
                }
                Box(U,D+.074,H+.878,.702,.125,.072,Ink(Wall,.81));
                Box(U,D+.15,H-.887,.74,.177,.069,Ink(0xfff4e0));
                if (R()<.48)
                {
                    Box(U,D+.235,H-.714,.54,.155,.114,Ink(0xb96847));
                    for (int32 N=-2;N<3;++N)
                    {
                        const FVector Leaf=At(U+.217*N,D+.31,H-.535);
                        Crown(Leaf,.194,.16,0x427039,1.,5);
                        Blossom(Leaf+Z*.091+Y*.104,.07,Yaw+Tau*.25,N%2?0xffb8bc:0xdc3757);
                    }
                }
            }
            if (J==1 && (bChalet || R()<.56))
            {
                Box(0.,D+.55,H-1.26,W+.12,.65,.12,Ink(bChalet?Accent:0xeedcc9));
                Box(0.,D+1.13,H-.29,W,.044,.045,Ink(0x463c39));
                for (double U=-W;U<=W;U+=bChalet?.31:.24)
                    M.Tube(At(U,D+1.13,H-1.21),At(U,D+1.13,H-.29),bChalet?.09:.018,
                           bChalet?.09:.018,Ink(bChalet?Accent:0x493e3e),4);
            }
        }
        if (!bChalet && R()<.66)
        {
            const double Extent=.89*W;
            for (int32 J=0;J<19;++J)
            {
                const double A=Extent*(2.*J/19.-1.),B=A+Extent*2./19.;
                const FColor Canvas=Ink(J%2?Accent:0xfff5d7);
                M.Quad(At(A,D,3.),At(B,D,3.),At(B,D+1.91,2.57),At(A,D+1.91,2.57),Canvas);
                M.Quad(At(A,D+1.91,2.57),At(B,D+1.91,2.57),At(B,D+1.91,2.34),At(A,D+1.91,2.34),Canvas);
            }
        }
        // Limewashed planters soften the seam between street and courtyard.
        // Keep the middle clear for the steps.
        if (!bChalet)
        {
            for(double S:{-1.,1.})
            {
                const double U=S*(W-.91);
                Box(U,D+.69,-2.29,.96,.53,2.81,Ink(0xb37e5c));
                Box(U,D+.69,.51,1.,.565,.072,Ink(0xe4ae83));
                for(int32 K=-1;K<=1;++K)
                    Garden(At(U+.59*K,D+.75,.66),.427,false,K?0xd63760:0xf7c66f);
            }
        }
    }
    void Tower(FVector P,FVector Front)
    {
        // Coast beacon, flour mill or an observatory depending on district.
        const bool Mill=Route>=4 && Route<=6;
        const bool Dome=Route>=7;
        const double H=Mill?11.:(Dome?8.:18.);
        const FColor Stone=Ink(0xf7ead3),Metal=Ink(0x2c414e),Red=Ink(0xda492e);
        M.Tube(P-Z*4.5,P+Z*.5,4.85,4.55,Ink(0x8b7968),16);
        M.Tube(P+Z*.5,P+Z*.51,4.55,.01,Ink(0xd4be9d),16);
        if (Dome)
        {
            M.Tube(P,P+Z*H,4.21,4.21,Stone,18);
            M.Tube(P+Z*(H-2.2),P+Z*(H-.75),4.24,4.24,Metal,18);
            const FVector Walk=P+Z*(H-2.3);
            M.Tube(Walk-Z*.175,Walk,5.02,5.02,Red,18);
            for(int32 J=0;J<18;++J)
            {
                const FVector A=Rad(Tau*J/18.),B=Rad(Tau*(J+1)/18.);
                M.Tube(Walk+A*4.25,Walk+A*4.25+Z*1.6,.073,.073,Stone,5);
                M.Tube(Walk+A*4.94,Walk+A*4.94+Z*.98,.052,.048,Metal,5);
                M.Tube(Walk+A*4.94+Z*.98,Walk+B*4.94+Z*.98,.058,.058,Red,5);
            }
            const FVector Gate=P+Front*4.25;
            const double Yaw=std::atan2(Front.Y,Front.X);
            M.Box(Gate+Z*1.55,FVector(.56,1.64,1.75),Metal,Yaw);
            M.Box(Gate+Z*3.37,FVector(1.18,1.87,.12),Red,Yaw);
            M.Box(Gate+Z*1.15+Front*.57,FVector(.042,.923,1.38),Red,Yaw);
            M.Box(Gate+Z*2.05+Front*.63,FVector(.043,.704,.224),Metal,Yaw);
            for(int32 J=0;J<5;++J)
                M.Box(Gate+Front*(.81+J*.29)-Z*(.51+J*.165),FVector(.16,1.29,1.02),Stone,Yaw);
            for (int32 J=0;J<7;++J)
            {
                const double A=Tau*J/28.,B=A+Tau/28.;
                M.Tube(P+Z*(H+4.3*std::sin(A)),P+Z*(H+4.3*std::sin(B)),
                       4.3*std::cos(A),FMath::Max(.03,4.3*std::cos(B)),Ink(0xd2e4ed),18);
            }
            const FVector Aim=P+Z*H+(Front+Z)*5.5;
            M.Tube(P+Z*H,Aim,1.1,.67,Metal,12);
            M.Tube(Aim,Aim+(Front+Z)*.28,.82,.82,Red,12);
            M.Tube(Aim+(Front+Z)*.28,Aim+(Front+Z)*.29,.82,.01,Metal,12);
            return;
        }
        for (int32 J=0;J<6;++J)
            M.Tube(P+Z*(H*J/6.),P+Z*(H*(J+1)/6.),3.25-.21*J,3.04-.21*J,(!Mill && J%2)?Red:Stone,16);
        M.Tube(P+Z*H,P+Z*(H+.31),2.62,2.62,Metal,16);
        if (Mill)
        {
            M.Tube(P+Z*(H+.3),P+Z*(H+3.3),2.6,.03,Ink(0x805044),16);
            const FVector Centre=P+Z*H+Front*3.52;
            M.Tube(P+Z*H,Centre+Front*.3,.39,.27,Metal,9);
            const double Spin=R()*Tau;
            for (int32 J=0;J<4;++J)
            {
                const double A=Spin+Tau*J*.25;
                const FVector D=Left90(Front)*std::cos(A)+Z*std::sin(A);
                const FVector Across=FVector::CrossProduct(D,Front);
                M.Tube(Centre,Centre+D*8.,.156,.101,Metal,5);
                M.Quad(Centre+D*2.2,Centre+D*8.,Centre+D*8.+Across*1.71,
                       Centre+D*2.2+Across*1.23,Stone);
                for (int32 K=0;K<8;++K)
                {
                    const FVector Spar=Centre+D*(2.2+K*.804);
                    M.Tube(Spar,Spar+Across*(1.23+.069*K),.051,.05,Ink(0x815f4a),4);
                }
            }
            return;
        }
        const FVector Deck=P+Z*(H+.31);
        M.Tube(Deck,Deck+Z*.01,2.62,.02,Metal,16);
        M.Tube(Deck,Deck+Z*2.74,1.55,1.55,Ink(0xffcf66),12);
        for (int32 J=0;J<12;++J)
        {
            const FVector A=Rad(Tau*J/12.),B=Rad(Tau*(J+1)/12.);
            M.Tube(Deck+A*1.55,Deck+A*1.55+Z*2.74,.085,.085,Metal,4);
            M.Tube(Deck+A*2.45,Deck+A*2.45+Z,.045,.045,Stone,4);
            M.Tube(Deck+A*2.45+Z,Deck+B*2.45+Z,.055,.055,Stone,4);
        }
        M.Tube(Deck+Z*2.74,Deck+Z*4.17,2.17,.16,Red,14);
        M.Tube(Deck+Z*4.,Deck+Z*5.2,.115,.05,Metal,5);
    }

    void Boat(FVector P,double L)
    {
        // Several courses on the same tack, with a bowed spinnaker and a jib.
        P.Z=-.22;
        const FVector X=Rad(Range(-.75,.83))*L,Y=Left90(X);
        const FVector Up=Z*L;
        const FColor Linen=Ink(0xfff8dc),Stripe=Ink(R()<.5?0xfc654a:0x00a2af);
        const FColor Hull=Ink(0x173f58);
        const FVector Mast=P+Up*.11;
        M.Tube(Mast,Mast+Up*1.26,.052,.029,Hull,6);
        M.Tube(Mast+Up*.19,Mast+Up*.18-X*.47,.044,.044,Hull,5);
        for (double Sign:{-1.,1.})
        {
            const FVector A=P-X*.47+Y*(Sign*.083),B=P+Y*(Sign*.13),C=P+X*.5;
            const FVector D=P-X*.49+Y*(Sign*.12)+Up*.11;
            const FVector E=P+Y*(Sign*.158)+Up*.10,F=P+X*.56+Up*.141;
            M.Quad(A,B,E,D,Hull); M.Quad(B,C,F,E,Hull);
            M.Quad(D,E,E+Up*.025,D+Up*.025,Stripe);
            M.Quad(E,F,F+Up*.025,E+Up*.025,Stripe);
            M.Quad(D,E,P+Up*.10,P-X*.49+Up*.11,Linen);
            M.Tri(E,F,P+Up*.10,Linen);
        }
        M.Quad(P-X*.49+Up*.11-Y*.12,P-X*.49+Up*.11+Y*.12,
               P-X*.47+Y*.083,P-X*.47-Y*.083,Hull);
        const auto Sail=[&](double T,double U)
        {
            const double Belly=std::sin(T*3.141593)*std::sin(U*3.141593);
            return Mast + X*(.047+(.48-.433*T)*U) + Up*(.11+1.01*T-.102*U*(1.-T)) - Y*(.137*Belly);
        };
        for(int32 J=0;J<5;++J)
        {
            const double A=J*.2,B=A+.2;
            if (J==4) M.Tri(Mast+Up*(.2+A),Mast+Up*1.2,Mast+Up*(.2+A)-X*(.46*(1.-A)),Linen);
            else M.Quad(Mast+Up*(.2+A),Mast+Up*(.2+B),Mast+Up*(.2+B)-X*(.46*(1.-B)),
                   Mast+Up*(.2+A)-X*(.46*(1.-A)),J==3?Stripe:Linen);
            for(int32 K=0;K<4;++K)
            {
                const double U=K*.25;
                M.Quad(Sail(A,U),Sail(B,U),Sail(B,U+.25),Sail(A,U+.25),K==0||J==2?Linen:Stripe);
            }
        }
        M.Tri(Mast+Up*1.26,Mast+Up*1.18,Mast+Up*1.225-X*.22,Stripe);
    }
    void Flamingo(FVector P)
    {
        P.Z=0.;
        const FVector X=Rad(R()*Tau);
        const FVector Y=Left90(X);
        const FVector Chest=P+Z*Range(.59,.81);
        const FColor Feet=Ink(0xbb485a),Pink=Ink(0xfc8f91),Black=Ink(0x2a3340);
        M.Tube(P-Z*.12,Chest,.014,.019,Feet,4);
        M.Tube(Chest,Chest-X*.14-Z*.32,.021,.013,Feet,4);
        M.Tube(Chest-X*.14-Z*.32,Chest+X*.16-Z*.21,.015,.012,Feet,4);
        M.Tube(Chest-X*.38+Z*.08,Chest,.018,.162,Pink,6);
        M.Tube(Chest,Chest+X*.21,.162,.065,Pink,6);
        Crown(Chest+Y*.089,.14,.135,0xe84e69,1.,5);
        Crown(Chest-Y*.089,.14,.135,0xe84e69,1.,5);
        const FVector A=Chest+X*.16,B=A+X*.10+Z*.18,C=B-X*.14+Z*.23,D=C+X*.14+Z*.23;
        M.Tube(A,B,.077,.044,Pink,5); M.Tube(B,C,.045,.039,Pink,5);
        M.Tube(C,D,.04,.045,Pink,5);
        Crown(D,.085,.086,0xff969a,1.,5);
        M.Tube(D+X*.072,D+X*.18-Z*.027,.045,.044,Pink,4);
        M.Tube(D+X*.18-Z*.027,D+X*.23-Z*.12,.045,.019,Black,4);
    }
    void Parasol(FVector P)
    {
        const FVector Hub=P+Z*2.32;
        const FColor Stripe=Ink(R()<.54?0xf25543:0x0097a6);
        M.Tube(P-Z*.48,Hub+Z*.07,.035,.03,Ink(0x9f784e),6);
        for (int32 J=0;J<12;++J)
        {
            const FVector A=Hub+Rad(Tau*J/12.)*1.43-Z*.51;
            const FVector B=Hub+Rad(Tau*(J+1)/12.)*1.43-Z*.51;
            const FColor Cloth=J%2?Ink(0xfff6e5):Stripe;
            M.Tri(Hub,A,B,Cloth);
            M.Tri(A,B,(A+B)*.5-Z*.19,Cloth);
        }
    }
    void Ibex(FVector P)
    {
        const FVector X=Rad(Tau*R()),Y=Left90(X);
        const FVector Body=P+Z*.76;
        const FColor Fur=Ink(0x9b744e),Hooves=Ink(0x493f39);
        M.Tube(Body-X*.52,Body+X*.39,.185,.236,Fur,8);
        M.Tube(Body+X*.24,Body+X*.55+Z*.33,.21,.14,Fur,8);
        const FVector Face=Body+X*.54+Z*.38;
        M.Tube(Face-X*.07,Face+X*.353-Z*.12,.151,.081,Fur,7);
        M.Tube(Face+X*.11-Z*.12,Face+X*.13-Z*.32,.068,.008,Hooves,5);
        for(double S:{-1.,1.})
        {
            const FVector Horn=Face+Y*(S*.09)+Z*.045;
            FVector Root=Horn;
            for(int32 J=1;J<=7;++J)
            {
                const double A=J*.334;
                const FVector Tip=Horn+X*((std::cos(A)-1.)*.39)+Z*(std::sin(A)*.48)+Y*(S*A*.096);
                M.Tube(Root,Tip,.064-(J-1)*.008,.064-J*.008,Hooves,5);
                Root=Tip;
            }
            for(double D:{-1.,1.})
            {
                const FVector Hip=Body+X*(D*.36)+Y*(S*.113);
                const FVector Knee=Hip-X*.068-Z*.351;
                M.Tube(Hip,Knee,.084,.039,Fur,5);
                M.Tube(Knee,Hip+X*(S*.044)-Z*.97,.039,.028,Hooves,5);
            }
        }
    }
    void Bank(FVector P,bool bDry)
    {
        const bool bHigh=P.Z>1570.;
        const uint32 Flowers[]={0xf4aa35,0x9781e2,0xeb4c50,0xfff1c1,0xdc467f,0xf2c935};
        const uint32 Tint=Flowers[(Route+Rng.RandRange(0,1))%6];
        const uint32 Grass=bDry?0xb6a15d:(bHigh?0x737c42:0x709144);
        const double H=Range(.22,.55);
        if (P.Z>2050. || R()<.18)
        {
            const uint32 Stone=bDry?0xb79872:0x797879;
            const double W=R()*.55+.12;
            Crown(P,W,W*.81,Stone);
            if (P.Z>Range(1730.,2330.)) Crown(P+Z*(W*.47),W*.79,W*.46,0xd7e7ee);
            return;
        }
        if (R()<.24)
        {
            Crown(P+Z*.12,.64,H,Grass,.85);
            Crown(P+Z*(H*.72),.35,H*.53,Grass);
        }
        for (int32 J=0;J<12;++J)
        {
            const FVector D=Rad(2.4*J);
            const FVector A=P+D*Range(.03,.47)-Z*.19;
            const FVector B=A+Z*(H*Range(.75,1.33)+.19)+D*Range(.04,.27);
            const FVector W=Left90(D)*Range(.035,.102);
            TintTri(A-W,A+W,B,Ink(Grass,.52),Ink(Grass,Range(1.06,1.46)));
            if(J%3==1 && !bDry)
            {
                const FVector Axis=Left90(D)*.07;
                M.Quad(B-Axis,B+D*.06+Z*.055,B+Axis,B-D*.06-Z*.055,Ink(Tint));
            }
        }
    }

    void Station(int32 Index)
    {
        // A cadence in whole stations avoids splitting villages on tile borders.
        // Vary the character of successive bays instead of tiling one street.
        const bool Coast=Route<=3, Alps=Route>=7;
        const int32 Cell=Index/8, Period=197+Route*11;
        const int32 District=Cell/Period, Local=Cell%Period;
        const int32 Style=(District*7+Route)%5;
        const double Elevation=Path[Index].Z*.01;
        const FVector Forward=Along(Index),Right=Left90(Forward);
        const double Inland=Alps && Right.Y<0.?1.:-1.;
        const double ToEnd=(Path.Num()-1-Index)*2.-128.;
        const bool Summit=Alps && ToEnd>=7. && ToEnd<23.;
        const bool Town=Local>=7 && Local<(Alps ? 14 : 19+Style) && Elevation<1970.;
        const bool Square=(Coast && Local==12) ||
            (!Coast && !Alps && (Local==13 || (Route==5 && Local==17))) ||
            (Alps && ((Local==13 && Elevation>=1570. && District%2==0 && ToEnd>48.) || Summit));
        const bool Avenue=Local>=20 && Local<29+Style*2;
        const bool ShoreClub=Coast && ((Local>=7 && Local<=24 && Route!=1) ||
            (Local>=46+3*Style && Local<55+5*Style));
        const bool Colony=Coast && Local>=25 && Local<31 && (Route==1 || Style==2);
        const double Density=.54+.23*std::sin(.097*Cell+Route)+.14*std::cos(.39*Cell+Route);
        const bool InHairpin=Alps && FMath::Abs(Forward.X)<.67;
        const bool View=InHairpin || (Local>60 && Local<72+Style*3) || (Local>151 && Local<161);
        if (Square)
        {
            const double S=Alps?Inland:1.;
            const double Lateral=Alps?11.6:(Coast?17.:16.);
            const FVector Face=Coast?-S*Right:(-S*Right*.8-Forward*.6).GetSafeNormal();
            Tower(Ground(Index,Lateral*S)+Z*(Coast?.15:.51),Face);
        }
        // Village, natural woodland, open overlooks and avenues have separate
        // rhythms. This also gives the rider a clear view across a hairpin.
        for (const double S:{-1.,1.})
        {
            const bool Hillside=S==Inland;
            const bool FarSide=Coast && S>0.;
            if (Square && (Alps?Hillside:S>0.)) continue;
            if (Alps && !Hillside && (View || R()<.69)) continue;
            if (Alps && ToEnd<44. && ToEnd>-25.) continue;
            if (!Alps && S>0. && Local>=10 && Local<=(Coast?11:12))
            {
                // Preserve the line of sight to the beacon and mill sails.
                // A bank of flowers replaces the taller roadside tree here.
                for(int32 K=-3;K<=3 && Index+K<Path.Num();++K)
                {
                    const FVector P=Ground(Index+K,6.1+.36*std::sin(5.*K));
                    Garden(P+Z*.23,.85,true,K%3?0xcb3952:0xf4ad45);
                }
                continue;
            }
            const bool Terrace=(Town || (Local==118+Style && Elevation<2480.)) &&
                !InHairpin && !FarSide && (Hillside || (!Alps && R()<.42));
            if (Terrace && (Local%4!=0 || Alps))
            {
                const double D=Alps?11.4:Range(11.6,14.);
                const FVector Foot=Ground(Index,S*D);
                const double Step=FMath::Clamp(.13+Elevation*.00022,.16,.54);
                House(Foot+Z*Step,-S*Forward);
                continue;
            }
            if (ShoreClub && FarSide)
            {
                for(int32 J=0;J<3;++J)
                {
                    const int32 Sample=FMath::Min(Index+J*2,Path.Num()-1);
                    Parasol(Ground(Sample,Range(22.,31.)));
                }
            }
            if (Alps && Hillside && Elevation>790. && Elevation<2780. &&
                (Local%78==44 || Local%78==45))
            {
                Ibex(Ground(Index,Range(6.,7.85)));
                continue;
            }
            if (View && !Hillside) continue;
            const bool Grove=Avenue || (Town && !FarSide);
            if ((Grove && (!FarSide || Local%2==0)) ||
                R()<Density*(FarSide?.46:(View?.52:1.)))
            {
                // A different pitch on the outside of a bend keeps paired
                // trunks from reading as perfect ranks in the chase camera.
                const int32 J=FMath::Clamp(Index+(Grove?0:Rng.RandRange(-2,2)),0,Path.Num()-1);
                const double D=Grove?6.64:Range(6.43,Alps?9.8:11.7);
                Plant(J,S*D,Grove);
            }
            if (!FarSide && !Town && (!Alps || Hillside) && R()<.47*Density)
            {
                const int32 J=FMath::Min(Index+4,Path.Num()-1);
                Plant(J,S*Range(14.,Alps?16.:24.),false);
            }
        }
        if (Coast)
        {
            if (Colony)
            {
                for(int32 J=0;J<4;++J)
                    Flamingo(Ground(Index,Range(44.,52.))+Forward*Range(-5.,6.));
            }
            if ((Local==11 || Local%47==33 || Local==78+Style ||
                (Route==2 && Local%47==35)) && Right.Y>.65)
            {
                Boat(Ground(Index,Range(73.,97.)),Range(9.,15.7));
                if(Route==2 || Local==11) Boat(Ground(Index,Range(119.,132.))+Forward*24.,Range(8.,12.));
            }
        }
    }

    void Produce(int32 First,int32 Last)
    {
        const int32 Bound=FMath::Min(Last,Path.Num());
        // Per-anchor seeds make all geometry independent of streaming order.
        for(int32 I=((First+7)/8)*8;I<Bound;I+=8)
        {
            Rng.Initialize(49397*Route+I*6763+117);
            Station(I);
        }
        for(int32 I=First; I<Bound;++I)
        {
            Rng.Initialize(478643*Route+I*4973+937);
            const double Sign=R()<.5?-1.:1.;
            const bool Sand=Route<=3 && Sign>0.;
            if (R()<(Sand?.36:.62))
                Bank(Ground(I,Sign*Range(4.86,6.36)),Sand);
        }
    }
};
} // namespace SolaraArt

void BuildSolaraLandmarks(FSolaraMesh& Mesh, int32 Route, const TArray<FVector>& PathCm,
                          int32 First, int32 Last)
{
    if (First<0 || Last<=First || PathCm.Num()<2) return;
    SolaraArt::FAtelier(Mesh,Route,PathCm).Produce(First,Last);
}

