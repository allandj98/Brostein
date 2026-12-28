// Included inside DrivScenery after DrivArena.inl. Stations are measured
// uphill from Lybekkveien. The geometry is original, not projected imagery.
static void DrivRestaurant(FWorld& W,double S)
{
    FBatch& Mesh=W.Batch;
    const FVector Site=W.Centre(S)+W.Right(S)*4110.-Up*68.;
    const FArenaSpace R(Mesh,Site,Radial(.277*Turn));
    const FColor Timber=Paint(0x4a352a), Roof=Paint(0x3b4347), Fascia=Paint(0x886348);
    const FColor Cream=Paint(0xede4cd), Window=Paint(0x688193), Granite=Paint(0x817e77);
    R.Block(0.,0.,-3.24,48.,20.5,6.60,Granite);
    R.Block(0.,0.,.10,48.4,20.9,.20,Cream);
    R.Gable(0.,0.,.18,21.,7.8,6.14,10.4,Timber,Roof,Fascia);
    for (int32 End=-1; End<=1; End+=2)
    {
        // Both gables are visible between the bends.
        for (int32 I=-2; I<=2; ++I)
        {
            const double Y=I*2.82;
            R.Block(21.14*End,Y,4.58,.22,1.65,2.08,Cream);
            R.Block(21.29*End,Y,4.58,.12,1.45,1.88,Window);
            R.Block(21.38*End,Y,4.58,.08,.085,1.91,Cream);
            R.Block(21.38*End,Y,4.95,.08,1.47,.085,Cream);
        }
        R.Block(21.20*End,0.,6.22,.25,15.63,.17,Fascia);
        R.Block(21.17*End,0.,7.96,.26,1.52,1.66,Cream);
        R.Block(21.35*End,0.,7.96,.13,1.30,1.44,Window);
    }
    // Three projecting transverse gables and an open timber gallery.
    for (int32 I=-1; I<=1; ++I)
    {
        const FArenaSpace G(Mesh,R.P(I*15.2,0.,0.),R.Width);
        G.Gable(0.,0.,.20,8.6,I ? 4.1 : 5.3,6.39,I ? 9.75 : 11.15,Timber,Roof,Fascia);
        for (int32 K=-1; K<=1; ++K)
        {
            G.Block(8.68,1.84*K,4.69,.16,1.47,2.12,Cream);
            G.Block(8.78,1.84*K,4.69,.10,1.27,1.92,Window);
            G.Block(8.86,1.84*K,4.69,.06,.09,1.95,Cream);
            G.Block(8.86,1.84*K,5.08,.05,1.27,.085,Cream);
        }
        G.Block(8.73,0.,7.43,.18,1.15,1.4,Cream);
        G.Block(8.86,0.,7.43,.14,.99,1.23,Window);
    }
    for (int32 Side=-1; Side<=1; Side+=2)
    {
        R.Block(0.,Side*9.25,3.14,43.,2.65,.24,Fascia);
        R.Block(0.,Side*10.26,1.28,43.,.14,.12,Cream);
        for (int32 I=-9; I<=9; ++I)
        {
            const double X=I*2.32;
            R.Block(X,Side*10.26,1.59,.18,.19,3.,Timber);
            R.Block(X,Side*8.70,1.71,1.88,.12,2.11,Cream);
            R.Block(X,Side*8.80,1.71,1.68,.10,1.94,Window);
            R.Block(X,Side*8.87,1.71,.10,.08,1.94,Cream);
        }
    }
    for (int32 I=0; I<6; ++I)
        R.Block(-24.35-I*.39,0.,-.55-I*.16,.40,5.1,1.50,Granite);
}

static void DrivRailBridge(FWorld& W,double S)
{
    // Holmenkollbanen crosses above the road west of Frognerseteren.
    const FArenaSpace B(W.Batch,W.Centre(S),Radial(.26*Turn));
    const FColor Masonry=Paint(0x878982), Dark=Paint(0x3e4748), Girder=Paint(0x5a6665);
    const FColor Ballast=Paint(0x686055), Metal=Paint(0xb5b9af);
    B.Block(0.,0.,5.82,33.,9.34,.68,Girder);
    B.Block(0.,0.,6.18,33.,8.9,.22,Ballast);
    for (int32 I=-1; I<=1; I+=2)
    {
        const double Side=I;
        B.Block(Side*9.75,0.,1.,6.7,10.2,9.,Masonry);
        B.Block(Side*16.,0.,.90,7.,9.8,9.20,Paint(0x736e61));
        B.Block(Side*6.38,0.,5.20,.58,10.55,.53,Paint(0xadaea3));
        B.Block(0.,Side*4.63,5.74,33.,.2,1.10,Dark);
        B.Block(0.,Side*4.63,6.29,33.,.28,.11,Metal);
        B.Block(0.,Side*4.63,7.34,33.,.09,.09,Girder);
        B.Block(0.,Side*4.63,6.88,33.,.07,.07,Girder);
        for (int32 K=-20; K<=20; ++K)
            B.Block(.8*K,Side*4.63,6.80,.065,.075,1.10,Girder);
        for (int32 K=-1; K<=1; K+=2)
            B.Block(0.,Side*1.90+K*.7175,6.44,33.,.085,.17,Metal);
        for (int32 J=0; J<9; ++J)
            B.Block(Side*6.37,0.,.32+J*.55,.13,10.26,.048,Dark);
    }
}

