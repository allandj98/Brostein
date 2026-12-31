// Included inside DrivScenery after DrivArena.inl. Stations are measured
// uphill from Lybekkveien. The geometry is original, not projected imagery.
static void DrivRestaurant(FWorld& W,double S)
{
    FBatch& Mesh=W.Batch;
    const FVector Site=W.Centre(S)+W.Right(S)*4110.-Up*68.;
    const FArenaSpace R(Mesh,Site,Radial(.277*Turn));
    const FColor Timber=Paint(0x5d3829), Roof=Paint(0x373c41), Fascia=Paint(0x886348);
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
        // Exposed timber joints, mullions, inset ground-floor windows, porch
        // and brass lettering. Local +Y reads left to right on the west gable.
        const FColor Stain=Paint(0x603c2b), Eave=Paint(0x33231c), Brass=Paint(0xffda80);
        const FColor Lintel=Paint(0x81553b), Shaded=Paint(0x354957);
        const auto Place=[&](double X,double Y,double Z,double Width,double H,FColor C)
        {
            R.Block(X*End,Y,Z,.105,Width,H,C);
        };
        for (int32 Level=0; Level<29; ++Level)
        {
            const double Z=.29+Level*.201;
            Place(21.004,0.,Z,15.58,.047,Level%3==1?Stain:Eave);
        }
        for (int32 K=-2; K<=2; ++K)
        {
            const double Y=K*2.82;
            Place(21.18,Y,5.77,2.04,.17,Stain);
            Place(21.31,Y,3.51,1.94,.15,Lintel);
            for (int32 T=-1; T<=1; T+=2)
            {
                Place(21.29,Y+T*.98,4.60,.28,2.02,Stain);
                for (int32 J=0; J<6; ++J)
                    Place(21.36,Y+T*.98,3.80+.30*J,.27,.058,Lintel);
            }
            Place(21.15,Y,1.39,2.36,2.15,Cream);
            Place(21.25,Y,1.39,2.17,1.94,K==0?Stain:Shaded);
            Place(21.31,Y,2.09,2.13,.43,Window);
            Place(21.38,Y,1.85,2.18,.087,Cream);
            Place(21.39,Y,1.39,.091,1.98,K==0?Lintel:Cream);
            Place(21.39,Y,.36,2.48,.12,Fascia);
            if (K==0)
            {
                for (int32 T=-1; T<=1; T+=2)
                {
                    Place(21.32,Y+T*.53,1.30,.76,.76,Shaded);
                    Place(21.44,Y+T*.16,.94,.037,.25,Brass);
                }
            }
        }
        for (int32 I=-3; I<=3; ++I)
        {
            const double Y=2.82*I+1.41;
            if (I<3) Place(21.17,Y,3.22,.19,5.88,Lintel);
        }
        Place(21.42,0.,2.96,15.85,.89,Eave);
        Place(21.48,0.,2.54,15.91,.089,Fascia);
        Place(21.54,0.,3.39,15.86,.096,Lintel);
        R.Block(21.69*End,0.,2.50,1.17,15.91,.14,Roof);
        for (int32 K=-3; K<=3; ++K)
        {
            if (K==0) continue;
            Place(22.15,2.45*K,1.33,.16,2.29,Stain);
            Place(22.15,2.45*K,.45,.23,.41,Granite);
            Place(22.15,2.45*K,2.31,.32,.19,Fascia);
        }
        Place(21.42,0.,7.96,.078,1.50,Cream);
        Place(21.42,0.,8.21,1.44,.084,Cream);
        for (int32 J=-1; J<=1; J+=2)
        {
            const double Y=2.78*J;
            Place(21.11,Y,7.48,.16,2.43,Lintel);
            Place(21.09,5.60*J,6.73,.14,1.08,Fascia);
        }
        const char Sign[]="HOLMENKOLLEN";
        for (int32 L=0; L<12; ++L)
        {
            const auto Ink=[&](double X,double Y)
            {
                return R.P(21.56*End,-End*((L-5.5)*.627+(X-.5)*.411),2.743+.466*Y);
            };
            const auto Stroke=[&](double X,double Y,double U,double V)
            {
                const FVector A=Ink(X,Y), B=Ink(U,V);
                const FVector Pen=FVector::CrossProduct(R.Run,(B-A).GetSafeNormal())*3.34;
                Mesh.Quad(A-Pen,A+Pen,B+Pen,B-Pen,Brass);
            };
            Stroke(0.,0.,0.,1.);
            switch (Sign[L])
            {
                case 'H': Stroke(0.,.5,1.,.5); Stroke(1.,0.,1.,1.); break;
                case 'E': Stroke(0.,.5,.85,.5); Stroke(0.,1.,1.,1.); Stroke(0.,0.,1.,0.); break;
                case 'L': Stroke(0.,0.,1.,0.); break;
                case 'O': Stroke(0.,1.,1.,1.); Stroke(0.,0.,1.,0.); Stroke(1.,0.,1.,1.); break;
                case 'M': Stroke(0.,1.,.5,.46); Stroke(.5,.46,1.,1.); Stroke(1.,0.,1.,1.); break;
                case 'N': Stroke(0.,1.,1.,0.); Stroke(1.,0.,1.,1.); break;
                case 'K': Stroke(0.,.46,1.,1.); Stroke(.30,.61,1.,0.); break;
                default: break;
            }
        }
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
    const FColor Mortar=Paint(0x585952), Dark=Paint(0x3e4748), Girder=Paint(0x5a6665);
    const FColor Ballast=Paint(0x686055), Metal=Paint(0xb5b9af);
    // Independent seed keeps the rest of the route unchanged. Along x Up
    // points out of each wall. Recessed joints expose the solid backing.
    FRandomStream Granite(4756);
    const auto Courses=[&](FVector Centre,FVector Along,double Span,int32 Count)
    {
        const FVector Out=FVector::CrossProduct(Along,Up);
        const double Pitch=Span/Count;
        for (int32 Row=0; Row<12; ++Row)
        {
            const double Z=4.935-(12-Row)*.55;
            const bool Half=(Row%2)!=0;
            double Left=-Span*.5;
            for (int32 K=1; K<=Count+int32(Half); ++K)
            {
                const double Right=K==Count+int32(Half) ? Span*.5 :
                    (K-(Half?.5:0.))*Pitch-Span*.5+.34*(Granite.FRand()-.5);
                const FVector A=Centre+Along*(Left*100.+.8)+Up*(Z*100.+.8);
                const FVector D=A+Up*53.4;
                const FVector E=A+Along*((Right-Left)*100.-1.6);
                const FVector F=E+Up*53.4;
                const FVector Relief=Out*(4.+4.5*Granite.FRand());
                const FVector Edge=Along*(2.+2.*Granite.FRand());
                const FVector Lip=Up*(1.5+2.*Granite.FRand());
                const FVector P=A+Relief+Edge+Lip, Q=E+Relief-Edge+Lip;
                const FVector R=F+Relief-Edge-Lip, T=D+Relief+Edge-Lip;
                FColor Stone=Mix(Paint(0x757d82),Paint(0x998b79),Granite.FRand());
                Stone=Shade(Stone,(.91+.19*Granite.FRand())*(.78+.22*Ease((Z+1.25)/2.5)));
                Stone.A=8;
                W.Batch.Quad(P,Q,R,T,Stone);
                W.Batch.Quad(A,E,Q,P,Shade(Stone,.68));
                W.Batch.Quad(E,F,R,Q,Shade(Stone,.84));
                W.Batch.Quad(F,D,T,R,Shade(Stone,1.12));
                W.Batch.Quad(D,A,P,T,Shade(Stone,.84));
                Left=Right;
            }
        }
    };
    B.Block(0.,0.,5.82,33.,9.34,.68,Girder);
    B.Block(0.,0.,6.18,33.,8.9,.22,Ballast);
    // Cross beams and lower flanges stay above the original fascia clearance.
    for (int32 K=-2; K<=2; ++K)
    {
        B.Block(0.,K*1.84,5.38,12.4,.11,.24,Dark);
        B.Block(0.,K*1.84,5.245,12.4,.35,.065,Girder);
        B.Block(K*2.25,0.,5.455,.09,9.15,.08,Dark);
    }
    for (int32 I=-1; I<=1; I+=2)
    {
        const double Side=I;
        B.Block(Side*9.75,0.,1.,6.7,10.2,9.,Mortar);
        Courses(B.P(Side*6.4,0.,0.),B.Width*(-Side),10.2,7);
        for (int32 End=-1; End<=1; End+=2)
            Courses(B.P(Side*9.75,End*5.1,0.),B.Run*(-double(End)),6.7,4);
        B.Block(Side*16.,0.,.90,7.,9.8,9.20,Paint(0x736e61));
        // Dress the outer wing in the same bonded stone as the arch.
        for(int32 End=-1; End<=1; End+=2)
        {
            Courses(B.P(Side*16.28,End*4.91,0.),B.Run*(-double(End)),6.46,4);
            B.Block(Side*16.28,End*4.93,5.16,6.57,.28,.47,Paint(0x93938b));
            B.Block(Side*16.28,End*4.94,5.43,6.58,.45,.12,Paint(0xb3ae9e));
        }
        Courses(B.P(Side*19.51,0.,0.),B.Width*Side,9.8,6);
        for(int32 J=0;J<41;++J)
            B.Block(-16.+J*.8,Side*2.225,6.31,.215,2.52,.13,Paint(0x665c4d));
        B.Block(Side*6.38,0.,5.20,.58,10.55,.53,Paint(0xadaea3));
        B.Block(Side*9.85,Side*5.08,5.21,6.40,.34,.55,Paint(0x9b9d92));
        B.Block(Side*9.85,-Side*5.08,5.21,6.40,.34,.55,Paint(0x9b9d92));
        B.Block(0.,Side*4.63,5.74,33.,.2,1.10,Dark);
        B.Block(0.,Side*4.72,5.25,12.3,.32,.10,Girder);
        for (int32 K=-10; K<=10; ++K)
            B.Block(K*1.6,Side*4.77,5.78,.09,.15,.98,Girder);
        B.Block(0.,Side*4.63,6.29,33.,.28,.11,Metal);
        B.Block(0.,Side*4.63,7.34,33.,.09,.09,Girder);
        B.Block(0.,Side*4.63,6.88,33.,.07,.07,Girder);
        for (int32 K=-20; K<=20; ++K)
            B.Block(.8*K,Side*4.63,6.80,.065,.075,1.10,Girder);
        for (int32 K=-1; K<=1; K+=2)
            B.Block(0.,Side*2.225+K*.7175,6.44,33.,.085,.17,Metal);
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
        if (!W.Frame.Fits(D,Offset,.60) || FDrivJunctions::Blocks(W.Start+D,Offset,.60)) continue;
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
    // Widely spaced joints lean through five beds. Pinch the grid at a
    // joint to allow a narrow eroded cleft without adding triangles.
    constexpr int32 Levels=20;
    const int32 Count=FMath::RoundToInt32((End-Start)*2.);
    if (!W.Batch.Fits(Count*(2*Levels+2))) return;
    FRandomStream Granite(Side>0.?7861:1897);
    struct FColumn
    {
        FVector P[Levels+1];
        FColor Color[Levels+1];
        FVector2D UV[Levels+1];
    };
    FColumn Rows[3];
    int32 PreviousRow=0;
    int32 Joint=6;
    double Crack=.12, Lean=.31, TargetLean=.31;
    const double Datum=W.Centre(Start).Z;
    for (int32 I=0; I<=Count+1; ++I)
    {
        FColumn& Row=Rows[I%3];
        if (I<=Count)
        {
            if (I==Joint+3)
            {
                Joint=I+2+static_cast<int32>(Granite.FRand()*8.);
                if (Joint>Count-3) Joint=Count+5;
                Crack=.073+.12*Granite.FRand();
                TargetLean=.76*Granite.FRand()-.38;
            }
            Lean+=FMath::Clamp(TargetLean-Lean,-.14,.14);
            const int32 Delta=I-Joint;
            const double Pinch=Delta==-1?.225:(Delta==1?-.225:0.);
            const double Gap=Delta==0?1.:0.;
            const double S=Start+.5*I+Pinch;
            const double T=Ease((S-Start)/11.)*Ease((End-S)/12.);
            const double Drift=.09*std::sin(S*.54+Side)+.061*std::cos(S*1.36);
            const double H=T*(2.70+.71*std::sin(.113*S+Side)+.35*std::sin(.48*S)
                +.18*std::cos(.87*S+Side)+.15*(Granite.FRand()-.5));
            const double Block=.11*std::sin(.91*S+Side)+.052*std::cos(2.33*S);
            for (int32 J=0; J<=Levels; ++J)
            {
                constexpr double Bed[]={0.,.145,.72,.90};
                const double V=(J/4+Bed[J%4])*.2;
                const double U=V+V*(1.-V)*(3.6*Drift+.105*std::sin(6.4*V+.45*S));
                const double D=S+T*(Lean*U+.016*std::sin(13.*V+S));
                const double Fault=Gap*(.73+.26*std::sin(.71*S+4.7*V));
                const double Shelf=.5+.5*std::sin(.83*S+Side+J/4*2.43);
                constexpr double Lip[]={0.,-.016,-.174,-.154};
                const double X=4.61+FMath::Max(0.,FDrivRoadFrame::TryWidth(D+W.Start)-3.35)+2.18*U+Block+T*(Lip[J%4]*(.23+Shelf)
                    +.068*std::cos(S*1.17+V*8.4)+Fault*Crack);
                FVector& P=Row.P[J];
                P=W.Ground(D,Side*X)+Up*(100.*(H*U-.26));
                const double Oxide=.31+.33*std::sin(S*.82+Side+V*4.)+.25*std::cos(S*1.39-V*10.);
                FColor Slate=Mix(Paint(0x464e56),Paint(0x756352),Oxide);
                const double Moss=Ease((V-.70+.14*std::sin(.72*S+Side)+.09*Fault)/.26);
                Slate=Mix(Slate,Paint(0x556339),Moss);
                constexpr double Face[]={.67,.91,1.06,1.16};
                const double Band=.90+.17*std::sin(J/4*4.87+S*.44+Side);
                Slate=Shade(Slate,Band*(.72+.28*Ease(V*2.7))*(1.-.53*Fault)
                    *(1.+(.31+.69*Shelf)*(Face[J%4]-1.)));
                Slate.A=8;
                Row.Color[J]=Slate;
                const double L=1.12*(D-Start);
                const double Z=(P.Z-Datum)*.009+(X-4.45)*.7;
                Row.UV[J]=FVector2D(L+.14*Z,Z-.08*L);
            }
        }
        if (I==0) continue;
        const FColumn& Mid=Rows[(I-1)%3];
        const FColumn& Prev=I==1?Mid:Rows[(I-2)%3];
        const FColumn& Next=I>Count?Mid:Row;
        const int32 First=W.Batch.Points.Num();
        for (int32 J=0; J<=Levels; ++J)
        {
            const FVector Along=Next.P[J]-Prev.P[J];
            const FVector Rib=Mid.P[FMath::Min(J+1,Levels)]-Mid.P[FMath::Max(J-1,0)];
            const FVector Normal=FVector::CrossProduct(Along,Rib).GetSafeNormal()*Side;
            const int32 Index=W.Batch.Vertex(Mid.P[J],Normal,Mid.Color[J]);
            W.Batch.CutIndices.Add(Index);
            W.Batch.CutUV.Add(Mid.UV[J]);
        }
        if (I==1) { PreviousRow=First; continue; }
        for (int32 J=0; J<Levels; ++J)
        {
            const int32 A=PreviousRow+J, B=First+J;
            W.Batch.Face(A,Side>0.?B:B+1,Side>0.?B+1:B);
            W.Batch.Face(A,Side>0.?B+1:A+1,Side>0.?A+1:B+1);
        }
        PreviousRow=First;
        FColor Turf=Paint(0x58673c); Turf.A=8;
        const double D=Start+.5*(I-1);
        const FVector A=W.Ground(D-.5,Side*9.8)-Up*22.;
        const FVector B=W.Ground(D,Side*9.8)-Up*22.;
        if (Side>0.) W.Batch.Quad(Prev.P[Levels],Mid.P[Levels],B,A,Turf);
        else W.Batch.Quad(Mid.P[Levels],Prev.P[Levels],A,B,Turf);
    }
}

static void AddRoadside(FWorld& W)
{
    const auto OnRoute=[&](double D){ return D>=W.Start && D<=W.Start+W.Length; };
    if (OnRoute(2340.)) DrivRestaurant(W,2340.-W.Start);
    if (OnRoute(4742.)) DrivRailBridge(W,4742.-W.Start);
    if (OnRoute(2212.)) DrivBendMarkers(W,2212.-W.Start,1);
    if (OnRoute(1374.)) DrivBendMarkers(W,1374.-W.Start,-1);
    if (OnRoute(792.)) DrivBendMarkers(W,792.-W.Start,1);
    if (OnRoute(4820.) && OnRoute(4932.))
    {
        DrivRockCut(W,4820.-W.Start,4902.-W.Start,-1.);
        DrivRockCut(W,4844.-W.Start,4932.-W.Start,1.);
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
            DrivStreet::Add(W.StreetRoot,Top+W.Right(D)*110.-Up*34.,W.Right(D));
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
    // Lower both ends of the pavement at junctions. Keep the back edge at
    // exactly 11 cm by the houses where DrivAccess meets it at 5.65 m.
    const auto PavementHeight=[](double D)
    {
        double ToEnd=FMath::Min(D,3460.-D);
        ToEnd=FMath::Min(ToEnd,FDrivJunctions::Clearance(D,1.));
        ToEnd=FMath::Min(ToEnd,std::abs(D-2575.)-3.);
        return 1.6+9.4*Ease(ToEnd*.25);
    };
    for (double S=0.; S+2.<=W.Length && S+W.Start<3460.; S+=2.)
    {
        const double D=S+W.Start;
        if (FDrivJunctions::Clearance(D+1.,1.)<0.) continue;
        const FPaintArc Arc(W.Frame,S);
        const int32 Steps=Arc.KerbSteps();
        const auto Row=[&](double T,FVector (&P)[6])
        {
            const double H=PavementHeight(W.Start+T);
            const double Rise=FMath::Min(H,W.Lots.Kerb(W.Start+T));
            const double Bevel=FMath::Min(2.4,.46*Rise);
            const double Y=Arc.Shift(.5*(T-S));
            P[0]=W.Ground(T,3.36+Y)-Up*.55;
            P[1]=W.Ground(T,3.36+Y)+Up*(Rise-Bevel);
            P[2]=W.Ground(T,3.36+Y+.01*Bevel)+Up*Rise;
            P[3]=W.Ground(T,3.56+Y)+Up*Rise;
            // Keep the back of the pavement aligned with paths and drives.
            P[4]=W.Ground(T,5.65)+Up*H;
            P[5]=W.Ground(T,5.75)-Up*.55;
        };
        FVector Rows[4][6];
        for (int32 J=0; J<=Steps; ++J) Row(S+2.*J/Steps,Rows[J]);
        const double Grain=.95+.091*std::sin(1.73*D)+.038*std::cos(.21*D);
        FColor Front=Paint(0x60605d,Grain), Chamfer=Paint(0x898780,Grain);
        FColor Top=Paint(0x797873,Grain), Joint=Paint(0x504f48);
        Front.A=Chamfer.A=Top.A=Joint.A=8;
        const double Wear=.97+.038*std::sin(D*.079)+.018*std::sin(D*.253);
        for (int32 J=0; J<Steps; ++J)
        {
            const auto& A=Rows[J];
            const auto& B=Rows[J+1];
            W.Batch.Quad(A[0],B[0],B[1],A[1],Front);
            W.Batch.Quad(A[1],B[1],B[2],A[2],Chamfer);
            // Only one mortar joint per block, regardless of curvature.
            if (J+1==Steps)
            {
                const FVector L=B[2]+(A[2]-B[2])*(.012*Steps);
                const FVector R=B[3]+(A[3]-B[3])*(.012*Steps);
                W.Batch.Quad(A[2],L,R,A[3],Top);
                W.Batch.Quad(L,B[2],B[3],R,Joint);
            }
            else W.Batch.Quad(A[2],B[2],B[3],A[3],Top);
            W.Batch.Quad(A[3],B[3],B[4],A[4],Paint(0x646566,Wear));
            W.Batch.Quad(A[4],B[4],B[5],A[5],Paint(0x58564e));
        }
        // End faces close the 16 mm lip at the dropped crossings.
        const auto Cap=[&](const FVector (&P)[6],bool bLast)
        {
            const FVector Foot=W.Ground(bLast?S+2.:S,3.56)-Up*.55;
            if (bLast)
            {
                W.Batch.Quad(P[0],Foot,P[3],P[1],Front);
                W.Batch.Tri(P[1],P[3],P[2],Front);
                W.Batch.Quad(Foot,P[5],P[4],P[3],Front);
            }
            else
            {
                W.Batch.Quad(P[0],P[1],P[3],Foot,Front);
                W.Batch.Tri(P[1],P[2],P[3],Front);
                W.Batch.Quad(Foot,P[3],P[4],P[5],Front);
            }
        };
        if (PavementHeight(D)<=1.6) Cap(Rows[0],false);
        if (PavementHeight(D+2.)<=1.6) Cap(Rows[Steps],true);
    }
    for (double D=2160.; D<2260.; D+=2.)
    {
        if (!OnRoute(D)) continue;
        if (FDrivJunctions::Clearance(D+1.,-1.)<2.) continue;
        const double S=D-W.Start;
        // Continuous recessed mortar bed. All adjacent panels share
        // endpoints, including the inside of the bend and the coping.
        const FVector P=W.Ground(S,-5.15), Q=W.Ground(S+2.,-5.15);
        const FVector L=W.Right(S), R=W.Right(S+2.);
        const FVector A=P-L*9., B=Q-R*9., C=P-L*48., E=Q-R*48.;
        const FColor Mortar=Paint(0x47463e), Cap=Paint(0x9e9885);
        W.Batch.Quad(A-Up*42.,B-Up*42.,B+Up*142.,A+Up*142.,Mortar);
        W.Batch.Quad(C-Up*42.,E-Up*42.,E+Up*142.,C+Up*142.,Mortar);
        if (D==2160. || FDrivJunctions::Clearance(D-1.,-1.)<2.) W.Batch.Quad(A-Up*42.,C-Up*42.,C+Up*142.,A+Up*142.,Mortar);
        if (D==2258. || FDrivJunctions::Clearance(D+3.,-1.)<2.) W.Batch.Quad(B-Up*42.,E-Up*42.,E+Up*142.,B+Up*142.,Mortar);
        W.Batch.Quad(C+Up*142.,E+Up*142.,Q+R*4.+Up*142.,P+L*4.+Up*142.,Cap);
        W.Batch.Quad(P+L*4.+Up*142.,Q+R*4.+Up*142.,Q+R*4.+Up*137.,P+L*4.+Up*137.,Shade(Cap,.81));
        for (int32 J=0; J<5; ++J)
        {
            // Stagger the vertical joints without running past either end.
            const double Z=J*31.-16.;
            const double Split=(J%2?.32:.68)+.08*std::sin(S*1.07+J);
            for (int32 K=0; K<2; ++K)
            {
                const double U=K ? Split+.005 : .005, V=K ? .995 : Split-.005;
                const double Relief=2.6*std::sin(S*1.31+J*1.6+K*2.8);
                const FVector X=P+(Q-P)*U+Up*Z, Y=P+(Q-P)*V+Up*Z;
                const FVector NX=L+(R-L)*U, NY=L+(R-L)*V;
                const FVector F=X+NX*Relief, G=Y+NY*Relief;
                const FVector H=F+Up*27., I=G+Up*27.;
                FColor Stone=Paint(J==0?0x646550:0x888479,.95+.14*std::sin(S*.81+J+K*4.));
                Stone.A=8; // Fine lichen projection shared with the outcrops.
                W.Batch.Quad(F,G,I,H,Stone);
                W.Batch.Quad(H,I,I-NY*2.+Up*2.,H-NX*2.+Up*2.,Shade(Stone,1.19));
                W.Batch.Quad(F,X-NX*10.,X-NX*10.+Up*29.,H,Shade(Stone,.64));
                W.Batch.Quad(G,Y-NY*10.,Y-NY*10.+Up*29.,I,Shade(Stone,.64));
            }
        }
    }
}
