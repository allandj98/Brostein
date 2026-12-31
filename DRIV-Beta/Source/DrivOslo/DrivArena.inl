// Included inside DrivScenery, after FWorld. Local measurements in metres.
// The chapel, normal hill and stadium lights are separate from the large hill.
struct FArenaSpace
{
    FBatch& Mesh;
    const FVector Origin, Run, Width;

    FArenaSpace(FBatch& InMesh,const FVector& Base,const FVector& Direction)
        : Mesh(InMesh), Origin(Base), Run(Direction), Width(FVector::CrossProduct(Up,Direction)) {}

    FVector P(double X,double Y,double Z) const
    {
        return Origin+(Run*X+Width*Y+Up*Z)*100.;
    }

    void Block(double X,double Y,double Z,double L,double W,double H,FColor C) const
    {
        Mesh.Box(P(X,Y,Z),FVector(L*100.,W*100.,H*100.),C,Run);
    }

    // Exposed bargeboards, eave beams and a timber ridge cap. The underface
    // is visible from the bicycle, especially on the lower porch roofs.
    void Gable(double X,double Y,double Base,double HalfLength,double HalfWidth,
               double Eave,double Peak,FColor Wall,FColor Slate,FColor Trim,int32 Panels=1) const
    {
        const double L=HalfLength+.52, W=HalfWidth+.52;
        Block(X,Y,(Base+Eave)*.5,2.*HalfLength,2.*HalfWidth,Eave-Base,Wall);
        Block(X,Y,Peak,.32+2.*L,.23,.21,Trim);
        for (int32 I=-1; I<=1; I+=2)
        {
            const double S=double(I);
            Mesh.Tri(P(X+S*HalfLength,Y-S*HalfWidth,Eave),P(X+S*HalfLength,Y+S*HalfWidth,Eave),
                     P(X+S*HalfLength,Y,Peak),Wall);
            const FVector A=P(X-S*L,Y,Peak), B=P(X+S*L,Y,Peak);
            const FVector C=P(X+S*L,Y+S*W,Eave-.16), D=P(X-S*L,Y+S*W,Eave-.16);
            // Subtle variations across full-width slate panels remain
            // visible on the descent without subpixel seam overlays.
            for (int32 K=0;K<Panels;++K)
            {
                const double T=double(K)/Panels,U=double(K+1)/Panels;
                const double Gain=Panels==1?1.:.97+.044*std::sin(K*2.34+S);
                Mesh.Quad(A+(B-A)*T,A+(B-A)*U,D+(C-D)*U,D+(C-D)*T,Shade(Slate,Gain));
            }
            const FVector Depth=Up*13.;
            Mesh.Quad(D-Depth,C-Depth,B-Depth,A-Depth,Shade(Wall,.7));
            Block(X,Y+S*W,Eave-.24,2.*L+.14,.19,.24,Trim);
            Mesh.Pole(A,D,14.,14.,Trim,4);
            Mesh.Pole(B,C,14.,14.,Trim,4);
        }
    }
};

