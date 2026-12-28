// A six metre lacquered winter figure in local centimetres. The arm rig moves
// only the positions and normals. Vertex order and topology stay fixed.
static void MakeOsloSanta(DrivScenery::FBatch& Batch, double Wave)
{
    using namespace DrivScenery;
    constexpr double Circle = 6.283185307179586;
    const FVector Sky(0.,0.,1.), Forward(.96,-.28,0.), Right(.28,.96,0.);
    const auto At = [&](double X,double Y,double Z){ return Forward*X + Right*Y + Sky*Z; };
    const FColor Lacquer=Paint(0xf12133), Wine=Paint(0xb20d30), Trim=Paint(0xfff6df), Snow=Paint(0xfffffb);
    const FColor Brass=Paint(0xffb73c), LightGold=Paint(0xffdf78), Pine=Paint(0x005444), Fir=Paint(0x00866a);
    const FColor Boot=Paint(0x232036), Sole=Paint(0x151321), Cocoa=Paint(0x492334), Hair=Paint(0xeee2d6);

    struct FOsloRing { double Height, Ahead, Side, Depth, Width; };
    // Revolve a sequence of offset ellipses. Smooth normals come from the
    // meridian and tangent so asymmetric hat, belly and beard keep highlights.
    const auto Draw = [&](FVector Base,FVector Axis,FColor Tint,int32 Steps,double Gloss,const auto& Rings,int32 Count=0)
    {
        if (!Count) Count=static_cast<int32>(sizeof(Rings)/sizeof(FOsloRing));
        const FVector W=Axis.GetSafeNormal();
        const FVector V=FVector::CrossProduct(W, std::abs(FVector::DotProduct(W,Forward))<.995? Forward:Right).GetSafeNormal();
        const FVector U=FVector::CrossProduct(V,W);
        int32 Last=0;
        bool bTip=false;
        for(int32 J=0; J<Count; ++J)
        {
            const FOsloRing& Row=Rings[J];
            const FOsloRing& Lo=Rings[FMath::Max(J-1,0)];
            const FOsloRing& Hi=Rings[FMath::Min(J+1,Count-1)];
            const bool bPoint=Row.Depth==0.;
            int32 First=0;
            for(int32 K=0; K<(bPoint?1:Steps); ++K)
            {
                const double T=Circle*K/Steps, C=std::cos(T), S=std::sin(T);
                const auto Position = [&](const FOsloRing& R){
                    return Base + W*R.Height + U*(R.Ahead + C*R.Depth) + V*(R.Side + S*R.Width);
                };
                const FVector Tangent=V*(C*Row.Width)-U*(S*Row.Depth);
                const FVector Normal=bPoint ? W*(J?1.:-1.) : FVector::CrossProduct(Tangent,Position(Hi)-Position(Lo)).GetSafeNormal();
                const double NZ=Normal.Z;
                double Fres=FMath::Max(0.,FVector::DotProduct(Normal,At(.73,-.44,.52)));
                Fres*=Fres; Fres*=Fres; Fres*=Fres; Fres*=Fres;
                const FColor C0=Mix(Shade(Tint,.95+.095*NZ),Snow,Gloss*Fres);
                const int32 Index=Batch.Vertex(Position(Row),Normal,C0);
                if(!K) First=Index;
            }
            if(J>0)
            {
                for(int32 K=0; K<Steps; ++K)
                {
                    const int32 L=(K+1)%Steps;
                    if(!bTip) Batch.Face(Last+K, Last+L, bPoint?First:First+L);
                    if(!bPoint) Batch.Face(bTip?Last:Last+K, First+L, First+K);
                }
            }
            Last=First;
            bTip=bPoint;
        }
    };
    const auto Oval=[&](FVector P,double X,double Y,double Z,FColor C,int32 N=10,int32 M=5,double Gloss=.2,FVector Axis=FVector(0,0,1))
    {
        FOsloRing S[13];
        for(int32 J=0; J<=M; ++J)
        {
            const double A=Circle*(.5*J/M-.25);
            const double K=(J==0 || J==M)?0.:std::cos(A);
            S[J]={Z*std::sin(A),0.,0.,X*K,Y*K};
        }
        Draw(P,Axis,C,N,Gloss,S,M+1);
    };
    const auto Joint=[&](FVector A,FVector B,double Radius,FColor C,int32 Sides=12)
    {
        const double Span=(A-B).Size();
        Oval((A+B)*.5,Radius,Radius,Span*.5+Radius*.72,C,Sides,7,.37,B-A);
    };
    const auto Block=[&](double X,double Y,double Z,double D,double B,double H,FColor C) {
        Batch.Box(At(X,Y,Z),FVector(D,B,H),C,Forward);
    };

    for(int32 Sign=-1; Sign<=1; Sign+=2)
    {
        const double Foot=Sign*52.;
        const FVector Centre=At(0.,Foot,0.);
        const FOsloRing Leather[]={{0,19,0,0,0},{0,19,0,66,43},{5,19,0,68,45},{11,19,0,67,44},{12,19,0,0,0}};
        const FOsloRing Upper[]={{9,19,0,65,43},{17,19,0,67,43},{32,17,0,64,42},{43,13,0,55,41},
            {49,5,0,43,39},{58,0,0,39,38},{79,0,0,42,41},{83,0,0,0,0}};
        Draw(Centre,Sky,Sole,14,.14,Leather);
        Draw(Centre,Sky,Boot,14,.36,Upper);
        Oval(Centre+Sky*72.,46.,45.,13.,Boot,12,4);
        Oval(Centre+Sky*104.,40.,40.,49.,Wine,12,5);
        Block(44,Foot,72,6,23,13,Brass);
        Block(47,Foot,72,4,17,7,Boot);
    }
    const FOsloRing Coat[]={{114,0,0,0,0},{114,0,0,91,110},{120,0,0,101,121},{148,0,0,106,124},
        {177,4,0,106,121},{208,6,0,102,116},{246,3,0,99,111},{280,0,0,90,102},
        {311,0,0,78,92},{336,0,0,55,70},{345,0,0,0,0}};
    Draw(At(0,0,0),Sky,Lacquer,24,.47,Coat);
    const FOsloRing Hem[]={{108,0,0,0,0},{111,0,0,104,122},{119,0,0,109,128},{134,0,0,110,127},
        {141,0,0,107,125},{143,0,0,100,118}};
    Draw(At(0,0,0),Sky,Trim,24,.1,Hem);
    const FOsloRing Belt[]={{182,4,0,104,119},{184,4,0,110,124},{211,6,0,106,119},{214,6,0,101,114}};
    Draw(At(0,0,0),Sky,Boot,24,.32,Belt);
    Block(114,0,198,8,54,39,Brass);
    Block(119,0,198,4,42,27,Sole);
    Block(121,13,198,5,25,6,LightGold);
    Block(123,-19,213,2,12,3,LightGold);
    for(int32 S=-1; S<=1; S+=2)
    {
        Oval(At(103,29*S,196),9,6,6,Brass,7,4,.65);
        Oval(At(99,29*S,234),8,10,10,Brass,8,5,.6);
        Oval(At(91,34*S,266),8,10,10,Brass,8,5,.6);
    }

    // White beard swept towards the belt, a forked moustache and apple cheeks.
    Oval(At(-15,0,388),90,103,101,Hair,16,8,.09);
    Oval(At(13,0,409),90,95,84,Paint(0xffae80),18,9,.22);
    const FOsloRing Beard[]={{249,112,-13,0,0},{259,106,-8,15,24},{278,96,-2,31,47},
        {307,76,0,51,74},{343,53,0,72,94},{379,42,0,73,99},{405,31,0,44,87},{414,20,0,0,0}};
    Draw(At(0,0,0),Sky,Trim,16,.13,Beard);
    for(int32 S=-1; S<=1; S+=2)
    {
        const double Side=double(S);
        Oval(At(20,S*91,406),18,18,25,Paint(0xff926f),8,5);
        Oval(At(82,Side*54,394),15,24,16,Paint(0xff7a62),10,5,.26,At(0,.15*Side,1));
        Oval(At(98,Side*35,418),8,10,14,Cocoa,10,5,.14);
        Oval(At(105,Side*35-2,423),3,3.4,4,Snow,6,3);
        Oval(At(89,Side*37,441),9,7,21,Snow,9,5,.1,At(-.38,Side,-.17));
        Oval(At(97,Side*59,338),22,23,51,Trim,10,6,.1,At(-.28,.43*Side,1));
        Oval(At(113,Side*28,310),16,21,46,Snow,10,5,.1,At(.02,.29*Side,1));
    }
    Oval(At(123,0,353),8,26,19,Cocoa,12,6,.04);
    Oval(At(129,0,344),4,14,6,Paint(0xf65252),8,4);
    for(int32 S=-1; S<=1; S+=2)
        Oval(At(116,S*32,375),21,15,43,Snow,12,6,.09,At(-.39,S,-.22));
    Oval(At(109,0,394),26,29,23,Paint(0xf86852),14,7,.54);
    Oval(At(131,-8,402),3,6,3,Paint(0xffc39c),7,3);

    // A long floppy cap sweeps away from the waving arm.
    const FOsloRing Cap[]={{462,0,0,96,105},{483,-2,-2,98,108},{518,-4,-6,90,96},
        {550,-6,-18,75,81},{576,-7,-37,55,66},{593,-7,-52,33,42},{600,-7,-63,0,0}};
    Draw(At(0,0,0),Sky,Lacquer,18,.45,Cap);
    const FOsloRing Brim[]={{447,0,0,88,99},{448,0,0,100,111},{457,0,0,105,114},
        {473,-1,0,106,114},{483,-2,0,100,109},{485,-2,0,95,100}};
    Draw(At(0,0,0),Sky,Snow,20,.13,Brim);
    Joint(At(-6,-58,572),At(1,-121,526),27,Lacquer);
    Oval(At(3,-127,507),32,32,32,Snow,12,7,.1);

    // Root, elbow and wrist pivots use a single periodic phase with a small
    // wrist lag. No conditional faces, even if the game freezes the phase.
    const double A=(Wave-std::floor(Wave))*Circle;
    const double Swing=.27+.30*std::sin(A);
    const double Hand=Swing+.34*std::sin(A-.57);
    const FVector Elbow=At(9,178,333+9*std::sin(A));
    const FVector D1=At(.20,std::sin(Swing),std::cos(Swing)).GetSafeNormal();
    const FVector D2=At(.22,std::sin(Hand),std::cos(Hand)).GetSafeNormal();
    const FVector Wrist=Elbow+D1*77.;
    Joint(At(0,78,295),Elbow,48,Lacquer);
    Joint(Elbow,Wrist,42,Lacquer);
    Oval(Wrist-D1*4.,47,47,24,Trim,12,6,.13,D1);
    Oval(Wrist+D2*39.,26,37,47,Wine,14,7,.43,D2);
    const FVector PalmIn=FVector::CrossProduct(Forward,D2).GetSafeNormal();
    Oval(Wrist+D2*30.+PalmIn*33.+Forward*7.,15,16,27,Wine,10,5,.45,D2+PalmIn*.78);
    // Gold four-point star sewn into the palm.
    const FVector Palm=Wrist+D2*39.+(Forward-D2*FVector::DotProduct(Forward,D2)).GetSafeNormal()*28.;
    for(int32 K=0; K<8; ++K)
    {
        const auto Ray=[&](int32 J){ const double T=J*Circle/8.;
            return Palm+(PalmIn*std::cos(T)-D2*std::sin(T))*((J%2)?6.:18.)-Forward*3.; };
        Batch.Tri(Palm+Forward*2.,Ray(K),Ray(K+1),K%2?Brass:LightGold);
    }

    // A pocket-sized fir held on the other side of the coat.
    Joint(At(-3,-80,295),At(15,-142,217),46,Lacquer);
    Joint(At(15,-142,217),At(83,-145,231),42,Lacquer);
    Oval(At(77,-144,228),45,45,23,Trim,12,5,.12,At(1,-.04,.22));
    Batch.Pole(At(113,-156,176),At(113,-156,350),12,8,Paint(0x874226),9,true);
    Oval(At(108,-152,234),38,40,33,Wine,12,7,.33);
    Oval(At(130,-128,250),21,19,15,Wine,9,4,.3);
    for(int32 J=0;J<3;++J)
    {
        const double R=67.-13.*J;
        const FVector Trunk=At(113,-156,277+42*J);
        const FOsloRing Tier[]={{0,0,0,0,0},{-4,0,0,R,R},{2,0,0,R*.97,R*.97},{38,0,0,R*.49,R*.49},{78,0,0,0,0}};
        Draw(Trunk,Sky,J==1?Pine:Fir,12,.17,Tier);
        for(int32 K=0;K<5-J;++K)
        {
            const double Theta=Circle*(K+.15*J)/(5-J);
            Oval(Trunk+At((R-5.)*std::cos(Theta),(R-5.)*std::sin(Theta),9),8,8,9,
                (K+J)%2?Lacquer:Brass,6,3,.52);
        }
    }
    const FVector Star=At(113,-156,441);
    for (int32 K=0;K<10;++K)
    {
        const auto Tip=[&](int32 J) { const double T=J*Circle/10.;
            return Star+(Sky*std::cos(T)-Right*std::sin(T))*((J%2)?13.:28.); };
        Batch.Tri(Star+Forward*9.,Tip(K),Tip(K+1),K%2?LightGold:Brass);
        Batch.Tri(Star-Forward*9.,Tip(K+1),Tip(K),K%2?Brass:LightGold);
    }
}