static void DrivParkingSign(FWorld& W,double S,double Offset,bool bFinish)
{
    FBatch& Mesh=W.Batch;
    const FVector Base=W.Ground(S,Offset), X=W.ForwardAt(S), Y=W.Right(S);
    const FVector P=Base+Up*242.;
    const FColor Zinc=Paint(0x87928b),Red=Paint(0xce2e2a),White=Paint(0xedece4),Ink=Paint(0x20282d);
    Mesh.Pole(Base-Up*26.,P,4.,3.2,Zinc,7);
    Mesh.Pole(P+X*3.,P-X*3.,35.,35.,Red,32,true);
    Mesh.Pole(P-X*3.1,P-X*3.9,28.,28.,Paint(0x24549c),32,true);
    Mesh.Pole(P-X*5.+(Up-Y)*20.,P-X*5.-(Up-Y)*20.,3.5,3.5,Red,6,true);
    if (!bFinish) return;
    // The double-ended black arrow on the plate below the blue disc is
    // the timing reference, with a narrow gravel shoulder to the right.
    const FVector A=P-X*5.-Up*64.;
    Mesh.Box(A,FVector(2.,22.,52.),White,X);
    Mesh.Box(A-X*1.4,FVector(1.,2.3,34.),Ink,X);
    for (int32 I=-1; I<=1; I+=2)
    {
        const FVector B=A-X*2.1+Up*(14.*I);
        Mesh.Tri(B-Y*6.,B+Y*6.,B+Up*(9.*I),Ink);
    }
}

static void DrivBendMarkers(FWorld& W,double S,int32 TurnSide)
{
    const double Offset=-TurnSide*4.19;
    for (int32 I=-1; I<=1; ++I)
    {
        const double D=S+I*14.;
        if (!W.Frame.Fits(D,Offset,.60)) continue;
        const FVector Base=W.Ground(D,Offset), X=W.ForwardAt(D-5.);
        const FVector Across=FVector::CrossProduct(Up,X)*double(TurnSide);
        const FVector C=Base+Up*162.;
        W.Batch.Pole(Base-Up*25.,C,4.2,3.2,Paint(0xa5a9a7),6);
        W.Batch.Box(C,FVector(6.,74.,88.),Paint(0x191d1f),X);
        const FVector Centre=C-X*3.7;
        const FColor Yellow=Paint(0xf4ba29);
        for (int32 J=-1; J<=1; J+=2)
        {
            const FVector E=Centre+Up*(J*39.);
            W.Batch.Quad(Centre+Across*3.,Centre+Across*30.,E-Across*2.,E-Across*29.,Yellow);
        }
    }
}

static void DrivRockCut(FWorld& W,double Start,double End,double Side)
{
    // A broken, stratified cut with occasional ochre seams on both sides.
    const auto Edge=[&](double D,int32 J)
    {
        const double T=Ease((D-Start)/11.)*Ease((End-D)/12.);
        const double Jag=std::sin(D*2.31+J*2.2)+.7*std::sin(D*.68+Side);
        const double H=T*(2.72+.75*std::sin(.113*D+Side)+.21*Jag);
        const double X=4.35+.55*J+.11*Jag;
        return W.Ground(D,Side*X)+Up*(100.*(H*J/4.-.24));
    };
    for (double D=Start; D<End; D+=2.)
    {
        for (int32 J=0; J<4; ++J)
        {
            const FVector A=Edge(D,J), B=Edge(D+2.,J), C=Edge(D+2.,J+1), E=Edge(D,J+1);
            const FColor Slate=Paint(J==3 ? 0x666447 : (J==1 ? 0x897866 : 0x65625e),
                1.+.21*std::sin(1.47*D+J));
            W.Batch.Tri(A,B,C,Slate);
            W.Batch.Tri(A,C,E,Shade(Slate,.84));
        }
        W.Batch.Quad(Edge(D,4),Edge(D+2.,4),W.Ground(D+2.,Side*9.8)-Up*22.,
                     W.Ground(D,Side*9.8)-Up*22.,Paint(0x697047));
    }
}

