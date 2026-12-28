// Small street features follow the exact slope and crown. Positive offsets
// are to the uphill rider's right. These faces never affect collision.
static void DrivOsloStreet(FWorld& W)
{
    FRandomStream Pattern(13217);
    auto& B=W.Batch;
    auto Face=[&](double S0,double S1,double X0,double X1,double Lift,FColor Colour)
    {
        const FVector Z=Up*Lift;
        B.Quad(W.Ground(S0,X0)+Z,W.Ground(S1,X0)+Z,
               W.Ground(S1,X1)+Z,W.Ground(S0,X1)+Z,Colour);
    };
    const FColor Cast=Paint(0x383835), Iron=Paint(0x56544e), Pit=Paint(0x191c1c);
    for(double D=16.;D<3390.;D+=31.+Pattern.FRand()*21.)
    {
        const double S=D-W.Start;
        if(S<1. || S>W.Length-2. || FDrivJunctions::Blocks(D,3.25,1.)) continue;
        // Small grated gully flush against the kerb. Slots run across the wheel.
        Face(S-.31,S+.31,2.985,3.365,.84,Cast);
        Face(S-.27,S+.27,3.018,3.337,1.04,Pit);
        for(int32 K=0;K<7;++K)
            Face(S-.236+.072*K,S-.207+.072*K,3.018,3.337,1.21,Iron);
        Face(S-.27,S+.27,3.155,3.18,1.25,Cast);
    }
    for(double D=34.;D<3090.;D+=65.+Pattern.FRand()*69.)
    {
        const double S=D-W.Start;
        if(S<2. || S>W.Length-2.)continue;
        const double Offset=(Pattern.FRand()>.48 ? -1. : 1.)*(.69+Pattern.FRand()*.28);
        // Concrete collar with a recessed cast-iron lid.
        for(int32 K=0;K<16;++K)
        {
            auto Rim=[&](double R,int32 I,double Z){
                const double A=Turn*I/16.;
                return W.Ground(S+R*std::cos(A),Offset+R*std::sin(A))+Up*Z;
            };
            B.Quad(Rim(.39,K,.54),Rim(.39,K+1,.54),Rim(.33,K+1,.63),Rim(.33,K,.63),Paint(0x676560));
            B.Quad(Rim(.33,K,.63),Rim(.33,K+1,.63),Rim(.293,K+1,.65),Rim(.293,K,.65),Pit);
            B.Tri(W.Ground(S,Offset)+Up*.7,Rim(.293,K,.66),Rim(.293,K+1,.66),Cast);
        }
        for(int32 I=-3;I<=3;++I){
            const double L=.265-.015*I*I;
            Face(S-L,S+L,Offset+.065*I,Offset+.065*I+.014,.97,Iron);
        }
    }
    // Fine, weathered tar repairs. Keep the visual gaps between strips long
    // enough to read as repairs rather than an additional lane marking.
    for(double D=8.;D<5410.;D+=12.+Pattern.FRand()*36.)
    {
        const double Sign=Pattern.FRand()>.44 ? 1. : -1.;
        const double Outer=Sign*(.4+2.43*Pattern.FRand());
        const int32 Count=12+Pattern.RandRange(0,34);
        const FColor Seal=Mix(Paint(0x222425),Paint(0x363738),Pattern.FRand());
        double X=Outer,T=D-W.Start;
        if(T<0. || T>W.Length-16.)continue;
        for(int32 K=0;K<Count;++K)
        {
            const double X1=X+.34*(Outer-X)+.143*(Pattern.FRand()-.5);
            const double T1=T+.074+.238*Pattern.FRand();
            const double Half=.01+.015*Pattern.FRand();
            const FVector Lift=Up*.37;
            B.Quad(W.Ground(T,X-Half)+Lift,W.Ground(T1,X1-Half)+Lift,
                   W.Ground(T1,X1+Half)+Lift,W.Ground(T,X+Half)+Lift,Seal);
            X=X1;T=T1;
        }
    }
}

// Build the facing slope in bands. Use world space so the skyline does
// not turn with the camera. Layered silhouettes continue across hairpins.
static void DrivHillside(FWorld& W)
{
    const FVector Mid=(W.Path[0]+W.Path.Last())*.5;
    const FVector Axis=FDrivRoadFrame::Flat(W.Path.Last()-W.Path[0]);
    FRandomStream Ridge(7731);
    const double Radius=W.Length*.5+260.;
    const auto SkyPoint=[&](double T,double Depth){
        const FVector Direction=Radial(T);
        const double K=Ease((FVector::DotProduct(Direction,Axis)+.87)/1.55);
        const double Crest=42.+46.*std::sin(5.*T)+24.*std::sin(11.*T)+14.*std::cos(23.*T)+6.*std::sin(73.*T);
        const double Height=W.Path[0].Z+(W.Path.Last().Z-W.Path[0].Z)*K+100.*(Crest*(.51+.49*K)
            -Depth*(134.+27.*std::cos(13.*T))+7.*std::sin(42.*T+Depth*8.));
        const double R=(Radius-Depth*260.)*100.;
        return FVector(Mid.X+R*Direction.X,Mid.Y+R*Direction.Y,Height);
    };
    for(int32 I=0;I<640;++I)
    {
        const double T=Turn*I/640.,T1=Turn*(I+1)/640.;
        for(int32 J=0;J<4;++J)
        {
            const double F=J*.25;
            const FVector A=SkyPoint(T,F),C=SkyPoint(T1,F),D=SkyPoint(T1,F+.25),E=SkyPoint(T,F+.25);
            const double Heath=.46+.17*std::sin(17.*T+F)+.14*std::cos(77.*T-3.*F)+.15*Ridge.FRand();
            W.Batch.Quad(A,C,D,E,Mix(Paint(0x294940),Paint(0x546854),Heath));
            if(J==0 || J==2){
                for(int32 K=0;K<5;++K){
                    const FVector Foot=A+(C-A)*(.2*K);
                    const FVector Other=A+(C-A)*(.2*K+.22);
                    W.Batch.Tri(Foot-Up*125.,Other-Up*125.,(Foot+Other)*.5+Up*(290.+980.*Ridge.FRand()),
                       Mix(Paint(0x243d37),Paint(0x445d51),Ridge.FRand()));
                }
            }
            // Scattered light facades and dark roofs on the lower wooded slopes.
            const double Zone=FVector::DotProduct(Axis,Radial(T));
            if(J>0 && Zone<.23 && std::sin(21.*T+F)+std::sin(11.*T)>.47 && Ridge.FRand()<.65)
            {
                const FVector P=(A+C+D+E)*.25;
                const double Width=830.+800.*Ridge.FRand();
                const double H=650.+1100.*Ridge.FRand();
                W.Batch.Box(P,FVector(Width,940.,H*2.),Mix(Paint(0xa19176),Paint(0xe4e2d4),Ridge.FRand()),Radial(T+1.57));
                W.Batch.Box(P+Up*H,FVector(Width+115.,1010.,148.),Ridge.FRand()>.52?Paint(0x894e3a):Paint(0x41484b),Radial(T+1.57));
            }
        }
    }
}