static void AddDrivChapel(FWorld& World,double S)
{
    // Holmenkollen kapell, elevation 352.9 m at the nave. Retain the
    // uphill offset from the road on all three routes through the bend.
    const FVector Site(145280.,-8460.,World.Centre(S).Z+1590.);
    const FVector Axis=Radial(.773*Turn);
    FBatch& Mesh=World.Batch;
    const FArenaSpace C(Mesh,Site,Axis);
    const FColor Timber=Paint(0x392e29), Batten=Paint(0x594435), Moulding=Paint(0x291f1a);
    const FColor Slate=Paint(0x555e64), Sill=Paint(0x927556), Ashlar=Paint(0x958d81);
    const FColor Sky=Paint(0x90a4af), ShadeGlass=Paint(0x435865);
    const FColor Copper=Paint(0xb09357);

    // Exposed plinth at the road-facing corner is nearly four metres high.
    // Bond the courses around the corners. Only the split faces and their
    // chamfered top edges protrude from the continuous, darker grout core.
    C.Block(0.,0.,-6.,27.,18.1,12.,Paint(0x555451));
    C.Block(0.,0.,.03,27.45,18.55,.20,Paint(0xbeb5a4));
    for (int32 Face=0;Face<4;++Face)
    {
        const FArenaSpace Wall(Mesh,Site,Radial(Turn*(.773+.25*Face)));
        const double Depth=Face%2 ? 9.05 : 13.5;
        const double Span=Face%2 ? 13.5 : 9.05;
        double Top=-.07;
        for (int32 Row=0;Row<12;++Row)
        {
            const double Bottom=Top-.51-.092*std::cos(Row*2.17);
            const bool Return=(Face+Row)%2==0;
            double From=-Span-(Return?.085:0.);
            const double End=Span+(Return?.085:0.);
            for (int32 J=0;From<End;++J)
            {
                const double T=Face*31.+Row*9.71+J*1.93;
                double To=From+((J==0&&!Return)?.72:1.36+.40*std::sin(T));
                if (End-To<.63) To=End;
                const double Out=Depth+.079+.022*std::cos(T*3.48);
                const double Left=From+.014,Right=To-.014;
                const FVector A=Wall.P(Out,Left,Bottom+.012), B=Wall.P(Out,Right,Bottom+.012);
                const FVector D=Wall.P(Out,Left,Top-.055), E=Wall.P(Out,Right,Top-.055);
                const double Gain=.97+.12*std::sin(T*1.79)-.016*Row;
                FColor Granite=Mix(Ashlar,Paint(0x7e888a),.51+.41*std::sin(T*4.));
                Granite=Shade(Granite,Gain);
                Granite.A=8;
                Mesh.Quad(A,B,E,D,Granite);
                Mesh.Quad(D,E,Wall.P(Depth,Right,Top),Wall.P(Depth,Left,Top),Shade(Granite,1.13));
                From=To;
            }
            Top=Bottom;
        }
    }
    // The old five treads ended above the slope. Extend to the foot of
    // the terrace, with a landing, inset step faces and timber handrails.
    C.Block(14.38,0.,-2.415,1.80,5.40,5.,Ashlar);
    for (int32 I=0;I<24;++I)
    {
        const double X=15.44+.33*I, Z=.085-.16*(I+1);
        C.Block(X,0.,Z-2.5,.33,5.4,5.,Shade(Ashlar,.77));
        C.Block(X+.016,0.,Z-.037,.362,5.55,.074,Paint(0xb9b1a3));
    }
    for (double Y : {-2.53,2.53})
    {
        for (int32 I=0;I<=21;I+=3)
            C.Block(15.28+.33*I,Y,.55-.16*I,.12,.12,1.12,Moulding);
        Mesh.Pole(C.P(15.28,Y,1.09),C.P(22.21,Y,-2.27),8.,8.,Batten,4,true);
        Mesh.Pole(C.P(13.12,Y,1.09),C.P(15.28,Y,1.09),8.,8.,Batten,4);
    }
    C.Gable(0.,0.,.13,12.65,8.1,3.4,7.1,Timber,Slate,Moulding);
    C.Gable(.5,0.,3.35,10.75,5.30,8.2,14.65,Timber,Slate,Moulding,18);
    C.Gable(12.3,0.,.13,1.54,2.1,3.05,5.05,Timber,Slate,Batten);
    C.Block(13.88,0.,1.50,.16,2.4,2.8,Moulding);
    C.Block(13.98,0.,1.40,.10,2.1,2.55,Paint(0x68462e));
    C.Block(14.05,0.,1.40,.08,.08,2.55,Copper);
    C.Block(14.03,0.,2.87,.24,2.93,.20,Sill);
    for (double Side : {-1.,1.})
    {
        C.Block(14.01,Side*1.30,1.44,.22,.18,2.66,Batten);
        C.Block(14.07,Side*.51,1.42,.07,.72,1.96,Paint(0x513323));
        C.Block(14.12,Side*.24,1.40,.09,.09,.42,Copper);
        // Two glazed entrance bays under the lower gables.
        const double Bay=Side*5.4;
        C.Block(13.11,Bay,2.02,.17,3.01,1.70,Moulding);
        C.Block(13.22,Bay,1.16,.22,3.33,.18,Sill);
        for (int32 Pane=-1;Pane<=1;++Pane)
            C.Block(13.22,Bay+.91*Pane,2.10,.08,.76,1.42,Pane?ShadeGlass:Paint(0x738691));
        C.Block(13.29,Bay,2.36,.13,2.86,.09,Batten);
        C.Block(13.18,Bay,3.10,.29,4.88,.18,Batten);
        C.Block(13.18,Bay,3.81,.18,.19,1.24,Batten);
        for (double Edge : {-1.,1.})
            C.Block(13.12,Bay+Edge*2.18,1.58,.20,.25,2.94,Batten);
    }
    // The two secondary gables across the nave give the roof its cruciform silhouette.
    const FArenaSpace Transept(Mesh,C.P(-6.70,0.,0.),C.Width);
    Transept.Gable(0.,0.,3.15,7.5,3.93,8.05,12.81,Timber,Slate,Moulding);
    for (int32 I=-1; I<=1; I+=2)
    {
        const double Side=double(I);
        C.Gable(11.85,Side*5.4,.13,1.20,2.53,3.15,4.84,Timber,Slate,Batten);
        C.Block(0.,Side*8.15,2.94,25.2,.19,.20,Batten);
        C.Block(0.,Side*8.15,1.45,25.2,.20,.17,Sill);
        C.Block(0.,Side*8.15,.35,25.2,.23,.21,Batten);
        for (double X : {-12.2,12.2})
        {
            Mesh.Pole(C.P(X,Side*8.36,.21),C.P(X,Side*8.36,2.76),9.,9.,Sill,6);
            Mesh.Pole(C.P(X,Side*8.36,2.76),C.P(X,Side*8.65,3.12),9.,9.,Sill,6);
        }
        for (int32 J=0; J<12; ++J)
        {
            const double X=-11.38+2.03*J;
            C.Block(X-.88,Side*8.16,1.79,.18,.22,3.35,Moulding);
            C.Block(X,Side*8.16,2.21,1.54,.13,1.13,J%3==0?ShadeGlass:Paint(0x657784));
            C.Block(X,Side*8.26,2.21,.085,.10,1.2,Batten);
            C.Block(X,Side*8.255,2.48,1.54,.072,.07,Batten);
            // Paired timber braces below the window sill.
            Mesh.Pole(C.P(X-.74,Side*8.15,.50),C.P(X,Side*8.15,1.37),7.,7.,Batten,4);
            Mesh.Pole(C.P(X+.74,Side*8.15,.50),C.P(X,Side*8.15,1.37),7.,7.,Batten,4);
        }
        for (int32 J=0; J<6; ++J)
        {
            const double X=-.36+2.05*J;
            C.Block(X,Side*5.37,6.97,1.52,.12,1.46,ShadeGlass);
            C.Block(X,Side*5.47,6.97,.10,.12,1.48,Batten);
        }
        // Tall mullioned windows climb into the triangular end walls.
        const double Face=.5+Side*10.75;
        for (int32 J=-3; J<=3; ++J)
        {
            const double Y=J*1.09, H=6.14-1.01*std::abs(Y);
            C.Block(Face+Side*.06,Y,6.55+H*.5,.12,.91,H,J%2==0?Sky:Paint(0x8499a5));
            C.Block(Face+Side*.16,Y,6.55+H*.5,.10,.064,H,Batten);
            const double Height=4.31-.90*std::abs(Y);
            Transept.Block(Side*7.56,Y,6.35+Height*.5,.12,.90,Height,ShadeGlass);
        }
        C.Block(Face+Side*.17,0.,7.93,.15,8.5,.22,Moulding);
        C.Block(Face+Side*.17,0.,9.48,.15,7.43,.17,Moulding);
        C.Block(Face+Side*.17,0.,10.80,.15,5.11,.13,Moulding);
        C.Block(Face+Side*.5,0.,15.28,.15,.13,1.52,Moulding);
        C.Block(Face+Side*.5,0.,15.58,.15,.97,.12,Moulding);
    }
    // The eastern end faces the bend. The entrance steps are on the
    // opposite, western side. The narrow steeple sits on N5574644293.
    for(int32 J=-5;J<=5;++J)
    {
        const double Y=J*1.19;
        C.Block(-12.73,Y,2.1,.14,1.03,1.68,Shade(ShadeGlass,1.22+.22*std::sin(J*2.)));
        C.Block(-12.82,Y,2.48,.085,1.11,.097,Batten);
        C.Block(-12.81,Y,2.1,.11,.063,1.7,Timber);
    }
    C.Block(-12.92,0.,1.21,.28,14.52,.21,Batten);
    C.Block(-12.91,0.,3.04,.25,14.55,.19,Moulding);
    C.Block(-10.49,0.,8.87,.26,7.94,.24,Timber);
    // Belfry with dark louvers, a flared four-sided spire and a brass finial.
    const double Tower=-6.70;
    C.Block(Tower,0.,13.64,4.62,4.62,6.34,Timber);
    C.Block(Tower,0.,16.62,4.99,4.99,.31,Batten);
    C.Block(Tower,0.,14.71,4.80,4.80,.18,Sill);
    for (int32 I=0; I<4; ++I)
    {
        const FVector D=Radial(Turn*(.773+.25*I));
        const FArenaSpace Wall(Mesh,C.P(Tower,0.,0.),D);
        for (int32 J=-1; J<=1; ++J)
            Wall.Block(2.34,J*1.28,15.67,.10,.85,1.46,ShadeGlass);
        for (int32 J=0; J<4; ++J)
            Wall.Block(2.43,0.,15.16+J*.33,.17,3.68,.094,Moulding);
        const auto Corner=[&](double Radius,double Side,double H)
        {
            return Wall.P(Radius,Radius*Side,H);
        };
        const FVector A=Corner(3.11,-1.,16.72), B=Corner(3.11,1.,16.72);
        const FVector E=Corner(2.26,-1.,18.22), F=Corner(2.26,1.,18.22);
        const FVector Tip=Wall.P(0.,0.,31.76);
        Mesh.Quad(A,B,F,E,Slate);
        Mesh.Tri(E,F,Tip,Slate);
        Mesh.Pole(A,E,9.,8.,Moulding,4);
        Mesh.Pole(E,Tip,8.,5.,Moulding,4);
        Mesh.Tri(B,A,Wall.P(0.,0.,16.72),Moulding);
    }
    Mesh.Pole(C.P(Tower,0.,31.65),C.P(Tower,0.,33.0),9.,3.,Copper,6,true);
}

