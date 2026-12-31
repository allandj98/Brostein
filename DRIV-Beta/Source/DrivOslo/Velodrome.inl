// Included after DrivScenery.cpp's road builder. No road frame, landscape
// materials or collision volumes are required for this self-contained arena.
#include "VelodromePath.h"

namespace Velodrome
{
using DrivScenery::FBatch;
using DrivScenery::Paint;
using DrivScenery::Shade;
using DrivScenery::Up;

struct FSection
{
    FVector Origin,Out,Slope;
    explicit FSection(double S):Origin(At(S)),Out(Outside(S))
    {
        const double A=Bank(S)*(HalfPi/90.);
        Slope=Out*std::cos(A)+Up*std::sin(A);
    }
    FVector Track(double Width,double Lift=0.)const{return Origin+Slope*Width+Up*Lift;}
    FVector Flat(double Width,double Height)const{return Origin+Out*Width+Up*Height;}
};

// Solid, forward-slanted lettering, including the venue boards at the two
// bends. The right and up axes are local to the face, not to the camera.
static void Word(FBatch& B,const FVector& Centre,const FVector& Right,const FVector& Vertical,
                 const char* Name,double Height,FColor Ink)
{
    int32 Length=0;
    while(Name[Length])++Length;
    for(int32 I=0;I<Length;++I)
    {
        const auto P=[&](double X,double Y)
        {
            return Centre+Right*((8.*I+X+.115*(Y-5.)+1.-4.*Length)*Height*.1)
                         +Vertical*((Y-5.)*Height*.1);
        };
        const auto Stroke=[&](double X,double Y,double U,double V)
        {
            const double K=.91/std::sqrt((X-U)*(X-U)+(Y-V)*(Y-V));
            const double W=(V-Y)*K,H=(X-U)*K;
            B.Quad(P(X-W,Y-H),P(U-W,V-H),P(U+W,V+H),P(X+W,Y+H),Ink);
        };
        // Each stroke drawn from bottom to top has its left edge first.
        const auto Left=[&](){Stroke(.9,0.,.9,10.);};
        const auto Stem=[&](){Stroke(5.1,0.,5.1,10.);};
        const auto Bar=[&](double Y){Stroke(0.,Y,6.,Y);};
        const auto Cap=[&](double Low)
        {
            Stroke(.7,9.1,4.65,9.1);
            Stroke(4.,9.33,5.32,8.);
            Stroke(5.1,8.65,5.1,Low+1.35);
            Stroke(5.32,Low+2.,4.,Low+.67);
            Stroke(4.65,Low+.9,.7,Low+.9);
        };
        switch(Name[I])
        {
            case 'B':Left();Cap(4.4);Bar(.9);Stroke(5.1,4.7,5.1,.9);break;
            case 'S':Bar(9.1);Bar(5.);Bar(.9);Stroke(.9,10.,.9,5.);Stroke(5.1,5.,5.1,0.);break;
            case 'G':Left();Bar(9.1);Bar(.9);Stroke(2.8,5.,6.,5.);Stroke(5.1,5.,5.1,0.);break;
            case 'H':Left();Stem();Bar(5.);break;
            case 'E':Left();Bar(9.1);Bar(.9);Stroke(0.,5.,5.1,5.);break;
            case 'T':Bar(9.1);Stroke(3.,10.,3.,0.);break;
            case 'O':case '0':case 'D':Left();Cap(0.);break;
            case 'R':Left();Cap(4.);Stroke(2.6,4.8,5.4,.33);break;
            case 'M':Left();Stem();Stroke(.9,9.4,3.25,4.);Stroke(5.1,9.4,2.75,4.);break;
            case 'N':Left();Stem();Stroke(.8,9.6,5.2,.4);break;
            case 'A':Stroke(.65,.2,2.85,9.8);Stroke(3.15,9.8,5.35,.2);Bar(3.3);break;
            case 'L':Left();Bar(.9);break;
            case 'V':Stroke(.65,9.8,2.85,.2);Stroke(3.15,.2,5.35,9.8);break;
            case 'I':Bar(.9);Bar(9.1);Stroke(3.,10.,3.,0.);break;
            case '2':Bar(9.1);Bar(5.);Bar(.9);Stroke(5.1,10.,5.1,5.);Stroke(.9,5.,.9,0.);break;
            case '5':Bar(9.1);Bar(5.);Bar(.9);Stroke(.9,10.,.9,5.);Stroke(5.1,5.,5.1,0.);break;
        }
    }
}

struct FHall
{
    FBatch& B;
    const FColor Ink=Paint(0x0c1d31), Blue=Paint(0x143859), Teal=Paint(0x007f93);
    const FColor White=Paint(0xfff8e8), Mint=Paint(0xbaff49), Red=Paint(0xd92042);
    const FColor Steel=Paint(0x506275), Zinc=Paint(0xa7bac3), Birch=Paint(0xc88b51);
    explicit FHall(FBatch& InBatch):B(InBatch){}

