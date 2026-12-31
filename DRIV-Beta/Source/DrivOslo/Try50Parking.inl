// Kollen service court. Measurements below are along the shared uphill
// centreline and across the road, in metres (+ right). Each vertex samples
// the same triangulated terrain as the route, including the route datum.
// OSM contributors (ODbL) W165349401, W165340929, W165284394, W802705079,
// W802705080, W165259288, W165284400, W163257912, W102854098, W801865977.
// NVDB PV13070 S114/S115, Kartverket DTM. Stalls and vehicles are illustrative.
static void Try50Parking(FWorld& W)
{
    if(W.Length<5500. || W.Start>2550. || !W.Batch.Fits(29000))return;
    FBatch& B=W.Batch;
    const FColor Gravel=Paint(0x9f9588),Tar=Paint(0x686969),Concrete=Paint(0xb7b5ac);
    const FColor Line=Paint(0xd4d3c9), Iron=Paint(0x4d5152),Edge=Paint(0x827d72);
    const auto At=[&](double D,double Y,double H=0.)->FVector{
        return W.Ground(D-W.Start,Y)+Up*H;
    };
    // Vertex tones share edges: no overlaid coplanar decals or animated noise.
    const auto Gradient=[&](const FVector& A,const FVector& Q,const FVector& R,const FVector& T,
                            FColor C0,FColor C1,FColor C2,FColor C3){
        if(!B.Fits(2))return;
        const FVector N=FVector::CrossProduct(R-A,T-Q).GetSafeNormal();
        if(N.IsNearlyZero())return;
        const int32 Index=B.Vertex(A,N,C0);
        B.Vertex(Q,N,C1); B.Vertex(R,N,C2); B.Vertex(T,N,C3);
        B.Face(Index,Index+1,Index+2); B.Face(Index,Index+2,Index+3);
    };
    // Loft station sections across the surveyed lot, alternating longitudinal
    // and transverse sampling for the arrival roads. H is a small cm bias.
    struct FCourtSection { double D,Lo,Hi; };
    const auto Surface=[&](const auto& Sections,FColor Tint,double H,bool Cross=false,int32 Finish=0){
        for(int32 I=1;I<int32(sizeof(Sections)/sizeof(Sections[0]));++I){
            const FCourtSection& A=Sections[I-1];
            const FCourtSection& Z=Sections[I];
            const int32 Density=Finish==1?3:(Finish==2?2:1);
            const int32 Rows=Density*FMath::Max(1,int32(std::ceil((Z.D-A.D)*.5)));
            const int32 Cols=Density*FMath::Max(1,int32(std::ceil(FMath::Max(Z.Hi-Z.Lo,A.Hi-A.Lo)/2.35)));
            const auto Point=[&](int32 Row,int32 Col){
                const double U=double(Row)/Rows,V=double(Col)/Cols;
                const double D=A.D+(Z.D-A.D)*U;
                const double Y=(A.Lo+(A.Hi-A.Lo)*V)*(1.-U)+(Z.Lo+(Z.Hi-Z.Lo)*V)*U;
                return Cross?At(Y,-D,H):At(D,Y,H);
            };
            for(int32 J=0;J<Rows;++J){
                FVector Left=Point(J,0), Right=Point(J+1,0);
                for(int32 K=1;K<=Cols;++K){
                    const FVector L=Point(J,K),R=Point(J+1,K);
                    // Two scales of weathering, dust at the throat, and a
                    // darker tyre path either side of the entrance centre.
                    const auto Tonal=[&](const FVector& Pnt,int32 CIndex){
                        const double X=Pnt.X*.01,Y=Pnt.Y*.01;
                        const double Broad=GroundPatch(X*.34,Y*.34),Fine=GroundPatch(X*2.6,Y*2.6);
                        const double EdgeDist=FMath::Min(CIndex,Cols-CIndex)/double(Cols);
                        const double Wear=Finish==1?.105*(1.-Ease(std::abs(EdgeDist-.36)/.125)):0.;
                        const double Dust=Finish==1?.24*(1.-Ease(EdgeDist/.19)):0.;
                        const double Gain=.905+.131*Broad+.061*Fine-Wear;
                        return Shade(Mix(Tint,Gravel,Dust),Gain);
                    };
                    Gradient(Left,Right,R,L,Tonal(Left,K-1),Tonal(Right,K-1),Tonal(R,K),Tonal(L,K));
                    Left=L;Right=R;
                }
            }
        }
    };
    // Asphalt entrance through the dropped footway, sweeping to the left
    // of the arena. Gravel apron widens at the fork below the seating bowl.
    const FCourtSection Yard[]={
        {2662,-17.,-14.},{2664,-19.,-12.},{2670,-24.,-11.8},{2676,-32.,-11.9},
        {2680,-44.,-12.},{2686,-55.,-12.},{2690,-57.,-12.},{2698,-43.8,-12.},
        {2708,-34.,-12.},{2718,-26.7,-12.},{2726,-27.3,-12.7},{2738,-25.6,-13.2},
        {2750,-24.8,-13.6},{2754,-20.8,-14.8},{2764,-25.7,-18.3},
        {2774,-31.,-23.},{2784,-39.,-31.},{2794,-49.,-42.},{2798,-58.,-50.}};
    Surface(Yard,Gravel,2.4);
    const FCourtSection Gate[]={
        {5.53,2660.9,2671.},{7.8,2662.1,2670.},{10.4,2662.9,2670.6},
        {13.3,2663.9,2673.9},{16.,2665.7,2678.7},{19.,2668.,2686.},
        {21.,2672.,2689.4},{24.,2676.5,2691.4},{26.9,2679.3,2688.5}};
    Surface(Gate,Tar,4.8,true,1);
    // Coarse pale aggregate collects against the outer edge of the asphalt.
    // Local seed keeps every other roadside object in its original position.
    FRandomStream Chips(466737);
    for(int32 I=0;I<330;++I){
        const double U=Chips.FRand(),V=Chips.FRand();
        const int32 J=I%5;
        const FCourtSection& A=Gate[J];
        const FCourtSection& Q=Gate[J+1];
        const double Y=A.D+(Q.D-A.D)*U;
        const double Side=I%2?A.Lo+(Q.Lo-A.Lo)*U:A.Hi+(Q.Hi-A.Hi)*U;
        const double D=Side+(I%2?1.:-1.)*(.04+V*V*.65);
        const FVector P=At(D,-Y,5.8),X=W.ForwardAt(D-W.Start)*(1.8+3.9*Chips.FRand());
        const FVector R=FVector::CrossProduct(Up,X)*(.28+.73*Chips.FRand());
        B.Tri(P-X,P+X*.79-R,P+R,Shade(Gravel,.54+.56*Chips.FRand()));
    }
    const FCourtSection Service[]={
        {2684,-26.6,-20.3},{2688,-27.2,-20.9},{2698,-27.3,-21.1},
        {2720,-24.4,-18.2},{2736,-20.8,-14.6},{2746,-19.8,-13.6},
        {2752,-20.4,-14.2},{2754,-20.7,-14.5},{2764,-25.2,-19.},
        {2776,-31.5,-24.5},{2784,-38.5,-30.7},{2794,-50.8,-41.8},
        {2798,-60.2,-50.1},{2804,-79.5,-69.4}};
    Surface(Service,Tar,5.1);
    const FCourtSection Spur[]={
        {25.,2684.5,2691.5},{32.,2680.2,2687.6},{38.,2675.5,2683.7},
        {44.,2668.6,2676.6},{48.,2664.6,2671.4},{56.,2652.4,2660.3},
        {70.,2638.2,2645.7},{86.,2626.,2634.},{96.,2618.,2625.7},
        {106.,2606.,2614.},{118.,2594.,2602.}};
    Surface(Spur,Shade(Gravel,.91),4.,true);
    const FCourtSection Depot[]={
        {26.,2693.8,2700.7},{44.,2684.7,2690.4},{70.,2668.7,2675.3},
        {106.,2647.,2653.2},{124.,2642.6,2648.8}};
    Surface(Depot,Shade(Gravel,.94),4.1,true);
    const FCourtSection GravelLot[]={{2590,-122.,-120.},{2600,-126.4,-108.2},
                                    {2608,-122.,-103.3},{2614,-109.,-108.}};
    Surface(GravelLot,Gravel,2.7);
    const FCourtSection Footpath[]={{6.,2768.8,2771.3},{11.1,2770.6,2773.3},
        {13.2,2772.,2776.},{19.,2781.8,2786.1},{24.5,2786.5,2789.6},
        {32.,2792.4,2795.5},{40.4,2796.6,2799.6},{47.,2796.1,2798.8}};
    Surface(Footpath,Paint(0xb2a28a),3.6,true);
    const FCourtSection North[]={{5.54,2847.6,2856.},{8.,2848.8,2855.4},
        {21.,2849.,2855.4},{31.3,2850.8,2857.},{43.,2854.3,2860.9},{54.,2860.1,2867.}};
    Surface(North,Tar,4.5,true);
    // The private car park uphill of the existing right turn at 2574 m,
    // and the two small asphalt courts beyond the northern underpass.
    const FCourtSection South[]={{2572,18.1,25.},{2576,18.4,25.6},{2580,19.,25.8},
        {2588,19.1,42.},{2590,18.9,46.},{2594,25.,54.7},{2598,30.8,56.7},
        {2602,38.5,51.},{2604,47.9,48.3}};
    Surface(South,Shade(Tar,1.08),3.);
    // Chapel circulation. W81147225 feeds three short cross aisles
    // (W803102361-366). Leave the gaps between their wheel stops clear.
    const FCourtSection Chapel[]={{2926,-13.,-9.4},{2930,-18.,-9.4},{2934,-20.2,-9.4},
        {2938,-35.8,-9.4},
        {2950,-36.6,-9.},{2964,-30.5,-8.7},{2984,-22.6,-8.2},{2988,-21.3,-8.1},{2990,-8.8,-8.}};
    Surface(Chapel,Shade(Tar,1.13),3.);
    const FCourtSection Rear[]={{2928,-46.1,-41.5},{2932,-45.9,-41.3},{2938,-45.4,-40.8},
        {2944,-43.5,-38.7},{2948,-42.7,-37.9},{2964,-35.9,-31.1},
        {2984,-27.8,-23.},{2992,-24.9,-20.1},{2998,-22.6,-17.9}};
    Surface(Rear,Shade(Tar,1.03),3.6);
    const FCourtSection Link[]={{11.,2925.4,2933.5},{17.,2924.,2935.4},
        {24.,2927.,2934.6},{34.,2927.,2934.4},{40.,2926.,2934.4},{44.,2927.,2934.3}};
    Surface(Link,Shade(Tar,1.06),3.4,true);
    for(double D:{2946.,2964.,2984.}){
        const double Outer=D<2950.?41.2:(D<2970.?34.:26.);
        const FCourtSection Aisle[]={{9.5,D-.3,D+4.2},{17.,D-1.2,D+3.1},
            {Outer-5.,D-2.2,D+2.3},{Outer,D-2.4,D+2.4}};
        Surface(Aisle,Shade(Tar,1.05),4.6,true);
    }
    const FCourtSection Walk[]={{2934.,-12.7,-11.4},{2936.,-9.8,-6.8},
        {2938.,-7.7,-5.6},{2940.,-6.5,-4.35},{2946.,-5.75,-4.1},{2948.,-9.3,-5.4}};
    Surface(Walk,Paint(0x939187),4.);
    // Wheel-cut drainage sill and grating across the broad entry at Kollen.
    for(int32 I=0;I<7;++I){
        const double D=2662.56+I*1.09;
        const FVector Heading=W.ForwardAt(D-W.Start);
        B.Box(At(D,-6.12,5.1),FVector(108.5,19.,1.8),Iron,Heading);
        for(int32 J=-4;J<=4;++J)
            B.Box(At(D+J*.112,-6.12,6.15),FVector(4.,15.,1.2),Paint(0x2c3133),Heading);
    }
    const FCourtSection East[]={{2934,8.7,14.},{2938,8.7,15.8},{2946,8.9,26.1},
                                {2952,8.9,21.3},{2958,9.,17.5}};
    Surface(East,Shade(Tar,1.12),3.);
    // Raised granite lips at the edge of the marked area. Follow each
    // change of level with both the exposed face and the pale cap.
    const auto Lip=[&](double D,double Y,double E,double T,double Height,double Breadth){
        const int32 Steps=FMath::Max(1,int32(std::ceil(std::hypot(E-D,T-Y)/2.)));
        const FVector Back=FVector::CrossProduct(Up,FDrivRoadFrame::Flat(At(E,T)-At(D,Y)))*Breadth;
        FVector Anchor=At(D,Y,Height);
        for(int32 I=1;I<=Steps;++I){
            const double U=double(I)/Steps;
            const FVector P=At(D+(E-D)*U,Y+(T-Y)*U,Height);
            const FVector Down=Up*(Height+27.);
            const double Gain=.926+.137*GroundPatch(P.X*.017,P.Y*.017);
            const FColor Cap=Shade(Concrete,Gain),Stone=Shade(Edge,Gain);
            const FColor Lower=Shade(Stone,.53),Joint=Shade(Stone,.66);
            const FVector Break=Anchor+(P-Anchor)*.986;
            B.Quad(Anchor,Break,Break+Back,Anchor+Back,Cap);
            B.Quad(Break,P,P+Back,Break+Back,Joint);
            Gradient(Anchor-Down,Break-Down,Break,Anchor,Lower,Lower,Stone,Stone);
            B.Quad(Break-Down,P-Down,P,Break,Joint);
            Gradient(Break+Back-Down,Anchor+Back-Down,Anchor+Back,Break+Back,Lower,Lower,Cap,Cap);
            B.Quad(P+Back-Down,Break+Back-Down,Break+Back,P+Back,Joint);
            B.Quad(P-Down,P+Back-Down,P+Back,P,Edge);
            B.Quad(Anchor+Back-Down,Anchor-Down,Anchor,Anchor+Back,Edge);
            Anchor=P;
        }
    };
    Lip(2676.,-12.,2718.,-12.,15.,19.);
    Lip(2718.,-12.,2750.,-13.6,15.,19.);
    Lip(2662.,-17.2,2664.,-19.,18.,22.);
    Lip(2664.,-19.,2676.,-32.,18.,22.);
    Lip(2690.,-57.,2698.,-43.8,58.,29.);
    Lip(2698.,-43.8,2708.,-34.,58.,29.);
    Lip(2708.,-34.,2718.,-26.7,65.,29.);
    Lip(2718.,-26.7,2726.,-27.3,83.,33.);
    Lip(2726.,-27.3,2738.,-25.6,89.,33.);
    Lip(2738.,-25.6,2750.,-24.8,89.,33.);
    Lip(2754.,-20.9,2766.,-25.6,62.,25.);
    Lip(2766.,-25.6,2774.,-31.,62.,25.);
    Lip(2774.,-31.,2784.,-38.7,62.,25.);
    Lip(2938.,-9.4,2946.8,-9.2,14.,21.);
    Lip(2949.5,-9.1,2964.,-8.7,14.,21.);
    Lip(2964.,-8.7,2988.,-8.1,14.,21.);
    Lip(2988.,-8.1,2988.,-21.1,14.,21.);
    const auto Rail=[&](double D,double Y,double E,double T,double H){
        const int32 Steps=FMath::Max(1,int32(std::ceil(std::hypot(E-D,T-Y)/2.45)));
        FVector P=At(D,Y,H);
        for(int32 I=0;I<=Steps;++I){
            const double U=double(I)/Steps;
            const FVector Q=At(D+(E-D)*U,Y+(T-Y)*U,H);
            B.Pole(Q-Up*26.,Q+Up*103.,4.,4.,Iron,6);
            if(I>0){
                for(double V:{49.,100.})B.Pole(P+Up*V,Q+Up*V,2.8,2.8,Iron,5);
                for(int32 J=1;J<=6;++J){
                    const FVector R=P+(Q-P)*(double(J)/7.);
                    B.Pole(R-Up*4.,R+Up*97.,1.45,1.45,Iron,4);
                }
            }
            P=Q;
        }
    };
    Rail(2698.,-43.7,2708.,-33.9,58.);
    Rail(2708.,-33.9,2718.,-26.6,64.);
    Rail(2718.,-26.6,2726.,-27.2,83.);
    Rail(2754.,-20.8,2766.,-25.5,62.);
    Rail(2766.,-25.5,2774.,-30.9,62.);
    Rail(2774.,-30.9,2784.,-38.6,62.);
    // Tapered hatchback shells, with inset window sills, rims and side pillars.
    // Heading is across a stall, aligned with the grade under both axles.
    const auto Car=[&](double D,double Y,double Sign,uint32 Rgb,double Size){
        // Small baked contact patch. Vertex colour fades into the asphalt
        // outside the rocker panels. Sample the sloped surface under every
        // wheel rather than projecting a flat rectangle through a bank.
        const FColor Bed=Y>0.?Shade(Tar,1.08):(D<2800.?Paint(0x84817c):Shade(Tar,1.13));
        const auto Shadow=[&](double X,double V,double L,double Width,double H){
            constexpr int32 Segments=16;
            const auto FloorPoint=[&](double DX,double DV){
                return At(D-Sign*(V+DV)*Size,Y+Sign*(X+DX)*Size,H);
            };
            const int32 Hub=B.Vertex(FloorPoint(0.,0.),Up,Paint(0x24262a));
            for(int32 I=0;I<Segments;++I){
                const double A=Turn*I/Segments;
                const double U=std::cos(A),T=std::sin(A);
                const double Ex=L*std::copysign(std::sqrt(std::abs(U)),U);
                const double Ey=Width*std::copysign(std::sqrt(std::abs(T)),T);
                B.Vertex(FloorPoint(Ex*.77,Ey*.76),Up,Paint(0x34383d));
                B.Vertex(FloorPoint(Ex,Ey),Up,Bed);
            }
            for(int32 I=0;I<Segments;++I){
                const int32 J=Hub+1+I*2,K=Hub+1+((I+1)%Segments)*2;
                B.Face(Hub,J,K); B.Face(J,J+1,K+1); B.Face(J,K+1,K);
            }
        };
        Shadow(0.,0.,2.29,1.05,4.95);
        for(double V:{-.85,.85})for(double X:{-1.31,1.28})Shadow(X,V,.34,.19,5.5);
        const FVector Base=At(D,Y,2.35);
        const FVector Run=(At(D,Y+Sign*1.42)-At(D,Y-Sign*1.42)).GetSafeNormal();
        const FVector Across=(At(D-Sign*.87,Y)-At(D+Sign*.87,Y)).GetSafeNormal();
        const FVector Sky=FVector::CrossProduct(Run,Across).GetSafeNormal();
        const auto P=[&](double X,double V,double Z){return Base+(Run*X+Across*V+Sky*Z)*(100.*Size);};
        const FColor Body=Paint(Rgb),Glass=Paint(0x344353),Tyre=Paint(0x242529);
        const FColor Alloy=Paint(0xb8bec2),Rubber=Paint(0x252832),Chrome=Paint(0xb8c3c9);
        // Sky and ridge reflection are colour bands inside the window
        // polygon; the glazing stays at the original aperture and angle.
        const auto Pane=[&](const FVector& A,const FVector& Q,const FVector& R,const FVector& T){
            const FVector L=A+(T-A)*.43,M=Q+(R-Q)*.27;
            const FColor Horizon=Paint(0x233443),Zenith=Paint(0x859fae);
            Gradient(A,Q,M,L,Shade(Glass,.72),Glass,Horizon,Shade(Horizon,.84));
            Gradient(L,M,R,T,Paint(0x465b6f),Paint(0x42566a),Zenith,Paint(0x667e96));
            B.Pole(A,T,2.8,2.8,Rubber,4);
            B.Pole(T,R,2.4,2.4,Rubber,4);
        };
        struct FSection { double Nose,Tail,W,Z; };
        const FSection Shape[]={{1.94,-1.99,.78,.23},{2.09,-2.03,.9,.46},
            {2.02,-2.01,.88,.78},{1.26,-1.94,.86,.89},{.50,-1.50,.73,1.43},{.32,-1.31,.69,1.49}};
        for(int32 I=1;I<6;++I){
            const FSection& A=Shape[I-1];
            const FSection& Q=Shape[I];
            const FColor Coat=I==4?Glass:Shade(Body,I==1?.59:1.);
            for(double S:{-1.,1.}){
                const double X=S>0.?A.Nose:A.Tail,Z=S>0.?Q.Nose:Q.Tail;
                const FVector LF=P(X,-S*A.W,A.Z),RF=P(X,S*A.W,A.Z);
                const FVector LT=P(Z,-S*Q.W,Q.Z),RT=P(Z,S*Q.W,Q.Z);
                const FVector Rear=P(S>0.?A.Tail:A.Nose,S*A.W,A.Z);
                const FVector RearTop=P(S>0.?Q.Tail:Q.Nose,S*Q.W,Q.Z);
                if(I==4){
                    Pane(LF,RF,RT,LT);
                    Pane(RF,Rear,RearTop,RT);
                }else{
                    const FColor Low=Shade(Coat,I==2?.68:.86),High=Mix(Coat,Chrome,I==3?.29:.09);
                    Gradient(LF,RF,RT,LT,Low,Low,High,High);
                    Gradient(RF,Rear,RearTop,RT,Low,Low,High,High);
                }
                if(I==4){
                    for(double V:{-.40,-1.45})B.Pole(P(V,.864*S,.86),P(V-.04,.733*S,1.44),4.,4.,Body,4);
                    B.Pole(P(.87,S*.82,.98),P(.87,S*1.02,1.02),5.,5.6,Body,5,true);
                    B.Pole(P(-.40,S*.874,.85),P(-.40,S*.91,.44),1.1,1.1,Shade(Body,.41),4);
                    for(double T:{-1.03,-.12})
                        B.Pole(P(T,S*.893,.75),P(T+.195,S*.893,.75),1.48,1.48,Alloy,5);
                    B.Pole(P(-1.31,S*.67,1.49),P(.31,S*.67,1.49),2.1,2.1,Iron,4);
                }
            }
        }
        B.Quad(P(-1.31,-.69,1.49),P(.32,-.69,1.49),P(.32,.69,1.49),P(-1.31,.69,1.49),Body);
        B.Quad(P(2.095,-.49,.48),P(2.095,.49,.48),P(2.052,.49,.73),P(2.052,-.49,.73),Tyre);
        for(double S:{-1.,1.}){
            B.Pole(P(-1.08,S*.893,.35),P(1.02,S*.893,.35),4.8,4.8,Tyre,4);
            B.Pole(P(-1.35,S*.878,.87),P(1.16,S*.878,.87),2.7,2.7,Iron,4);
            for(double X:{-1.31,1.28}){
                B.Pole(P(X,S*.73,.32),P(X,S*.926,.32),32.*Size,32.*Size,Tyre,16,true);
                B.Pole(P(X,S*.925,.32),P(X,S*.944,.32),21.*Size,20.*Size,Alloy,14,true);
                B.Pole(P(X,S*.944,.32),P(X,S*.95,.32),17.4*Size,17.4*Size,Iron,14,true);
                // Spokes and polished outer rim over the dark brake disc.
                const auto Rim=[&](double Radius,double Angle){
                    return P(X+Radius*std::cos(Angle),S*.958,.32+Radius*std::sin(Angle));
                };
                for(int32 I=0;I<6;++I){
                    const double Theta=Turn*I/6.;
                    B.Quad(Rim(.044,Theta+S*.39),Rim(.187,Theta+S*.105),
                           Rim(.187,Theta-S*.105),Rim(.044,Theta-S*.39),Alloy);
                }
                B.Pole(P(X,S*.95,.32),P(X,S*.965,.32),5.8*Size,5.8*Size,Chrome,7,true);
            }
            const double Inner=S>0.?.48:-.85,Outer=S>0.?.85:-.48;
            Gradient(P(2.089,Inner,.55),P(2.089,Outer,.55),P(2.041,Outer,.75),P(2.041,Inner,.75),
                     Iron,Alloy,Paint(0xece9dc),Paint(0xa3b4bf));
            B.Pole(P(2.059,S*.5,.724),P(2.059,S*.825,.724),1.78,1.78,Paint(0xe2e6df),4);
            B.Pole(P(-2.037,S*.56,.714),P(-2.037,S*.84,.714),2.2,2.2,Paint(0xea6e46),4);
            for(double Z:{.59,.649,.702})
                B.Pole(P(2.108-(Z-.48)*.168,S*.015,Z),P(2.108-(Z-.48)*.168,S*.466,Z),1.,1.,Iron,4);
            B.Quad(P(-2.044,Outer,.55),P(-2.044,Inner,.55),P(-2.02,Inner,.8),P(-2.02,Outer,.8),Paint(0x9a2a28));
            const double X=S>0.?2.111:-2.048;
            B.Quad(P(X,-S*.25,.42),P(X,S*.25,.42),P(X,S*.25,.54),P(X,-S*.25,.54),Line);
            B.Pole(P(X+S*.014,-S*.182,.48),P(X+S*.014,S*.182,.48),2.,2.,Iron,4);
        }
    };
    const auto Bays=[&](double D,double Y,int32 N,double Sign){
        for(int32 I=0;I<=N;++I){
            const double E=D+2.68*I;
            const double Lo=Y+(Sign<0.?-4.86:0.),Hi=Lo+4.86;
            for(int32 J=0;J<3;++J){
                const double V=Lo+(Hi-Lo)*J/3.;
                const FColor Chalk=Shade(Line,.84+.13*GroundPatch(E,V));
                const FColor Scuff=Shade(Chalk,.79+.12*GroundPatch(V,E));
                Gradient(At(E-.045,V,6.3),At(E+.045,V,6.3),At(E+.045,V+1.62,6.3),At(E-.045,V+1.62,6.3),
                         Chalk,Scuff,Chalk,Scuff);
            }
            if(I<N){
                const double Z=Y+.59*Sign;
                B.Box(At(E+1.34,Z,9.),FVector(152.,19.,15.),Shade(Concrete,.78+.115*GroundPatch(E,Z)),W.ForwardAt(E+1.34-W.Start));
                for(double Side:{-1.,1.}){
                    const double A=Z+Side*.075,Q=Z+Side*.24;
                    const FColor Dust=Paint(0x777672);
                    Gradient(At(E+1.34-Side*.76,A,5.6),At(E+1.34+Side*.76,A,5.6),
                             At(E+1.34+Side*.81,Q,5.6),At(E+1.34-Side*.81,Q,5.6),Iron,Iron,Dust,Dust);
                }
            }
        }
    };
    const FCourtSection BaysApron[]={{2685.6,-18.,-12.},{2713.6,-18.,-12.}};
    Surface(BaysApron,Paint(0x84817c),4.,false,2);
    Bays(2686.1,-12.36,10,-1.);
    Car(2690.12,-14.96,-1.,0x33414a,1.06);
    Car(2698.16,-14.96,1.,0xb4b9bd,.97);
    Car(2700.84,-14.96,1.,0x2a303b,1.04);
    Car(2711.56,-14.96,-1.,0x71413f,.95);
    Bays(2949.36,-10.2,5,-1.);
    Bays(2968.5,-10.,5,-1.);
    Car(2950.70,-12.8,1.,0x343d43,1.01);
    Car(2961.42,-12.8,-1.,0xb3aeaa,1.03);
    Bays(2584.,22.1,3,1.);
    Car(2588.02,24.7,-1.,0x454951,1.);
    // Information map N1710621391. An abstract trail diagram with a blue
    // header, pale map backing and dark steel frame.
    const FArenaSpace Panel(B,At(2664.,-20.1),W.ForwardAt(2664.-W.Start));
    for(double V:{-.83,.83})Panel.Block(V,0.,1.04,.095,.095,2.38,Iron);
    Panel.Block(0.,0.,1.49,1.79,.086,1.28,Iron);
    Panel.Block(0.,.047,1.49,1.64,.012,1.12,Paint(0xcdcfbf));
    Panel.Block(0.,.058,1.97,1.63,.018,.16,Paint(0x42647c));
    for(int32 J=0;J<8;++J){
        const double V=.25*std::sin(J*.83),T=.25*std::sin((J+1)*.83);
        B.Pole(Panel.P(-.74+.18*J,.065,1.39+V),Panel.P(-.56+.18*J,.065,1.39+T),1.6,1.6,Iron,4);
    }
    for(double D:{2661.1,2671.3,2847.5,2856.3}){
        const FVector P=At(D,-6.35);
        B.Pole(P-Up*9.,P+Up*88.,7.8,7.8,Iron,8,true);
        B.Pole(P+Up*66.,P+Up*78.,8.1,8.1,Line,8);
    }
}