static void AddDrivNormalHill(FWorld& World,double S)
{
    // From the upper road the back of the start house and the first portion
    // of the steel inrun are visible. The hill falls away to the southeast.
    FBatch& Mesh=World.Batch;
    const FArenaSpace H(Mesh,FVector(159430.,440.,World.Centre(S).Z+35.),Radial(.2922*Turn));
    const FColor Zinc=Paint(0xb8c4c7), Steel=Paint(0x697981), Dark=Paint(0x32434b);
    const FColor Glass=Paint(0x4e7585), White=Paint(0xe2e8e4), Red=Paint(0xc54f38);
    const FColor Concrete=Paint(0x94958e);
    H.Block(-1.65,0.,4.5,4.5,5.4,23.,Concrete);
    H.Block(-4.0,0.,7.8,.36,3.9,16.4,Dark);
    H.Block(-4.2,0.,1.31,.18,2.28,2.62,Glass);
    for (int32 I=0; I<6; ++I)
        H.Block(-4.24,0.,3.0+2.47*I,.24,4.07,.13,Zinc);
    H.Block(0.,0.,16.05,9.3,10.65,.72,Dark);
    H.Block(0.,0.,16.49,9.68,10.98,.23,Zinc);
    H.Block(-1.2,0.,18.22,6.01,9.01,3.24,Glass);
    H.Block(-1.0,0.,19.96,8.35,10.5,.41,Dark);
    H.Block(-.95,0.,20.24,8.67,10.77,.17,Zinc);
    H.Block(-4.27,0.,17.12,.20,9.02,.81,Steel);
    for (int32 J=-4; J<=4; ++J)
        H.Block(-1.2,J*1.105,18.21,6.20,.105,3.25,Zinc);
    for (int32 I=-1; I<=1; I+=2)
    {
        const double Side=double(I);
        for (int32 J=0; J<5; ++J)
            H.Block(-4.15+1.46*J,Side*4.55,18.21,.13,.17,3.24,Zinc);
        Mesh.Pole(H.P(-2.6,Side*2.25,4.6),H.P(3.61,Side*4.55,15.81),42.,28.,Steel,6);
        Mesh.Pole(H.P(-1.2,Side*2.65,2.7),H.P(15.,Side*2.8,8.6),34.,29.,Zinc,6);
        H.Block(0.,Side*5.40,17.51,9.55,.09,.10,Zinc);
        for (int32 J=-3; J<=3; ++J)
            H.Block(J*1.54,Side*5.40,17.01,.09,.09,1.,Zinc);
    }
    // W169995337 follows the slope down to W81176917. Only a
    // short stone start tower projects above the ground at this end.
    H.Block(-.43,0.,7.31,6.61,7.64,16.79,Paint(0x827e74));
    for(int32 J=0;J<12;++J)
    {
        H.Block(-3.79,.0,9.7+J*.51,.18,7.72,.053,Dark);
        for(double Side:{-1.,1.})
        {
            H.Block(-.52,Side*3.86,9.7+J*.51,6.37,.105,.057,Dark);
            H.Block(-3.81,Side*(2.45+.51*(J%2)),9.92+J*.51,.113,.047,.46,Dark);
        }
    }
    // Curved transition into the takeoff, twin inset tracks and fixed rails.
    const auto Deck=[&](double T,double Y,double Lift)
    {
        return H.P(3.8+89.7*T,Y,16.58-59.*T+12.5*T*T*T+Lift);
    };
    constexpr int32 Segments=18;
    for (int32 I=0; I<Segments; ++I)
    {
        const double T=double(I)/Segments, U=double(I+1)/Segments;
        Mesh.Quad(Deck(T,-3.,0.),Deck(U,-3.,0.),Deck(U,3.,0.),Deck(T,3.,0.),Dark);
        Mesh.Quad(Deck(T,-3.,-1.5),Deck(T,3.,-1.5),Deck(U,3.,-1.5),Deck(U,-3.,-1.5),Steel);
        for (int32 J=-1; J<=1; J+=2)
        {
            const double Side=double(J);
            const double A=Side>0. ? U : T, B=Side>0. ? T : U;
            Mesh.Quad(Deck(A,3.*Side,-1.5),Deck(B,3.*Side,-1.5),
                      Deck(B,3.*Side,1.2),Deck(A,3.*Side,1.2),Zinc);
            Mesh.Pole(Deck(T,3.04*Side,1.2),Deck(U,3.04*Side,1.2),10.,10.,White,4);
            Mesh.Pole(Deck(T,3.04*Side,-1.41),Deck(U,3.04*Side,1.12),8.,8.,Steel,4);
            Mesh.Pole(Deck(T,.38*Side,.09),Deck(U,.38*Side,.09),10.,10.,White,4);
            if (I%4==2)
                Mesh.Pole(Deck(T,2.65*Side,-17.),Deck(T,2.65*Side,-1.36),46.,37.,Steel,6);
        }
    }
    // Alternating red and white wind sleeve at the top platform.
    Mesh.Pole(H.P(-2.,-3.,20.1),H.P(-2.,-3.,24.86),6.,4.,Zinc,5,true);
    const auto Sleeve=[&](int32 I) { return H.P(-2.+.59*I,-3.+.27*I,24.58-.062*I*I); };
    for (int32 I=0; I<5; ++I)
        Mesh.Pole(Sleeve(I),Sleeve(I+1),36.-4.*I,32.-4.*I,I%2?White:Red,8);
}