    void Deck()
    {
        // Stagger the board ends and shade the two long edges separately.
        // All edges, including the paint, follow the same 25 cm stations.
        constexpr int32 Rows=1000;
        constexpr double Pitch=LapLength/Rows;
        TArray<FSection> Sections;
        Sections.Reserve(Rows+1);
        for(int32 I=0;I<=Rows;++I)Sections.Emplace(Pitch*I);
        const auto Ribbon=[&](double L,double R,double Lift,FColor Colour,int32 Plank=-1)
        {
            for(int32 I=0;I<Rows;++I)
            {
                const FSection& A=Sections[I];
                const FSection& C=Sections[I+1];
                const FVector P=A.Track(L,Lift),Q=C.Track(L,Lift);
                const FVector V=A.Track(R,Lift),W=C.Track(R,Lift);
                const auto Normal=[&](int32 K)
                {
                    const double Side=.5*(L+R);
                    const FVector Along=Sections[(K+1)%Rows].Track(Side)-Sections[(K+Rows-1)%Rows].Track(Side);
                    return FVector::CrossProduct(Along,Sections[K].Slope).GetSafeNormal();
                };
                const FVector N=Normal(I),M=Normal(I+1);
                FColor Dark=Colour,Bright=Colour,NextDark=Colour,NextBright=Colour;
                if(Plank>=0)
                {
                    const int32 Run=15+Plank%9,Offset=I+Plank*13;
                    const int32 Joint=Offset/Run;
                    const double Wave=std::sin(Plank*3.7+Joint*8.177);
                    const double Edge=.5*(L+R);
                    const double Tyres=std::exp(-FMath::Square((Edge-12.)/35.))+
                                        .53*std::exp(-FMath::Square((Edge-103.)/51.));
                    const double Varnish=.024*std::sin(Plank*2.13+.43*Joint)+.019*std::cos(3.76*Joint);
                    const double Tone=(.972+.076*Wave+Varnish)*(1.-.087*Tyres);
                    // Longitudinal grain is continuous between survey rows
                    // within each board. End grain changes only at a butt joint.
                    auto Grain=[&](int32 K,double T){
                        double A=.241*K+Plank*3.622+T;
                        return .029*std::sin(A)+.016*std::sin(A*2.84+.31*Wave)
                            +.014*std::cos(A*.79+3.1*T);
                    };
                    Dark=Shade(Colour,Tone*(.935+Grain(I,0.)));
                    Bright=Shade(Colour,Tone*(1.036+Grain(I,1.1)));
                    NextDark=Shade(Colour,Tone*(.935+Grain(I+1,0.)));
                    NextBright=Shade(Colour,Tone*(1.036+Grain(I+1,1.1)));
                    if(Offset%Run==0){
                        const FVector JointLift=Up*.113;
                        B.Quad(P+JointLift,P+(Q-P)*.026+JointLift,V+(W-V)*.026+JointLift,
                               V+JointLift,Shade(Colour,Tone*.67));
                    }
                    // Follow the bank with short tapered fibres, below all
                    // race paint. Their small parallax reads at tyre height.
                    if(Offset%Run>=3 && Offset%Run<=8 && (Plank+Joint)%3!=1){
                        auto Fibre=[&](const FSection& Section,int32 K,double Side){
                            const double T=(K-3)/6.;
                            const double Bend=.74*std::sin(3.141593*T+Wave);
                            return Section.Track(Edge+2.12*Wave+Bend+Side*.36*std::sin(.1+2.91*T),.082);
                        };
                        const int32 K=Offset%Run;
                        B.Quad(Fibre(A,K,-1.),Fibre(C,K+1,-1.),Fibre(C,K+1,1.),Fibre(A,K,1.),
                               Shade(Colour,Tone*(Wave>.27?1.081:.83)));
                    }
                }
                const int32 J=B.Vertex(P,N,Dark);
                B.Vertex(Q,M,NextDark); B.Vertex(W,M,NextBright); B.Vertex(V,N,Bright);
                B.Face(J,J+1,J+2); B.Face(J,J+2,J+3);
            }
        };
        for(int32 J=0;J<74;++J)
        {
            const double Tint=.982+.036*std::sin(J*1.72)+.026*std::sin(J*27.05);
            Ribbon(-20.+10.*J,-10.+10.*J,0.,Paint(J%5?0xe9c18d:0xddad77,Tint),J);
        }
        Ribbon(-112.,-20.,0.,Paint(0x309dc8));
        Ribbon(-112.,-108.,.2,White);
        Ribbon(-2.5,2.5,.28,Paint(0x17151a));
        Ribbon(62.5,68.,.28,Paint(0xca152e));
        Ribbon(245.,251.,.28,Paint(0x064bb2));
        Ribbon(712.,720.,.30,White);
        const auto Mark=[&](double S,double Span,double L,double R,double Lift,FColor Colour)
        {
            const FSection A(S-.5*Span),C(S+.5*Span);
            B.Quad(A.Track(L,Lift),C.Track(L,Lift),C.Track(R,Lift),A.Track(R,Lift),Colour);
        };
        Mark(0.,.72,-112.,720.,.52,White);
        Mark(0.,.046,-112.,720.,.83,Ink);
        Mark(125.,.05,-20.,720.,.5,Red);
        Mark(50.,.05,-20.,720.,.5,White);
        for(int32 J=1;J<50;++J)
        {
            if(J==10||J==25)continue;
            Mark(5.*J,.047,-20.,J%2?4.:15.,.53,Ink);
        }
        for(int32 I=0;I<Rows;++I)
        {
            const FSection& A=Sections[I];
            const FSection& C=Sections[I+1];
            // Lay a flat safety apron outside the blue strip, then a low
            // sprung barrier on the infield. No hard edge on the riding line.
            const auto Apron=[&](double L,double R,FColor Colour)
            {
                const auto Floor=[](const FSection& S,double W)
                {
                    return S.Track(-112.)+(S.Flat(-540.,-87.)-S.Track(-112.))*W;
                };
                B.Quad(Floor(A,L),Floor(C,L),Floor(C,R),Floor(A,R),Colour);
            };
            Apron(1.,.77,Paint(0x2d6377)); Apron(.77,.755,White);
            Apron(.755,0.,Paint(0x7698a5));
            const auto Edge=[&](double L,double R,FColor Colour)
            {
                B.Quad(A.Flat(-540.,L),C.Flat(-540.,L),C.Flat(-540.,R),A.Flat(-540.,R),Colour);
            };
            Edge(20.,14.,Mint); Edge(14.,-74.,(I/25)%2?Blue:Ink); Edge(-74.,-88.,Teal);
            B.Quad(A.Flat(-559.,20.),C.Flat(-559.,20.),C.Flat(-540.,20.),A.Flat(-540.,20.),Zinc);
            B.Quad(A.Flat(-559.,-125.),C.Flat(-559.,-125.),C.Flat(-559.,20.),A.Flat(-559.,20.),Ink);
            const auto Rail=[&](double L,double R,FColor Colour)
            {
                B.Quad(A.Track(720.,L),C.Track(720.,L),C.Track(720.,R),A.Track(720.,R),Colour);
            };
            Rail(0.,12.,Birch); Rail(12.,111.,(I/40)%2?Ink:Blue);
            Rail(111.,119.,Mint); Rail(119.,133.,Ink);
            B.Quad(A.Track(720.,133.),C.Track(720.,133.),C.Track(738.,133.),A.Track(738.,133.),Zinc);
            const FColor Lining=(I%5==0)?Paint(0x213346):Paint(0x324e60,.96+.06*std::sin(I*.33));
            B.Quad(A.Track(738.,133.),C.Track(738.,133.),C.Flat(904.,670.),A.Flat(904.,670.),Lining);
            B.Tri(FVector(0.,0.,Datum-125.),C.Flat(-559.,-125.),A.Flat(-559.,-125.),Paint(0x415464));
        }
        for(int32 I=0;I<20;++I)
        {
            const double S=I*12.5;
            const FSection F(S);
            const FVector Axis=FVector::CrossProduct(F.Out,Up);
            Word(B,F.Flat(-532.,-30.),Axis,Up,I%2?"BROSTEIN":"VALLE HOVIN",I%2?31.:32.,I%2?Mint:White);
            if(Bank(S)<12.1||Bank(S)>42.9)
                Word(B,F.Track(720.,62.)-F.Out*8.,-Axis,Up,"BROSTEIN",31.,White);
        }
    }
    // Two identical end scoreboards, angled towards the approaching
    // straight so the whole venue name resolves from the chase camera.
    void Board(double S)
    {
        const FSection F(S);
        const FVector T=FVector::CrossProduct(F.Out,Up);
        const auto Panel=[&](double X,double Y,double Z,double W,double D,double H,FColor Colour)
        {
            B.Box(F.Flat(Y,Z)+T*X,FVector(W,D,H),Colour,T);
        };
        Panel(0.,860.,883.,1770.,68.,476.,Ink);
        Panel(0.,822.,883.,1740.,10.,448.,Paint(0x081428));
        Panel(0.,810.,1090.,1740.,10.,13.,Mint);
        Panel(0.,810.,682.,1740.,10.,7.,Teal);
        Panel(0.,810.,835.,1510.,8.,3.,Steel);
        Word(B,F.Flat(807.,954.),-T,Up,"GHETTODROMEN",148.,White);
        Word(B,F.Flat(807.,758.)+T*275.,-T,Up,"VALLE HOVIN",77.,Mint);
        Word(B,F.Flat(807.,758.)-T*551.,-T,Up,"250 M",77.,White);
        for(double Side:{-1.,1.})
        {
            Panel(685.*Side,879.,1300.,20.,20.,450.,Steel);
            Panel(809.*Side,803.,936.,17.,9.,140.,Teal);
        }
    }

