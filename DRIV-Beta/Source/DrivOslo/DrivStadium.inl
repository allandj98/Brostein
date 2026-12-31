// Shared Oslo world, all distances in metres. Source references in Landmarks.md.
// Footprint axis from OSM W173145217. Takeoff lip is the origin. The two
// running tracks and landing/rake sections use the 2022 FIS HS134 certificate.
// A continuous colour gradient across each precast slab gives the sheltered
// edge a contact shadow without any extra coplanar faces or shadow casters.
static void KollenSlab(FBatch& Mesh,const FVector& P0,const FVector& P1,
                       const FVector& P2,const FVector& P3,FColor Front,FColor Back)
{
    const int32 Base=Mesh.Colors.Num();
    Mesh.Quad(P0,P1,P2,P3,Front);
    if(Mesh.Colors.Num()==Base+4){
        Mesh.Colors[Base+2]=Back;
        Mesh.Colors[Base+3]=Back;
    }
}

static void DrivStands(const FArenaSpace& A)
{
    FBatch& B=A.Mesh;
    const FColor Steel=Paint(0x465257), Pale=Paint(0xadafa7), Wall=Paint(0x73777a);
    const FColor Seat=Paint(0x96968a), Matte=Paint(0x747875), Iron=Paint(0x29373e);
    // K at x=103.7 and U at x about 170. A grass run-out climbs back out
    // of the original Besserudtjernet bowl. Smooth Hermite profiles avoid
    // angular breaks in the railings at the four survey control points.
    const auto Level=[](double X)
    {
        const auto Curve=[](double T,double L,double H,double M,double N){
            return L+(H-L)*T*T*(3.-2.*T)+T*(1.-T)*(M*(1.-T)-N*T);
        };
        if(X<=103.7)return Curve(X/103.7,-3.,-59.1,-14.,-67.83);
        if(X<=170.)return Curve((X-103.7)/66.3,-59.1,-81.4,-43.37,0.);
        return Curve((X-170.)/89.,-81.4,-50.,0.,25.);
    };
    const auto Half=[](double X){return 4.3+8.3*Clamp01(X/103.7)+1.1*Ease((X-103.7)/66.3);};
    const auto Radius=[](double X){return 17.+32.*Ease((X-20.)/98.)-34.*Ease((X-164.)/88.);};
    const auto Deck=[&](double X,double Side,double T){
        const double Run=Radius(X)*T;
        return A.P(-X,Side*(Half(X)+.68+Run),Level(X)+.78+Run*.59);
    };
    constexpr int32 Bays=48;
    for(int32 I=0;I<Bays;++I)
    {
        const double X=255.*I/Bays,Y=255.*(I+1)/Bays;
        // The synthetic landing mat is laid in long parallel panels. Darken
        // the edge against the protective rail and alternate the grain.
        constexpr double Strips[]={-1.,-.91,-.55,-.185,.185,.55,.91,1.};
        for(int32 J=0;J<7;++J)
        {
            const double S0=Strips[J],S1=Strips[J+1];
            const FColor Mat=Paint(J%2?0x688350:0x627e4d,.974+.029*std::cos(.55*I));
            KollenSlab(B,A.P(-Y,S0*Half(Y),Level(Y)),A.P(-X,S0*Half(X),Level(X)),
                       A.P(-X,S1*Half(X),Level(X)),A.P(-Y,S1*Half(Y),Level(Y)),
                       Shade(Mat,J==0?.51:.96),Shade(Mat,J==6?.51:1.03));
        }
        for(double Sign:{-1.,1.})
        {
            const double L=Sign>0.?X:Y,R=Sign>0.?Y:X;
            const FVector U=A.P(-L,Sign*Half(L),Level(L)),V=A.P(-R,Sign*Half(R),Level(R));
            B.Quad(U,V,V-Up*1360.,U-Up*1360.,Wall);
            B.Pole(U,V,15.,15.,Pale,5);
            B.Pole(U,U+Up*112.,6.,6.,Steel,4);
            B.Pole(U+Up*112.,V+Up*112.,7.,7.,Steel,4);
            if(I<7 || I>43)continue;
            constexpr int32 Rows=32;
            const bool Aisle=I%6==3;
            const double Warm=.5+.5*std::sin(I*2.47+Sign);
            const FColor Aggregate=Mix(Seat,Paint(0x858d8c),Warm);
            for(int32 Row=0;Row<Rows;++Row)
            {
                const double T=double(Row)/Rows,K=double(Row+1)/Rows;
                const FVector P=Deck(L,Sign,T),Q=Deck(R,Sign,T);
                const FVector NextP=Deck(L,Sign,K),NextQ=Deck(R,Sign,K);
                const FVector DropP=Up*(NextP.Z-P.Z),DropQ=Up*(NextQ.Z-Q.Z);
                const double Patina=.975+.052*std::sin(I*7.7+Row*1.37)+.024*std::cos(Row*2.56);
                const FColor Tread=Shade(Aisle?Pale:Aggregate,Patina);
                const FColor Rise=Shade(Aisle?Seat:Matte,Patina);
                if(Aisle)
                {
                    // Two stair steps between neighbouring spectator tiers.
                    // Close the exposed cheeks where the half steps meet a row.
                    const FVector M=(P+NextP)*.5,N=(Q+NextQ)*.5;
                    const FVector H=DropP*.5,G=DropQ*.5;
                    KollenSlab(B,Q,P,M-H,N-G,Tread,Shade(Tread,.64));
                    KollenSlab(B,N-G,M-H,M,N,Shade(Rise,.63),Rise);
                    KollenSlab(B,N,M,NextP-H,NextQ-G,Tread,Shade(Tread,.64));
                    KollenSlab(B,NextQ-G,NextP-H,NextP,NextQ,Shade(Rise,.64),Rise);
                    B.Quad(M-H,NextP-DropP,NextP-H,M,Wall);
                    B.Quad(NextQ-DropQ,N-G,N,NextQ-G,Wall);
                }
                else
                {
                    KollenSlab(B,Q,P,NextP-DropP,NextQ-DropQ,Shade(Tread,1.05),Shade(Tread,.59));
                    KollenSlab(B,NextQ-DropQ,NextP-DropP,NextP,NextQ,Shade(Rise,.57),Rise);
                }
            }
            const FVector WallL=Deck(L,Sign,1.),WallR=Deck(R,Sign,1.);
            // Seen from the road, the back of the stands is the primary
            // elevation. Fold the outer fascia into a soffit, then step
            // the wall back behind the braced perimeter columns.
            const FVector In=A.Width*(-Sign);
            auto Rear=[&](double T,double Depth,double Height){
                return WallL+(WallR-WallL)*T+In*(Depth*100.)+Up*(Height*100.);
            };
            auto Course=[&](double Depth,double Lo,double Hi,FColor C){
                B.Quad(Rear(1.,Depth,Lo),Rear(0.,Depth,Lo),
                       Rear(0.,Depth,Hi),Rear(1.,Depth,Hi),C);
            };
            const FColor Truss=Paint(0x8b9493),Shadow=Paint(0x434b4c);
            Course(0.,-3.16,.03,Shade(Truss,.926+.072*std::cos(2.37*I)));
            Course(-.053,-.26,.03,Pale);
            Course(-.053,-3.22,-3.03,Steel);
            Course(5.11,-48.,-3.08,Shade(Wall,.86+.054*std::sin(I*.86)));
            Course(5.06,-9.36,-5.38,I%3?Shadow:Paint(0x4b626d));
            Course(5.01,-9.62,-9.34,Pale);
            Course(5.01,-5.40,-5.11,Steel);
            B.Quad(Rear(0.,0.,-3.15),Rear(1.,0.,-3.15),
                   Rear(1.,5.13,-3.15),Rear(0.,5.13,-3.15),Shadow);
            B.Pole(Rear(.04,.77,-3.12),Rear(.04,2.11,-43.),39.,44.,Wall,7);
            B.Pole(Rear(.04,.77,-3.12),Rear(.04,5.1,-3.12),34.,34.,Steel,5);
            B.Pole(Rear(.04,1.23,-13.57),Rear(.94,.77,-3.11),22.,18.,Truss,6);
            B.Pole(Rear(0.,-.081,-3.11),Rear(.50,-.081,-.15),9.,9.,Pale,4);
            B.Pole(Rear(.50,-.081,-.15),Rear(1.,-.081,-3.11),9.,9.,Pale,4);
            B.Pole(Rear(0.,-.081,-.15),Rear(0.,-.081,-3.13),8.,8.,Steel,4);
            if(I==7 || I==43)
            {
                const double T=(I==7)==(Sign>0.)?0.:1.;
                const double D=I==7?X:Y;
                for(int32 K=0;K<Rows;K+=2)
                {
                    const FVector EndP=Deck(D,Sign,double(K)/Rows);
                    const FVector EndQ=Deck(D,Sign,double(K+2)/Rows);
                    const FVector Below=Up*4600.;
                    B.Quad(EndP,EndQ,EndQ-Below,EndP-Below,Wall);
                    B.Quad(EndQ,EndP,EndP-Below,EndQ-Below,Wall);
                    B.Pole(EndP,EndQ,19.,19.,Pale,5);
                    if(K%8==0)B.Pole(EndP,EndP-Below,28.,28.,Steel,5);
                }
                B.Pole(Rear(T,.12,.11),Rear(T,.12,-45.),39.,48.,Steel,6);
            }
            B.Pole(WallL,WallR,19.,19.,Pale,5);
            B.Pole(WallL,WallL+Up*109.,7.,7.,Steel,4);
            B.Pole(WallL+Up*109.,WallR+Up*109.,9.,9.,Steel,4);
            const FVector CentrePost=(WallL+WallR)*.5;
            B.Pole(CentrePost,CentrePost+Up*109.,4.5,4.5,Iron,3);
            B.Pole(WallL+Up*58.,WallR+Up*58.,4.,4.,Steel,3);
            if(Aisle)
            {
                const FVector Toe=(Deck(L,Sign,0.)+Deck(R,Sign,0.))*.5;
                for(int J=0;J<12;++J)
                {
                    const FVector Foot=Toe+(CentrePost-Toe)*(J/12.);
                    B.Pole(Foot-Up*13.,Foot+Up*103.,5.4,4.6,Iron,4);
                }
                B.Pole(Toe+Up*103.,CentrePost+Up*103.,7.,7.,Steel,4);
                B.Pole(Toe+Up*55.,CentrePost+Up*55.,4.,4.,Iron,4);
            }
        }
    }
}