static void AddRoadside(FWorld& W)
{
    const auto OnRoute=[&](double D){ return D>=W.Start && D<=W.Start+W.Length; };
    if (OnRoute(2340.)) DrivRestaurant(W,2340.-W.Start);
    if (OnRoute(4756.)) DrivRailBridge(W,4756.-W.Start);
    if (OnRoute(2212.)) DrivBendMarkers(W,2212.-W.Start,1);
    if (OnRoute(1374.)) DrivBendMarkers(W,1374.-W.Start,-1);
    if (OnRoute(792.)) DrivBendMarkers(W,792.-W.Start,1);
    if (OnRoute(4820.) && OnRoute(4932.))
    {
        DrivRockCut(W,4820.-W.Start,4902.-W.Start,-1.);
        DrivRockCut(W,4844.-W.Start,4932.-W.Start,1.);
        DrivParkingSign(W,4882.-W.Start,3.91,false);
        DrivParkingSign(W,4886.-W.Start,-3.91,false);
    }
    if (OnRoute(5558.))
    {
        DrivParkingSign(W,5558.-W.Start,4.40,true);
        const FColor Wire=Paint(0x393b39);
        FVector Previous=FVector::ZeroVector;
        bool bHasPrevious=false;
        for (int32 I=0; I<8; ++I)
        {
            const double D=5340.+36.*I-W.Start;
            if (D<0. || D>W.Length+2.) continue;
            const FVector Base=W.Ground(D,-4.91);
            const FVector Top=Base+Up*770.;
            W.Batch.Pole(Base-Up*26.,Top,14.,8.,Paint(0x6d5442),8);
            W.Batch.Pole(Top-Up*41.,Top+W.Right(D)*114.-Up*27.,3.6,3.6,Wire,6);
            W.Batch.Box(Top+W.Right(D)*110.-Up*27.,FVector(21.,44.,13.),Paint(0xc6c6bd),W.ForwardAt(D));
            if (bHasPrevious)
            {
                const auto Sag=[&](double T){return Previous+(Top-Previous)*T-Up*(37.+234.*T*(1.-T));};
                for (int32 K=0; K<8; ++K)
                    W.Batch.Pole(Sag(K/8.),Sag((K+1)/8.),1.3,1.3,Wire,4);
            }
            Previous=Top;
            bHasPrevious=true;
        }
    }
    // A low granite kerb and footway, interrupted at junctions.
    for (double S=0.; S+2.<=W.Length && S+W.Start<3460.; S+=2.)
    {
        const double D=S+W.Start;
        if ((D>1480. && D<1520.) || (D>2338. && D<2360.) || (D>3030. && D<3050.)) continue;
        const double Lift=11.;
        const FVector A=W.Ground(S,3.36), B=W.Ground(S+2.,3.36);
        const FVector C=W.Ground(S+2.,3.56), E=W.Ground(S,3.56);
        W.Batch.Quad(A,B,B+Up*Lift,A+Up*Lift,Paint(0x898b88));
        W.Batch.Quad(A+Up*Lift,B+Up*Lift,C+Up*Lift,E+Up*Lift,Paint(0xc3beb0));
        W.Batch.Quad(E+Up*Lift,C+Up*Lift,W.Ground(S+2.,5.65)+Up*Lift,
                     W.Ground(S,5.65)+Up*Lift,Paint(0x747475));
        W.Batch.Quad(W.Ground(S,5.65)+Up*Lift,W.Ground(S+2.,5.65)+Up*Lift,
                     W.Ground(S+2.,5.75),W.Ground(S,5.75),Paint(0x898b88));
    }
    for (double D=2160.; D<2260.; D+=2.)
    {
        if (!OnRoute(D)) continue;
        const double S=D-W.Start;
        for (int32 J=0; J<5; ++J)
        {
            const double Z=J*31.-13.;
            const double T=S+.72*(J%2);
            const FVector A=W.Ground(T,-5.15)+Up*Z,B=W.Ground(T+1.97,-5.15)+Up*Z;
            const FVector Back=W.Right(T)*-46.;
            const FColor Block=Paint(0x817e75,1.+.16*std::sin(T*2.31+J));
            W.Batch.Quad(A,B,B+Up*30.,A+Up*30.,Block);
            W.Batch.Quad(A+Up*30.,B+Up*30.,B+Up*30.+Back,A+Up*30.+Back,Shade(Block,1.12));
        }
    }
}