    // A cloth flag in each end stand. Split the creases at colour boundaries
    // so the Nordic cross shares vertices with the red field.
    void Flag(double S)
    {
        const FSection F(S);
        const FVector Right=FVector::CrossProduct(Up,F.Out);
        const auto Cloth=[&](double X,double Y)
        {
            const double Wave=std::sin(X*2.1+.27*Y)+.45*std::sin(X*3.4-Y*.13);
            return F.Flat(952.+Y*.72*Wave,1365.-32.*Y)+Right*((X-11.)*32.);
        };
        for(int32 I=0;I<88;++I)
        {
            const double L=.25*I,R=L+.25;
            for(int32 J=0;J<16;++J)
            {
                const bool Cross=(L>=7.&&L<9.)||(J>=7&&J<9);
                const bool Border=(L>=6.&&L<10.)||(J>=6&&J<10);
                B.Quad(Cloth(L,J),Cloth(R,J),Cloth(R,J+1),Cloth(L,J+1),Cross?Ink:Border?White:Red);
            }
        }
        B.Pole(Cloth(-1.,0.),Cloth(23.,0.),8.,8.,Zinc,6);
        for(double X:{0.,22.})B.Pole(Cloth(X,0.),Cloth(X,0.)+Up*442.,3.,3.,Steel,4);
    }