// The lattice supports and the wide perforated wind screens are continuous
// around the approach. The lattice narrows at the free end, not at its foot.
static void Try50Overrun(const FArenaSpace& A)
{
    FBatch& B=A.Mesh;
    const FColor Zinc=Paint(0xa9b1b2),Rail=Paint(0xdbdfd9),Dark=Paint(0x39454c);
    const FColor Glass=Paint(0x354e5a),Rib=Paint(0x889498),ShadeSteel=Paint(0x596469);
    const auto Profile=[](double S){
        constexpr double Alpha=11.*Turn/360.,Gamma=36.*Turn/360.,R=108.8;
        const double Arc=FMath::Clamp((S-6.6)/R,0.,Gamma-Alpha),Angle=Alpha+Arc;
        const double T=FMath::Min(S,6.6),Beyond=FMath::Max(0.,S-6.6-R*Arc);
        const double X=T*std::cos(Alpha)+R*(std::sin(Angle)-std::sin(Alpha))+Beyond*std::cos(Gamma);
        const double Z=T*std::sin(Alpha)+R*(std::cos(Alpha)-std::cos(Angle))+Beyond*std::sin(Gamma);
        return FVector(X,0.,Z);
    };
    auto P=[&](double S,double Y,double Z){
        const FVector Point=Profile(S);
        return A.P(Point.X,Y,Point.Z+Z);
    };
    auto Width=[](double S){return 5.25+9.8*Ease((82.-S)/69.);};
    auto Depth=[](double S){return 3.45+3.8*Ease((91.-S)/65.);};
    auto Crown=[](double S){return 4.4+1.4*Ease((81.-S)/60.);};
    constexpr int32 Count=36;
    for(int32 I=0;I<Count;++I)
    {
        const double L=104.*I/Count,H=104.*(I+1)/Count;
        // Folded zinc lap seams follow the changing width of the inrun.
        // A narrow shadow by the high wind screens gives the canopy depth.
        const FColor Tray=Shade(Rib,.956+.031*std::cos(I*2.16));
        B.Quad(P(L,-1.4,0.),P(H,-1.4,0.),P(H,1.4,0.),P(L,1.4,0.),Tray);
        for(double Sign:{-1.,1.})
        {
            const double S0=Sign<0.?H:L,S1=Sign<0.?L:H;
            const auto Sheet=[&](double S,double F){
                return P(S,Sign*(1.4+F*(Width(S)-1.4)),0.);
            };
            KollenSlab(B,Sheet(S0,0.),Sheet(S1,0.),Sheet(S1,.57),Sheet(S0,.57),
                       Shade(Tray,.80),Shade(Tray,1.05));
            KollenSlab(B,Sheet(S0,.57),Sheet(S1,.57),Sheet(S1,.87),Sheet(S0,.87),
                       Shade(Tray,.92),Tray);
            KollenSlab(B,Sheet(S0,.87),Sheet(S1,.87),Sheet(S1,1.),Sheet(S0,1.),
                       Shade(Tray,.97),Shade(Tray,.45));
        }
        B.Quad(P(L,-1.385,.048),P(H,-1.385,.048),P(H,1.385,.048),P(L,1.385,.048),Dark);
        B.Quad(P(L,-2.75,-Depth(L)),P(L,2.75,-Depth(L)),P(H,2.75,-Depth(H)),P(H,-2.75,-Depth(H)),ShadeSteel);
        for(double Side:{-1.,1.})
        {
            const double A0=Side*Width(L),A1=Side*Width(H);
            const FVector V=P(L,A0,-.58),W=P(H,A1,-.58);
            const FVector Foot=P(L,A0*.76,-Depth(L)),Next=P(H,A1*.76,-Depth(H));
            const FVector Tip=P(L,A0,Crown(L)),Far=P(H,A1,Crown(H));
            B.Pole(V,W,19.,19.,Rail,5);
            B.Pole(Foot,Next,28.,28.,Dark,6);
            B.Pole(Foot,W,16.,16.,Rib,5);
            B.Pole(Foot,V,15.,15.,Zinc,4);
            if(I%2==0)B.Pole(Foot,P(L,-A0*.76,-Depth(L)),16.,16.,Dark,5);
            B.Pole(Tip,Far,14.,14.,Rail,5);
            const FVector Out=A.Width*(Side*16.);
            B.Pole(V+Out,Tip+Out,10.,11.,Rib,5);
            B.Pole(I%2?V+Out:Tip+Out,I%2?Far+Out:W+Out,11.,11.,Zinc,5);
            // Folded screen with narrow shadow reveals. Avoid subpixel wires
            // on the broad faces. Both sides remain visible on descent.
            const FVector R=V+(W-V)*.98,Corner=Tip+(Far-Tip)*.98;
            const FColor Screen=Shade(Zinc,.77+.062*std::sin(I*.74)+.048*Side);
            const FColor Lining=Mix(Screen,Dark,.41);
            KollenSlab(B,V,R,Corner,Tip,Lining,Shade(Screen,1.14));
            KollenSlab(B,R,V,Tip,Corner,Lining,Shade(Screen,1.14));
            // Galvanized mid rail and the dark lower skirt of the screen.
            B.Pole(V+(Tip-V)*.45,W+(Far-W)*.45,8.2,8.2,ShadeSteel,3);
            B.Pole(V+Up*79.,W+Up*79.,12.,12.,Dark,3);
            B.Pole(P(L,Side*.48,.12),P(H,Side*.48,.12),8.,8.,Rail,4);
        }
    }
    // Isolated table on the concrete pedestal, single paired V-shaped root,
    // 50 m cantilever, service stairs and cabin lift below the inrun.
    for(double Sign:{-1.,1.})
    {
        const FVector Root=A.P(36.,Sign*4.8,-20.);
        B.Pole(Root,P(55.,Sign*4.2,-5.4),218.,152.,Dark,6);
        B.Pole(Root,P(18.,Sign*7.3,-6.4),216.,127.,ShadeSteel,6);
        B.Pole(A.P(6.,Sign*6.,-21.),P(7.,Sign*6.,-6.35),88.,76.,Rib,7);
        B.Pole(P(39.,Sign*1.34,-6.5),P(107.,Sign*1.34,-4.4),28.,21.,Dark,6);
        for(int32 I=0;I<12;++I)
            B.Pole(P(44.+5.*I,Sign*1.32,-6.65+.19*I),
                   P(44.+5.*I,Sign*1.32,-3.15),9.,8.,Zinc,4);
    }
    for(int32 I=0;I<40;++I)
    {
        const FVector Step=Profile(77.8+.45*I);
        A.Block(Step.X,2.32,Step.Z+.15,.39,1.32,.29,ShadeSteel);
    }
    const FVector End=Profile(104.);
    const double X=End.X,H=End.Z+4.35;
    A.Block(X+1.4,0.,H-3.37,9.65,10.41,5.98,Glass);
    A.Block(X+1.4,0.,H-.22,10.24,10.96,.60,Rail);
    A.Block(X+1.4,0.,H-5.97,9.92,10.62,.59,ShadeSteel);
    for(double Sign:{-1.,1.})
    {
        B.Pole(P(102.,Sign*3.84,-3.58),A.P(X+6.25,Sign*4.73,H-.98),28.,21.,Dark,6);
        A.Block(X+1.4,Sign*5.29,H+.94,10.01,.12,.12,Zinc);
        for(int32 I=0;I<=6;++I)A.Block(X-3.33+1.59*I,Sign*5.24,H-2.55,.16,.19,6.94,Zinc);
        A.Block(X+1.4+Sign*4.88,0.,H+.94,.12,10.52,.12,Zinc);
        for(int32 I=-3;I<=3;++I)A.Block(X+1.4+Sign*4.88,I*1.62,H-2.55,.21,.14,6.94,Zinc);
    }
    // Tapered horizontal expression of the cantilever carries to its tip.
    for(double Sign:{-1.,1.})
    {
        const FVector Front=A.P(X+6.31,Sign*5.3,H-5.72),Tip=A.P(107.,Sign*5.3,H+.07);
        const FVector Rear=A.P(X-3.48,Sign*5.3,H+.07);
        B.Quad(Rear,Front,Tip,Rear+Up*32.,Rib);
        B.Quad(Rear+Up*32.,Tip,Front,Rear,Rib);
        B.Pole(Front,Tip,17.,10.,Rib,6);
        B.Pole(Rear,Tip,18.,10.,Rail,6);
    }
    A.Block(99.2,0.,H,15.6,10.66,.36,Rail);
    A.Block(106.85,0.,H-.36,.23,10.61,.55,Dark);
}

