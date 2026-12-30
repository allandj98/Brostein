// Included inside DrivScenery. Stations refer to the full ascent.
static void DrivHeritage(FWorld& W)
{
    FBatch& Mesh=W.Batch;
    const FColor Cream=Paint(0xfff0cc), Beam=Paint(0x43291c), Oak=Paint(0x956142);
    const auto Wayfinder=[&](double D,double Side,const char* Top,const char* Bottom)
    {
        const double S=D-W.Start;
        if (S<0. || S>W.Length || !Mesh.Fits(1300)) return;
        const FArenaSpace A(Mesh,W.Ground(S,Side),W.ForwardAt(S));
        if (!Top)
        {
            A.Block(0.,0.,1.36,.12,.12,3.65,Paint(0x697477));
            for(int32 I=-1;I<=1;I+=2)
            {
                Mesh.Pole(A.P(0.,0.,3.48),A.P(.09*I,0.,3.48),56.,56.,Paint(0x104880),20,true);
                A.Block(I*.105,0.,3.74,.035,.68,.16,Cream);
                A.Block(I*.105,0.,3.39,.035,.17,.62,Cream);
            }
            return;
        }
        for (int32 J=-1;J<=1;J+=2)
            A.Block(.11,1.27*J,1.13,.16,.16,3.34,Oak);
        static constexpr char Alphabet[]="AEFGHIKLMNOPRSTV";
        static constexpr uint8 Bits[][7]={
            {14,17,17,31,17,17,17},{31,16,16,30,16,16,31},
            {31,16,16,30,16,16,16},{15,16,16,23,17,17,15},
            {17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
            {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
            {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},
            {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
            {30,17,17,30,20,18,17},{15,16,16,14,1,1,30},
            {31,4,4,4,4,4,4},{17,17,17,17,17,10,4}};
        for (int32 Line=0;Line<2;++Line)
        {
            const double Z=2.52-.59*Line, Arrow=Side<0.?-1.:1.;
            A.Block(0.,0.,Z,.13,3.76,.53,Paint(0x663821));
            A.Block(0.,0.,Z+.255,.16,3.79,.04,Oak);
            const char* Label=Line?Bottom:Top;
            int32 N=0;
            while(Label[N]) ++N;
            const double Unit=FMath::Min(.037,3.04/(6.*N));
            for (int32 I=0; I<N; ++I)
            {
                int32 K=0;
                while(Alphabet[K] && Alphabet[K]!=Label[I]) ++K;
                if(!Alphabet[K]) continue;
                for(int32 J=0;J<7;++J)
                {
                    const double H=Z+.168-.048*J;
                    for(int32 B=0;B<5;)
                    {
                        if(!(Bits[K][J]&(16>>B))) { ++B; continue; }
                        const double Y=(6.*I-3.*N+B)*Unit-.217*Arrow;
                        const int32 From=B++;
                        while(B<5 && (Bits[K][J]&(16>>B))) ++B;
                        const double End=Y+Unit*(B-From);
                        Mesh.Quad(A.P(-.08,Y,H),A.P(-.08,End,H),
                                  A.P(-.08,End,H-.048),A.P(-.08,Y,H-.048),Cream);
                    }
                }
            }
            A.Block(-.085,Arrow*1.555,Z,.037,.35,.065,Cream);
            for(int32 J=-1;J<=1;J+=2)
                Mesh.Pole(A.P(-.085,Arrow*1.76,Z),A.P(-.085,Arrow*1.58,Z+.16*J),4.,4.,Cream,4);
        }
    };
    Wayfinder(2198.,-6.05,nullptr,nullptr);
    Wayfinder(2424.,-6.40,"HOLMENKOLLEN PARK","KONGEVEIEN");
    Wayfinder(4443.,6.42,"FROGNERSETEREN","KORKETREKKEREN");

    // Holm Munthe's Frognerseteren. Bring the eastern backdrop forward
    // within the rendered terrain strip, keeping the parking spur clear.
    const double S=4460.-W.Start;
    if (S<0. || S>W.Length || !Mesh.Fits(7800)) return;
    FVector Site=W.Centre(S)+FVector(-1100.,8600.,0.);
    const FVector Axis=Radial(.155*Turn), Across=FVector::CrossProduct(Up,Axis);
    for(double D=S-112.;D<=S+108.;D+=3.)
    {
        for(double Offset=25.; Offset<=141.; Offset+=3.)
        {
            const FVector G=W.Ground(D,Offset);
            const FVector Delta=G-Site;
            const double Along=FVector::DotProduct(Delta,Axis);
            if(Along>=-1560. && Along<=960. && std::abs(FVector::DotProduct(Delta,Across))<2540.)
                Site.Z=FMath::Max(Site.Z,G.Z);
        }
    }
    Site.Z+=18.;
    const FArenaSpace R(Mesh,Site,Axis), MainWing(Mesh,Site,Across);
    const FColor Pine=Paint(0x79452a), Carved=Paint(0xbb7642), Slate=Paint(0x484648);
    const FColor Granite=Paint(0x79756b), Glass=Paint(0x75909a);
    R.Block(-2.9,0.,-8.,23.9,50.6,16.,Granite);
    R.Block(-2.9,0.,-.07,24.2,50.9,.28,Paint(0xb5ac96));
    // Stone courses below the open terrace.
    for(int32 J=0;J<9;++J)
    {
        const double Z=-.51-.72*J;
        for(int32 I=0;I<20;++I)
            R.Block(-14.86,(I-9.5)*2.46+(J%2?.41:-.41),Z,.075,2.43,.675,
                    Shade(Granite,.91+.17*std::sin(23.*I+123.*J)));
    }
    MainWing.Gable(0.,0.,0.,24.,7.8,6.7,11.45,Pine,Slate,Oak,18);
    // A long sheltered gallery with patterned balustrades and open braces.
    for(int32 Sign=-1;Sign<=1;Sign+=2)
    {
        const double Y=8.04*Sign;
        R.Block(-8.88,Y,3.73,2.84,7.5,.2,Beam);
        R.Block(-10.2,Y,3.97,.21,7.5,.42,Carved);
        R.Block(-10.2,Y,4.82,.18,7.5,.14,Oak);
        R.Block(-10.2,Y,6.16,.29,7.5,.29,Beam);
        Mesh.Quad(R.P(-10.85,Y-3.75,6.25),R.P(-7.7,Y-3.75,7.4),
                  R.P(-7.7,Y+3.75,7.4),R.P(-10.85,Y+3.75,6.25),Slate);
        for(int32 J=-1;J<=1;++J)
        {
            const double V=Y+J*2.52;
            R.Block(-10.2,V,.28,.54,.54,.55,Granite);
            R.Block(-10.2,V,3.27,.29,.29,5.95,Beam);
            R.Block(-7.86,V,2.17,.15,1.81,2.26,Glass);
            R.Block(-7.96,V,2.17,.12,.1,2.26,Cream);
            R.Block(-7.96,V,2.64,.12,1.86,.11,Cream);
            for(int32 Hand=-1;Hand<=1;Hand+=2)
            {
                Mesh.Pole(R.P(-10.2,V,2.76),R.P(-10.2,V+.91*Hand,3.66),11.,11.,Oak,4);
                R.Block(-10.2,V+.81*Hand,4.44,.11,.14,.79,Carved);
            }
        }
        // Whitewashed chimney breasts with a projecting rain cap.
        R.Block(1.,Y,11.2,1.45,1.87,4.12,Paint(0xc5b39b));
        R.Block(1.,Y,13.29,1.72,2.13,.28,Beam);
        R.Block(1.,Y,13.69,1.13,1.37,.62,Paint(0x4c4642));
    }
    for(int32 Wing=-1;Wing<=1;++Wing)
    {
        const double Y=Wing*16.3, Half=Wing?4.96:4.69;
        const double Eave=Wing?7.25:8.62, Peak=Wing?11.66:13.58;
        const double Front=Wing?-11.6:-13.;
        R.Gable(Front+8.,Y,.09,8.,Half,Eave,Peak,Pine,Slate,Carved,9);
        R.Block(Front-.09,Y,3.66,.24,2.*Half+.35,.31,Beam);
        R.Block(Front-.09,Y,Eave-.13,.26,2.*Half+.35,.26,Carved);
        for(int32 J=-2;J<=2;++J)
        {
            const double V=Y+J*1.79;
            R.Block(Front-.10,V,Eave*.50,.23,.16,Eave,Beam);
            for (int32 Floor=0;Floor<2;++Floor)
            {
                const double Z=2.04+Floor*3.44;
                R.Block(Front-.18,V,Z,.17,1.51,2.13,Carved);
                R.Block(Front-.28,V,Z,.07,1.29,1.87,(J+Floor+Wing)%3?Glass:Paint(0xe3c08c));
                R.Block(Front-.34,V,Z,.065,.096,1.88,Cream);
                R.Block(Front-.34,V,Z+.27,.065,1.33,.102,Cream);
            }
            R.Block(Front-.15,V,Eave+.49,.21,1.18,.27,Beam);
        }
        R.Block(Front-.12,Y,Eave+1.86,.26,2.06,1.76,Beam);
        for(int32 Hand=-1;Hand<=1;Hand+=2)
        {
            R.Block(Front-.28,Y+.45*Hand,Eave+1.86,.11,.67,1.39,Glass);
            Mesh.Pole(R.P(Front-.24,Y+Half*Hand,Eave-.12),
                      R.P(Front-.24,Y,Peak-.33),19.,19.,Beam,4);
            // Swept carved verge ends and a narrow split-jaw ridge finial.
            Mesh.Pole(R.P(Front-.51,Y+Hand*Half,Eave+.25),
                      R.P(Front-.51,Y+Hand*(Half+1.3),Eave-.42),16.,8.,Carved,5);
        }
        const FVector Foot=R.P(Front-.34,Y,Peak), Neck=R.P(Front-1.18,Y,Peak+.54);
        const FVector Crown=R.P(Front-1.43,Y,Peak+1.56);
        Mesh.Pole(Foot,Neck,27.,21.,Carved,6);
        Mesh.Pole(Neck,Crown,21.,18.,Carved,6);
        Mesh.Pole(Crown,R.P(Front-2.35,Y,Peak+1.73),22.,11.,Carved,6,true);
        Mesh.Pole(Crown,R.P(Front-1.06,Y,Peak+2.19),16.,2.,Carved,5);
        Mesh.Pole(R.P(Front-1.47,Y,Peak+1.33),R.P(Front-2.22,Y,Peak+1.23),12.,4.,Carved,5);
    }
    // Front rail and terrace access, leaving the central entry open.
    for(int32 Sign=-1;Sign<=1;Sign+=2)
    {
        R.Block(-14.8,13.6*Sign,1.17,.16,22.94,.17,Oak);
        R.Block(-14.8,13.6*Sign,.39,.13,22.94,.15,Beam);
        for(int32 I=0;I<=13;++I)
            R.Block(-14.8,(2.21+I*1.75)*Sign,.72,.18,.18,1.21,Beam);
    }
    R.Block(-13.57,0.,1.82,1.16,2.85,3.48,Beam);
    R.Block(-14.21,0.,1.73,.17,2.36,3.22,Oak);
    R.Block(-14.33,0.,1.74,.12,.1,3.25,Beam);
    R.Gable(-14.,0.,3.44,1.24,1.85,3.61,5.,Pine,Slate,Carved);
    for(int32 I=0;I<17;++I)
        R.Block(-15.22-.32*I,0.,-7.94-.09*I,.36,4.,16.-.18*I,Granite);
}