    void Gallery()
    {
        // Independent concrete terraces and moulded seats follow the oval
        // on a wider pitch. Radius-dependent counts keep the aisles clear.
        constexpr int32 Bays=100;
        constexpr double Step=LapLength/Bays;
        for(int32 J=0;J<Bays;++J)
        {
            const FSection A(Step*J),C(Step*(J+1));
            const FVector Axis=(C.Flat(1470.,0.)-A.Flat(1470.,0.)).GetSafeNormal();
            const FVector Out=FVector::CrossProduct(Up,Axis);
            const auto Strip=[&](double X,double Z,double Y,double H,FColor Colour)
            {
                B.Quad(A.Flat(X,Z),C.Flat(X,Z),C.Flat(Y,H),A.Flat(Y,H),Colour);
            };
            Strip(898.,660.,911.,702.,Steel);
            Strip(911.,702.,1050.,702.,Paint(0x626976));
            const bool Aisle=J%5==2;
            for(int32 Row=0;Row<11;++Row)
            {
                const double X=1050.+Row*84.,Z=702.+Row*45.;
                Strip(X,Z,X,Z+45.,Aisle?Steel:Ink);
                Strip(X,Z+45.,X+84.,Z+45.,Aisle?Zinc:Steel);
                if(Aisle)
                {
                    Strip(X+5.,Z+45.4,X+12.,Z+45.4,White);
                    continue;
                }
                const FVector P=A.Flat(X+51.,Z+79.),Q=C.Flat(X+51.,Z+79.);
                const double Span=(P-Q).Size();
                const int32 Seats=FMath::Max(1,int32(Span/53.));
                for(int32 K=0;K<Seats;++K)
                {
                    const FVector Seat=P+(Q-P)*((K+.5)/Seats);
                    const FVector R=Axis*(Span/Seats*.443);
                    const FVector L=Seat-R,V=Seat+R;
                    const FVector Back=Up*42.+Out*7.;
                    const double Gain=1.+.21*std::sin(14.*J+Row*2.93+K*22.96);
                    const FColor Colour=Shade((J/5)%2 ?
                        (Row%6==2?Paint(0x528fa5):Paint(0x285775)) :
                        (Row%6==2?Paint(0x29b3c1):Paint(0x126681)),Gain);
                    B.Quad(L-Out*33.,V-Out*33.,V+Out*9.,L+Out*9.,Colour);
                    B.Quad(L,V,V+Back,L+Back,Colour);
                    B.Quad(L+Back,V+Back,V+Back+Out*5.,L+Back+Out*5.,Shade(Colour,1.36));
                    B.Quad(L-Out*33.-Up*6.,V-Out*33.-Up*6.,V-Out*33.,L-Out*33.,Ink);
                }
            }
            Strip(1974.,1197.,1974.,1310.,Blue);
            Strip(1974.,1310.,1974.,1327.,Paint(0x7cdbe9));
            Strip(1974.,1327.,1974.,1570.,Paint(J%3?0x58758b:0x415b74));
            Strip(1974.,1570.,1974.,1650.,Ink);
            const auto Post=[&](double Side,double Base,double Tip,double Size,FColor Colour)
            {
                B.Pole(A.Flat(Side,Base),A.Flat(Side,Tip),Size,Size,Colour,5);
            };
            Post(1960.,1197.,1650.,14.,Steel);
            Post(937.,701.,785.,4.,Zinc);
            B.Pole(A.Flat(937.,785.),C.Flat(937.,785.),5.,5.,Zinc,5);
            if(Aisle)
            {
                // Safety nosings on the half steps and aisle marker lamps.
                for(int32 K=0;K<11;++K){
                    const double W=1050.+K*84.,H=702.+K*45.;
                    Strip(W-40.,H,W-40.,H+22.5,Steel);
                    Strip(W-40.,H+22.5,W,H+22.5,Shade(Zinc,.89));
                    Strip(W-40.,H+22.95,W-33.,H+22.95,White);
                    if(K%2==0){
                        const FVector Pin=A.Flat(W-42.,H+12.)+Axis*18.;
                        B.Box(Pin,FVector(24.,5.,12.),Ink,Axis);
                        B.Box(Pin-Out*3.,FVector(16.,2.,5.),Paint(0xffe4aa),Axis);
                    }
                }
                for(double X:{1070.,1470.,1880.})
                {
                    const double Z=750.+.535*(X-1070.);
                    Post(X,Z-28.,Z+86.,4.,Zinc);
                }
                B.Pole(A.Flat(1070.,836.),A.Flat(1880.,1269.),4.,4.,Zinc,5);
            }
            // Ring roof and laminated timber cantilevers. A clear central
            // skylight gives the track a broad key light and moving shadows.
            Strip(1980.,1650.,905.,1840.,Paint(J%2?0x754f35:0x805a3a));
            Strip(905.,1770.,905.,1840.,Steel);
            Strip(905.,1742.,905.,1770.,White);
            B.Pole(A.Flat(1974.,1600.),A.Flat(907.,1790.),24.,24.,Birch,6);
            B.Pole(A.Flat(1974.,1380.),A.Flat(1275.,1725.),10.,10.,Zinc,5);
            B.Pole(A.Flat(905.,1741.),C.Flat(905.,1741.),11.,11.,Ink,6);
            if(J%2==0)
            {
                const FVector Mid=(A.Flat(913.,1703.)+C.Flat(913.,1703.))*.5;
                B.Box(Mid,FVector(202.,57.,35.),Ink,Axis);
                for(double Side:{-1.,1.}){
                    const FVector Hanger=Mid+Axis*(Side*84.);
                    B.Pole(Hanger,Hanger+Up*46.-Out*8.,4.,4.,Zinc,5);
                }
                const FVector Face=(-Out*.78-Up*.626).GetSafeNormal();
                const FVector Rise=FVector::CrossProduct(Face,Axis);
                for(int32 K=-2;K<=2;++K){
                    const FVector Tile=Mid+Axis*(K*38.)+Face*40.;
                    B.Pole(Tile-Face*27.,Tile,14.,17.,Steel,8);
                    for(double V:{-1.,1.})for(double U:{-1.,1.}){
                        const FVector Lamp=Tile+Axis*(U*7.3)+Rise*(V*7.3)+Face;
                        const FVector Left=Axis*6.55,High=Rise*6.55;
                        B.Quad(Lamp-Left-High,Lamp+Left-High,Lamp+Left+High,Lamp-Left+High,White);
                    }
                }
            }
        }
        // Bowstring trusses across the skylight. Their ends are borne by
        // the inner ring beam at both sides, including the shortened spans.
        for(int32 I=-5;I<=5;++I)
        {
            const double X=I*1020.;
            double Lo=0.,Hi=Quarter;
            for(int32 K=0;K<18;++K)
            {
                const double M=.5*(Lo+Hi);
                if(FSection(M).Flat(905.,0.).X<std::abs(X))Lo=M;else Hi=M;
            }
            const double Span=FSection(Lo).Flat(905.,0.).Y;
            const auto Rib=[&](int32 K,double Gap)
            {
                const double T=K/9.-1.;
                return FVector(X,T*Span,Datum+1800.+365.*(1.-T*T)-Gap);
            };
            for(int32 K=0;K<18;++K)
            {
                B.Pole(Rib(K,0.),Rib(K+1,0.),19.,19.,Birch,6);
                B.Pole(Rib(K,135.),Rib(K+1,135.),8.,8.,Steel,5);
                B.Pole(Rib(K,K%2?0.:135.),Rib(K+1,K%2?135.:0.),5.,5.,Zinc,4);
            }
        }
        Board(46.); Board(171.);
        Flag(69.); Flag(194.);
    }
    void Spectators()
    {
        // Small groups in alternating banks, with clear steps and sight
        // lines to the boards. Keep silhouettes on the terraces so they
        // stay seated through the bank transitions. Render this optional
        // detail last, after the track and the mechanics' bays.
        FRandomStream People(23517);
        auto R=[&](){return double(People.FRand());};
        const uint32 Coats[]={0xd94430,0xe1dcc8,0x698797,0x242e45,0xe5ac46,0x237f86,0xef5558,0x394b60};
        const uint32 Skin[]={0xc98965,0x844e3a,0xffcca2,0xe1a986,0xf4bc9b};
        const uint32 Hair[]={0x362826,0x493635,0x966748,0xc29663,0x26282f};
        for(int32 J=0;J<100;++J){
            if(J%5==2)continue;
            const FSection A(2.5*J),C(2.5*(J+1));
            const FVector Along=(C.Flat(1470.,0.)-A.Flat(1470.,0.)).GetSafeNormal();
            const FVector Out=FVector::CrossProduct(Up,Along);
            for(int32 Row=0;Row<11;++Row){
                if(R()>(Row<6?.34:.13))continue;
                const double X=1101.+Row*84.,Z=781.+Row*45.;
                const FVector P=A.Flat(X,Z),Q=C.Flat(X,Z);
                const int32 Seats=FMath::Max(1,int32((Q-P).Size()/53.));
                const int32 Count=FMath::Min(Seats,People.RandRange(2,4));
                const int32 First=People.RandRange(0,Seats-Count);
                for(int32 K=First;K<First+Count;++K){
                    if(!B.Fits(200))return;
                    const FVector Seat=P+(Q-P)*((K+.5)/Seats)-Out*13.;
                    const double Tall=.81+.23*R();
                    const FVector Hips=Seat+Up*8.;
                    const FVector Back=Hips+Up*(42.*Tall)-Out*(3.+R()*10.)+Along*(R()*8.-4.);
                    const FVector Chin=Back+Up*(8.*Tall)-Out*3.;
                    const FColor Jacket=Paint(Coats[People.RandRange(0,7)],.83+.24*R());
                    const FColor Face=Paint(Skin[People.RandRange(0,4)]);
                    const FColor Cap=R()<.24?Red:Paint(Hair[People.RandRange(0,4)]);
                    const FColor Trousers=R()<.5?Ink:Steel;
                    B.Pole(Hips-Up*5.,Back,15.,18.,Jacket,7,true);
                    B.Pole(Back,Chin,6.,6.,Face,5);
                    B.Pole(Chin,Chin+Up*17.,8.,10.,Face,7);
                    B.Pole(Chin+Up*14.,Chin+Up*22.,10.8,7.,Cap,7,true);
                    const bool Cheering=R()<.18;
                    for(double S:{-1.,1.}){
                        const FVector Joint=Hips+Along*(S*8.);
                        const FVector Knee=Joint-Out*29.;
                        const FVector Foot=Knee+Up*(-37.)+Out*3.;
                        B.Pole(Joint,Knee,9.,7.,Trousers,5);
                        B.Pole(Knee,Foot,7.,5.,Trousers,5);
                        B.Pole(Foot,Foot-Out*12.,5.,4.,White,5,true);
                        const FVector Arm=Back+Along*(S*15.)-Up*4.;
                        const FVector Elbow=Arm+Along*(S*4.)-Out*10.+Up*(Cheering?16.:-21.);
                        const FVector Hand=Cheering ? Elbow+Up*(17.+R()*9.)-Out*8. :
                                                      Knee+Up*10.-Out*2.;
                        B.Pole(Arm,Elbow,6.,5.2,Jacket,5);
                        B.Pole(Elbow,Hand,5.2,4.2,Jacket,5);
                        B.Pole(Hand,Hand+(Hand-Elbow).GetSafeNormal()*7.,4.6,3.,Face,5,true);
                    }
                }
            }
        }
    }