static void Try50Masts(const FArenaSpace& A)
{
    // OSM nodes 5574644241-46 include elevations and lighting heights.
    constexpr double Towers[][4]={
        {1254.74,-419.39,354.,43.},{1341.93,-368.73,357.,38.},
        {1214.58,-366.80,328.,43.},{1149.01,-273.83,327.,36.},
        {1267.26,-207.30,326.,36.},{1315.63,-308.59,323.,43.}};
    const FColor Dark=Paint(0x303a41),Tubing=Paint(0x778184),Lens=Paint(0xbec6c1);
    for(const auto& M:Towers)
    {
        const FVector Base(M[0]*100.,M[1]*100.,A.Origin.Z+100.*(M[2]-374.5));
        const FArenaSpace Mast(A.Mesh,Base,FDrivRoadFrame::Flat(A.P(-145.,0.,0.)-Base));
        const double H=M[3];
        A.Mesh.Pole(Mast.P(0.,0.,-20.),Mast.P(0.,0.,H-.6),78.,30.,Tubing,10);
        Mast.Block(0.,0.,H-2.28,1.23,5.21,4.63,Dark);
        for(double Sign:{-1.,1.})
        {
            A.Mesh.Pole(Mast.P(0.,0.,H-8.),Mast.P(0.,2.4*Sign,H-4.36),10.,10.,Tubing,5);
            Mast.Block(-.29,2.7*Sign,H-2.42,.22,.18,5.59,Tubing);
        }
        Mast.Block(-.48,0.,H-4.72,2.5,5.66,.15,Tubing);
        for(int32 J=-2;J<=2;++J)
            for(int32 K=-2;K<=2;++K)
            {
                Mast.Block(.65,1.01*J,H-2.29+.90*K,.16,.9,.77,Tubing);
                Mast.Block(.76,1.01*J,H-2.29+.90*K,.14,.70,.58,Shade(Lens,(K+J)%3?.94:.76));
            }
    }
}

#include "Try50Crossings.inl"