static void AddArena(FWorld& World)
{
    const double ChapelS=3024.-World.Start, HillS=3154.-World.Start;
    if (ChapelS>=0. && ChapelS<=World.Length) AddDrivChapel(World,ChapelS);
    if (HillS>=0. && HillS<=World.Length) AddDrivNormalHill(World,HillS);

    // Three of the normal-hill lights N5574644248..50, starting at
    // the lower one. The housings extend 1.2 m above the mast axis.
    if(HillS<0. || HillS>World.Length)return;
    const FColor Steel=Paint(0x737f82), Case=Paint(0x34444d), Reflector=Paint(0xe5e3d5);
    const FVector Sites[]={
        FVector(153020.,11733.,-4865.),FVector(154791.,6877.,-2465.),FVector(156286.,2804.,-660.)};
    for (int32 I=0; I<3; ++I)
    {
        constexpr double Height=28.8;
        const FVector Base=Sites[I]+Up*World.Centre(HillS).Z;
        const FArenaSpace M(World.Batch,Base,Radial(.041*Turn));
        World.Batch.Pole(M.P(0.,0.,-6.25),M.P(0.,0.,Height),44.,14.,Steel,8,true);
        M.Block(0.,0.,-.36,1.83,1.83,1.81,Paint(0x8b887d));
        for(int32 J=0;J<2;++J)
        {
            const double Z=Height-3.6-11.*J;
            M.Block(0.,0.,Z,1.86,2.25,.21,Case);
            for(double Sign:{-1.,1.})
            {
                M.Block(Sign*.84,0.,Z+.61,.067,2.22,.084,Steel);
                for(double End:{-1.,1.})M.Block(Sign*.84,End*1.1,Z+.35,.069,.069,.84,Steel);
            }
        }
        M.Block(0.,0.,Height,.53,4.2,2.35,Case);
        for (int32 J=-1; J<=1; J+=2)
        {
            World.Batch.Pole(M.P(0.,0.,Height-3.),M.P(0.,1.82*J,Height-1.05),8.,8.,Steel,4);
            for (int32 K=-1; K<=1; ++K)
                M.Block(.32,K*1.32,Height+J*.535,.20,1.13,.87,Reflector);
        }
    }
}