    void Infield()
    {
        const FVector Floor(0.,0.,Datum-124.);
        const FVector X(1.,0.,0.),Y(0.,1.,0.);
        // Two team pits on either side of the central warm-up floor. Each
        // work bay has a toolbox, a spare wheel rack and a parked track bike.
        for(double Side:{-1.,1.})
        {
            const FVector Along=X*Side,Across=Y*Side;
            const auto P=[&](double S,double W,double H){return Floor+Along*S+Across*W+Up*H;};
            const auto Box=[&](double S,double W,double H,double L,double D,double Z,FColor Colour)
            {B.Box(P(S,W,H),FVector(L,D,Z),Colour,Along);};
            Box(0.,1200.,.4,6830.,930.,.8,Blue);
            Box(0.,740.,1.,6830.,8.,2.,White);
            Box(0.,1650.,1.,6830.,8.,2.,Teal);
            Word(B,P(0.,374.,3.),Along,-Across,"BROSTEIN",232.,White);
            for(int32 J=-3;J<=3;++J)
            {
                const double S=J*920.;
                const FColor Team=J%3==0?Red:J%3==1?Mint:Teal;
                Box(S,1130.,85.,790.,15.,168.,Ink);
                Box(S,1130.,169.,790.,19.,13.,Team);
                Box(S-330.,1260.,64.,21.,257.,126.,Blue);
                Box(S-100.,1174.,52.,213.,78.,103.,Steel);
                Box(S-100.,1174.,105.,237.,88.,8.,Birch);
                for(int32 K=0;K<4;++K)Box(S-100.,1214.,15.+K*24.,197.,3.,17.,Ink);
                Box(S+230.,1475.,22.,90.,56.,43.,Team);
                Box(S+230.,1475.,46.,92.,60.,7.,White);
                Word(B,P(S-94.,1141.,138.),Along,Up,"BROSTEIN",21.,White);
                const auto Wheel=[&](FVector Hub)
                {
                    const auto Rim=[&](int32 K)
                    {
                        const double A=K*(HalfPi/6.);
                        return Along*std::cos(A)+Up*std::sin(A);
                    };
                    for(int32 K=0;K<24;++K)
                    {
                        const FVector A=Rim(K),D=Rim(K+1);
                        B.Quad(Hub+A*34.,Hub+D*34.,Hub+D*26.,Hub+A*26.,Ink);
                        B.Quad(Hub+A*26.,Hub+D*26.,Hub+D*34.,Hub+A*34.,Ink);
                        if(K%3==0)B.Pole(Hub,Hub+A*28.,.35,.35,Zinc,3);
                    }
                };
                Wheel(P(S+244.,1150.,110.)); Wheel(P(S+315.,1150.,110.));
                const FVector Base=P(S+69.,1340.,2.);
                const auto Bike=[&](double U,double V){return Base+Along*U+Up*V;};
                const auto Tube=[&](double A,double C,double D,double E,double R,FColor Colour)
                {B.Pole(Bike(A,C),Bike(D,E),R,R,Colour,6);};
                Wheel(Bike(-42.,34.));Wheel(Bike(60.,34.));
                Tube(-42.,34.,0.,29.,1.7,Team); Tube(-42.,34.,-12.,80.,1.3,Team);
                Tube(0.,29.,-19.,104.,2.7,Team); Tube(-13.,81.,43.,83.,2.,Team);
                Tube(0.,29.,48.,75.,3.,Team); Tube(60.,34.,40.,94.,1.8,Ink);
                Tube(-31.,103.,-8.,104.,2.6,Ink); Tube(40.,94.,57.,94.,1.7,Ink);
                Tube(57.,94.,61.,83.,1.6,Ink); Tube(61.,83.,52.,79.,1.6,Ink);
                B.Pole(Bike(0.,29.)+Across*5.,Bike(0.,29.)-Across*5.,9.,9.,Ink,12,true);
                Box(S+26.,1340.,6.,18.,48.,10.,Steel);
                // Three-drum warm-up rollers, with a narrow drive belt
                // between the middle and front cylinders.
                for(double Edge:{-1.,1.})
                    Box(S-178.,1460.+Edge*31.,6.,159.,5.,12.,Team);
                for(double X0:{-58.,-22.,48.}){
                    FVector Drum=P(S-178.+X0,1460.,8.);
                    B.Pole(Drum-Across*28.,Drum+Across*28.,6.5,6.5,Zinc,10,true);
                    for(double End:{-1.,1.})
                        B.Pole(Drum+Across*(End*27.),Drum+Across*(End*34.),2.,2.,Steel,6,true);
                }
                for(double H:{1.8,14.2})Box(S-165.,1484.,H,70.,1.8,1.4,Ink);
                for(int32 K=0;K<4;++K)
                    Box(S-100.,1216.5,20.+K*24.,94.,3.,2.7,Zinc);
                // A row of bidons on the pit bench.
                for(int32 K=0;K<3;++K){
                    const FVector Bottle=P(S-176.+K*15.,1182.,109.);
                    B.Pole(Bottle,Bottle+Up*18.,4.2,4.2,White,8);
                    B.Pole(Bottle+Up*8.,Bottle+Up*14.,4.35,4.35,Team,8);
                    B.Pole(Bottle+Up*18.,Bottle+Up*21.,4.2,2.,White,8);
                    B.Pole(Bottle+Up*21.,Bottle+Up*24.,2.1,1.7,Ink,8,true);
                }
            }
            // Timing camera and upright visible across the home straight.
            const FSection Gate(Side>0.?0.:125.);
            B.Box(Gate.Flat(-575.,86.),FVector(19.,19.,424.),Steel);
            B.Box(Gate.Flat(-559.,295.),FVector(48.,80.,34.),Ink);
            B.Box(Gate.Flat(-518.,295.),FVector(22.,10.,23.),Teal);
            B.Box(Gate.Flat(-559.,231.),FVector(20.,43.,10.),Red);
            const FVector Lens=Gate.Flat(-510.,295.);
            B.Pole(Lens,Lens+Across*24.,11.,14.,Steel,12);
            B.Pole(Lens+Across*24.,Lens+Across*26.,12.,12.,Ink,12,true);
            B.Pole(Lens+Across*26.,Lens+Across*27.,7.,7.,Paint(0x4881a4),12,true);
            B.Box(Gate.Flat(-572.,36.),FVector(23.,24.,50.),Red);
            if(Side>0.){
                // Brass last-lap bell on a bracket beside the home camera.
                const FVector Knob=Gate.Flat(-573.,175.)-Along*66.;
                const FColor Brass=Paint(0xca9643);
                B.Pole(Knob,Knob+Along*66.,4.,4.,Steel,6);
                B.Pole(Knob-Up*13.,Knob,3.,3.,Brass,8);
                B.Pole(Knob-Up*36.,Knob-Up*12.,16.,9.,Brass,14,true);
                B.Pole(Knob-Up*42.,Knob-Up*35.,22.,16.,Brass,14);
                B.Pole(Knob-Up*51.,Knob-Up*32.,2.5,2.5,Ink,6);
                B.Pole(Knob-Up*54.,Knob-Up*47.,5.,4.,Brass,8,true);
            }
        }
    }
};
} // namespace Velodrome

void BuildVelodrome(UProceduralMeshComponent* Mesh)
{
    if(!IsValid(Mesh))return;
    DrivScenery::FBatch Batch;
    Velodrome::FHall Hall(Batch);
    Hall.Deck();
    Hall.Gallery();
    Hall.Infield();
    Hall.Spectators();
    const TArray<FVector2D> UV;
    const TArray<FProcMeshTangent> Tangents;
    Mesh->CreateMeshSection(0,Batch.Points,Batch.Indices,Batch.Normals,UV,Batch.Colors,Tangents,false);
}
