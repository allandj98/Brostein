// Holmenkollveien under the roller-ski tracks. S is the actual road station,
// so there is no mesh through the lane on a curved or reversed approach.
// W163289358 and W163289359 with the separate footways on both verges.
static void Try50Culvert(FWorld& W,double First,double Last)
{
    if(First<W.Start || Last>W.Start+W.Length)return;
    auto& B=W.Batch;
    const auto P=[&](double D,double Y,double Z){
        const double S=D-W.Start;
        return W.Centre(S)+W.Right(S)*(100.*Y)+Up*(100.*Z);
    };
    const FColor Cast=Paint(0x969992),Edge=Paint(0xbfc0b6),Seam=Paint(0x535955);
    const FColor Steel=Paint(0x434e54),Sill=Paint(0x777d7c),Lamp=Paint(0xfff0cc);
    const FColor Wood=Paint(0x78563d),Dark=Paint(0x444845);
    constexpr double Face=6.35;
    for(double D=First;D<Last;D+=2.)
    {
        const double E=FMath::Min(D+2.,Last);
        const int32 J=FMath::RoundToInt32((D-First)*.5);
        const double Gain=.76+.24*Ease((6.-FMath::Min(D-First,Last-E))/6.);
        FColor Tint=Shade(Cast,Gain*(.964+.043*std::cos(J*.71)));
        Tint.A=8;
        // Downward-facing soffit and weathered parallel construction joints.
        B.Quad(P(D,-Face,4.79),P(D,Face,4.79),P(E,Face,4.79),P(E,-Face,4.79),Shade(Tint,.79));
        B.Quad(P(D,-10.,5.99),P(E,-10.,5.99),P(E,10.,5.99),P(D,10.,5.99),Dark);
        for(double S:{-1.,1.})
        {
            const double L=S<0.?E:D,H=S<0.?D:E;
            const double Y=Face*S;
            auto Course=[&](double A,double Z0,double C,double Z1,FColor Tone){
                B.Quad(P(L,A*S,Z0),P(H,A*S,Z0),P(H,C*S,Z1),P(L,C*S,Z1),Tone);
            };
            Course(Face,-.48,Face,.50,Shade(Sill,Gain));
            // A darker splash zone near the asphalt, pale cast concrete in the
            // middle and a softer falloff where the soffit meets the wall.
            auto Form=[&](double Lo,double Hi,double K) {
                FColor Slate=Shade(Tint,K); Slate.A=8;
                Course(Face,Lo,Face,Hi,Slate);
            };
            Form(.5,.71,.73);Form(.71,1.12,.87);Form(1.12,3.47,.995);
            Form(3.47,3.92,.94);Form(3.92,4.11,.86);
            Course(Face,4.11,Face-.67,4.79,Shade(Tint,.88));
            Course(Face-.67,4.79,Face-.48,4.92,Seam);
            // Outer face, skewed wing curtain and the ski deck shoulders.
            Course(10.,5.99,10.,-3.7,Shade(Cast,.86));
            Course(6.27,.47,6.27,.52,Shade(Edge,Gain));
            Course(6.29,3.47,6.29,3.496,Shade(Seam,Gain));
            B.Pole(P(D,Y,2.27),P(E,Y,2.27),3.1,3.1,Shade(Sill,Gain),5);
            B.Pole(P(D,3.32*S,4.73),P(E,3.32*S,4.73),4.,4.,Steel,5);
            B.Pole(P(D,5.01*S,4.73),P(E,5.01*S,4.73),6.,6.,Seam,5);
            const FArenaSpace Panel(B,W.Centre(D-W.Start),W.ForwardAt(D-W.Start));
            if(J>0)
            {
                Panel.Block(0.,Y-S*.04,2.32,.021,.036,3.67,Shade(Seam,Gain));
                if(J%3==0)
                {
                    Panel.Block(.14,Y-S*.082,.97,.15,.095,.36,Steel);
                    Panel.Block(.14,Y-S*.136,1.02,.105,.025,.16,S>0.?Lamp:Paint(0xd99556));
                }
            }
            if(J%3==1)
            {
                Panel.Block(.0,3.32*S,4.655,1.62,.33,.11,Steel);
                Panel.Block(.0,3.32*S,4.589,1.51,.246,.037,Lamp);
                DrivStreet::Add(W.StreetRoot,P(D,3.32*S,4.569),W.Right(D-W.Start)*(-S),DrivStreet::Type::Underpass);
            }
        }
    }
    for(double Dir:{-1.,1.})
    {
        const double D=Dir<0.?First:Last;
        const FArenaSpace Gate(B,W.Centre(D-W.Start),W.ForwardAt(D-W.Start));
        Gate.Block(-Dir*.17,0.,5.37,.34,20.01,1.2,Cast);
        Gate.Block(Dir*.023,0.,5.925,.13,20.2,.178,Edge);
        Gate.Block(Dir*.012,0.,4.84,.069,12.8,.142,Sill);
        // Casting marks, drip rail, panel joins and weathering. The anchors are
        // part of the facade and only need geometry on the outward face.
        for(int I=0;I<20;++I){
            const double Y=I-9.5;
            const double Damp=GroundPatch(I*.73,D*.08);
            FColor Panel=Mix(Paint(0x979b96),Paint(0x787d77),.52*Damp); Panel.A=8;
            Gate.Block(Dir*.009,Y,5.328,.026,.994,.826,Panel);
            Gate.Block(Dir*.027,Y,5.686,.015,.995,.107,Shade(Panel,.88));
            Gate.Block(Dir*.029,Y,5.624,.016,.995,.021,Shade(Panel,.71));
            for(double Z:{5.084,5.498}){
                FVector Bolt=Gate.P(Dir*.028,Y-.365,Z);
                B.Pole(Bolt,Bolt+Gate.Run*(.9*Dir),2.1,1.94,Shade(Seam,.94),6,true);
            }
            if(Damp>.41){
                FColor Wash=Shade(Panel,.9);Wash.A=8;
                const double H=.13+.53*Damp;
                Gate.Block(Dir*.025,Y+.26,5.717-.5*H,.015,.032+.061*Damp,H,Wash);
            }
        }
        Gate.Block(Dir*.021,0.,5.766,.061,20.,.049,Seam);
        Gate.Block(-Dir*.14,0.,6.12,.42,20.22,.25,Sill);
        for(int32 I=-6;I<=6;++I)
        {
            Gate.Block(-Dir*.13,I*1.61,6.85,.10,.105,1.48,Steel);
            if(I%2==0)Gate.Block(Dir*.031,I*1.61,5.368,.036,.023,.78,Seam);
        }
        for(int32 I=0;I<6;++I)
            Gate.Block(-Dir*.19,0.,6.35+I*.194,.097,19.45,.153,Shade(Wood,.88+.028*I));
        Gate.Block(-Dir*.14,0.,7.49,.175,19.6,.124,Dark);
        for(double S:{-1.,1.})
        {
            Gate.Block(-Dir*.21,S*8.175,1.12,.42,3.65,7.37,Cast);
            Gate.Block(Dir*.033,S*6.49,2.52,.105,.27,4.74,Edge);
            Gate.Block(Dir*.03,S*6.49,.35,.11,.36,.72,Sill);
            const double Reach=D<2847.?8.:5.;
            // A deep return tied to the cast portal, concrete cap and
            // individual split granite facing stones along both approaches.
            const auto Wall=[&](double U,double Y,double Z){
                return Gate.P(Dir*U*Reach,S*(6.62+U*2.98+Y),Z);
            };
            B.Quad(Wall(0.,0.,-3.),Wall(1.,0.,-3.),Wall(1.,0.,.47),Wall(0.,0.,4.72),Seam);
            B.Quad(Wall(0.,0.,4.72),Wall(1.,0.,.47),Wall(1.,0.,-3.),Wall(0.,0.,-3.),Seam);
            B.Quad(Wall(0.,0.,4.72),Wall(1.,0.,.47),Wall(1.,.63,.47),Wall(0.,.63,4.72),Edge);
            B.Pole(Wall(0.,.22,4.72),Wall(1.,.22,.47),18.,18.,Cast,4);
            for(int32 J=0;J<8;++J)
            {
                const double Z=-.38+.56*J;
                const double End=Clamp01((4.24-Z)/4.25);
                for(double T0=0.;T0<End-.01;)
                {
                    const double T1=FMath::Min(End,T0+(T0==0.&&J%2?.76:1.37)/Reach);
                    const double T=T0+.002,U=T1-.002;
                    const double Relief=-.059-.027*std::sin(T0*8.5+J*3.);
                    const FVector A=Wall(T,Relief,Z),C=Wall(U,Relief,Z);
                    const FVector E=A+Up*53.,F=C+Up*53.;
                    FColor Block=Paint(0x82817a,.94+.13*std::sin(T0*7.+J*1.38+Dir+S));
                    Block.A=8;
                    if(S*Dir>0.)B.Quad(A,C,F,E,Block);else B.Quad(C,A,E,F,Block);
                    B.Quad(E,F,Wall(U,0.,Z+.55),Wall(T,0.,Z+.55),Edge);
                    T0=T1;
                }
            }
        }
    }
}

static void Try50TimberBridge(FWorld& W)
{
    // OSM W1103471021. The steel box starts skew to the north side bank
    // then curves through the soft corner to a long timber-fenced ramp.
    const double S=3370.-W.Start;
    if(S<0. || S>W.Length)return;
    auto& B=W.Batch;
    const FColor Wood=Paint(0x83573e),Brown=Paint(0x5a4336),Zinc=Paint(0x6a777b);
    const FColor Steel=Paint(0x303c42),Cast=Paint(0xb2afa6),Deck=Paint(0x595958);
    auto Centre=[&](double T){
        const double K=1.-T;
        return FVector(1745.48*K*K*K+3.*1748.78*K*K*T+3.*1747.3*K*T*T+1770.60*T*T*T,
            -106.66*K*K*K-3.*79.18*K*K*T-3.*82.41*K*T*T-71.35*T*T*T,
            6.54+1.76*(.5-T))*100.+Up*W.Centre(S).Z;
    };
    auto Frame=[&](double T){return FDrivRoadFrame::Flat(Centre(T+.001)-Centre(T-.001));};
    auto At=[&](double T,double Y,double Z){
        return Centre(T)+(FVector::CrossProduct(Up,Frame(T))*Y+Up*Z)*100.;
    };
    for(int32 J=0;J<24;++J)
    {
        const double L=J/24.,H=(J+1)/24.;
        B.Quad(At(L,-2.76,0.),At(H,-2.76,0.),At(H,2.76,0.),At(L,2.76,0.),Deck);
        B.Quad(At(L,-2.76,-.77),At(L,2.76,-.77),At(H,2.76,-.77),At(H,-2.76,-.77),Steel);
        for(double Sign:{-1.,1.})
        {
            const double U=Sign<0.?L:H,V=Sign<0.?H:L;
            auto Band=[&](double Offset,double Z,double Height,FColor C){
                B.Quad(At(U,Sign*Offset,Z),At(V,Sign*Offset,Z),
                       At(V,Sign*Offset,Z+Height),At(U,Sign*Offset,Z+Height),C);
            };
            Band(2.76,-.78,.8,Steel);
            Band(2.78,-.73,.079,Zinc);
            Band(2.78,-.11,.061,Zinc);
            B.Pole(At(L,Sign*2.66,-.68),At(L,Sign*2.66,1.46),8.,7.,Brown,5);
            B.Pole(At(L,Sign*2.76,1.4),At(H,Sign*2.76,1.4),7.,7.,Wood,5);
            for(int32 I=0;I<6;++I)Band(2.72,.14+.20*I,.143,Shade(Wood,.92+.038*(I%4)));
        }
    }
    for(double T:{.0,1.})
    {
        const FArenaSpace Foot(B,Centre(T),Frame(T));
        Foot.Block(0.,0.,-8.01,3.94,6.4,14.55,Cast);
        Foot.Block(0.,0.,-.66,3.97,6.52,.28,Steel);
        Foot.Block(0.,0.,-.34,3.97,6.54,.36,Cast);
        for(double Sign:{-1.,1.})
            Foot.Block(0.,Sign*3.,.28,4.39,.6,.85,Cast);
        // The two mapped paths meet the ski bridge on retaining walls.
        // Follow the sharp bend to the compacted trail, with a tapered
        // embankment beyond the concrete plinth on each side.
        for(double Sign:{-1.,1.})
        {
            for(int32 K=0;K<4;++K)
            {
                const double H=-1.13-K*1.69;
                Foot.Block(0.,Sign*3.214,H,3.96,.022,.027,Shade(Cast,.64));
                Foot.Block(Sign*1.981,0.,H,.021,6.41,.026,Shade(Cast,.67));
            }
            for(int32 K=-2;K<=2;++K)
                Foot.Block(Sign*1.986,K*1.12,-4.1,.026,.039,6.81,Shade(Cast,.83));
            const double Head=T==0.?1.:-1.;
            Foot.Block(Head*1.94,Sign*3.06,-4.1,.25,.28,6.83,Shade(Cast,.83));
            Foot.Block(Head*2.06,Sign*3.06,-4.1,.05,.23,6.79,Shade(Cast,.94));
        }
        const FVector Lower[]={
            FVector(1745.48,-106.66,7.42),FVector(1743.73,-108.62,7.16),
            FVector(1741.85,-109.97,6.79),FVector(1739.55,-111.20,6.47),
            FVector(1736.27,-112.74,6.01),FVector(1729.93,-114.80,5.16),
            FVector(1723.73,-116.30,4.31),FVector(1711.35,-119.63,2.55),
            FVector(1698.28,-120.63,.22)};
        const FVector Upper[]={
            FVector(1770.60,-71.35,5.66),FVector(1775.88,-68.32,4.79),
            FVector(1778.61,-67.13,4.21),FVector(1780.40,-65.04,3.58),
            FVector(1782.58,-63.30,3.01),FVector(1786.43,-60.72,2.19),
            FVector(1794.70,-55.84,.54),FVector(1799.61,-52.87,-.66),
            FVector(1805.48,-48.59,-2.08)};
        const FVector* Track=T==0.?Lower:Upper;
        auto Ramp=[&](int32 I,double Y,double H){
            const FVector D=I==0?Foot.Run*(T==0.?-1.:1.):
                FDrivRoadFrame::Flat(Track[FMath::Min(I+1,8)]-Track[I-1]);
            return Up*W.Centre(S).Z+(Track[I]+FVector::CrossProduct(Up,D)*Y+Up*H)*100.;
        };
        const FColor Stone=Paint(0x797974),Turf=Paint(0x788050);
        for(int32 I=0;I<8;++I)
        {
            B.Quad(Ramp(I,-2.75,0.),Ramp(I+1,-2.75,0.),
                   Ramp(I+1,2.75,0.),Ramp(I,2.75,0.),Shade(Stone,.89+.013*I));
            for(double Sign:{-1.,1.})
            {
                const int32 L=Sign<0.?I:I+1,R=Sign<0.?I+1:I;
                const double Y=Sign*2.75;
                auto Side=[&](int32 J,double H,double Delta=0.){return Ramp(J,Y+Sign*Delta,H);};
                const double DL=FMath::Max(0.,double(L-3))*.28,DR=FMath::Max(0.,double(R-3))*.28;
                B.Quad(Side(L,-8.4,DL),Side(R,-8.4,DR),Side(R,0.),Side(L,0.),I<5?Stone:Turf);
                if(I<=5)
                {
                    B.Pole(Side(L,.0),Side(R,.0),13.,13.,Cast,5);
                    B.Pole(Side(L,1.21),Side(R,1.21),9.,9.,Wood,5);
                    B.Pole(Side(L,.71),Side(R,.71),7.,7.,Wood,5);
                    for(int32 K=0;K<3;++K)
                    {
                        const FVector Post=Side(I,0.)+(Side(I+1,0.)-Side(I,0.))*(K/3.);
                        B.Pole(Post,Post+Up*124.,8.,8.,Brown,5);
                    }
                    if(I==5)B.Pole(Side(I+1,0.),Side(I+1,1.23),8.,8.,Brown,5);
                }
                if(I>4)continue;
                for(int32 J=0;J<9;++J)
                {
                    const double H=-.21-.62*J;
                    B.Quad(Side(L,H-.04,.038+DL*.095*J),Side(R,H-.04,.038+DR*.095*J),
                           Side(R,H,.038+DR*.095*J),Side(L,H,.038+DL*.095*J),Shade(Stone,.61));
                }
            }
        }
    }
}

// Earth and concrete approaches to the two ski-decks. Blend the outer
// end to the sampled hillside. Keep the entry between both portals open.
static void KollenDeckEdges(FWorld& W,double First,double Last)
{
    if(First<W.Start || Last>W.Start+W.Length)return;
    auto& B=W.Batch;
    const FColor Stone=Paint(0x787d79),Top=Paint(0x989c94),Wire=Paint(0x3a474c);
    for(double Side:{-1.,1.}){
        const double Span=(First<2850.? (Side<0.?32.:21.):(Side<0.?21.:24.));
        const auto Rim=[&](double D,double U){
            const double Y=Side*(9.97+U*Span);
            const double T=D-W.Start+(First<2850.?-6.:3.)*U*U*(Side<0.?1.:-.42);
            FVector P=W.Ground(T,Y);
            const double H0=W.Centre(T).Z+598.5;
            const double H1=P.Z+2.;
            P.Z=FMath::Lerp(H0,H1,Ease(U));
            return P;
        };
        for(int J=0;J<14;++J){
            const double U=J/14.,V=(J+1)/14.;
            for(double D=First;D<Last;D+=2.){
                const double E=FMath::Min(D+2.,Last);
                const FVector A=Rim(D,U),C=Rim(D,V),F=Rim(E,V),G=Rim(E,U);
                FColor Asphalt=Paint(0x686965,.96+.04*std::cos(D*.7+U));
                if(Side>0.)B.Quad(A,G,F,C,Asphalt);else B.Quad(A,C,F,G,Asphalt);
            }
            for(double D:{First,Last}){
                const FVector A=Rim(D,U),C=Rim(D,V);
                FVector Foot=A-Up*1400.,End=C-Up*1400.;
                const double Sign=(D==First?-1.:1.)*Side;
                FColor Grey=Shade(Stone,.94+.051*std::sin(J*3.51));
                Grey.A=8;
                if(Sign>0.)B.Quad(Foot,End,C,A,Grey);else B.Quad(End,Foot,A,C,Grey);
                B.Pole(A,C,13.,13.,Top,5,true);
                B.Pole(A-Up*44.,C-Up*44.,3.,3.,Shade(Stone,.65),4);
                B.Pole(A-Up*32.,Foot,2.,2.,Shade(Stone,.78),4);
                // Work in the plane of each slanted panel, so weathering and
                // timber formwork seams follow the slope of the approach.
                const FVector Mid=(A+C)*.5;
                const FVector Out=FVector::CrossProduct(Up,C-A).GetSafeNormal2D()*(-Sign);
                auto Tile=[&](double L,double R,double H,double K,double Depth,FColor Tint){
                    const FVector E=A+(C-A)*L+Out*Depth,F=A+(C-A)*R+Out*Depth;
                    Tint.A=8;
                    int32 N=B.Points.Num();
                    if(Sign>0.)B.Quad(E-Up*K,F-Up*K,F-Up*H,E-Up*H,Tint);
                    else B.Quad(F-Up*K,E-Up*K,E-Up*H,F-Up*H,Tint);
                    for(int32 I=N;I<B.Points.Num();++I){
                        const double Height=.01*(Mid.Z-B.Points[I].Z);
                        B.Colors[I]=Shade(Tint,1.-.17*Ease((Height-3.4)/2.7));
                        B.Colors[I].A=8;
                    }
                };
                Tile(.002,.998,12.,42.,1.7,Shade(Grey,.77));
                for(int Row=0;Row<5;++Row){
                    const double H=47.+Row*121.;
                    FColor Face=Shade(Grey,1.+.039*std::sin(J*12.+Row*.74));
                    for(int I=0;I<2;++I){
                        Tile(I*.5+.003,I*.5+.497,H,H+119.,1.8,Shade(Face,.986+.018*I));
                        if(J>8 || Row>3)continue;
                        const FVector Anchor=A+(C-A)*(.16+I*.5)+Out*2.01-Up*(H+32.);
                        B.Pole(Anchor,Anchor+Out,2.3,2.1,Shade(Wire,1.31),6,true);
                    }
                    Tile(.0,1.,H+119.,H+121.,1.85,Shade(Grey,.62));
                }
                const double Runoff=GroundPatch(D*.07,J*1.45);
                if(Runoff>.38)Tile(.04,.055+.068*Runoff,42.,96.+185.*Runoff,2.25,Shade(Grey,.81));
                B.Pole(A,A+Up*125.,4.1,4.1,Wire,6,true);
                for(int I=0;I<5;++I)
                    B.Pole(A+Up*(18.+I*26.),C+Up*(18.+I*26.),I==4?3.8:1.9,I==4?3.8:1.9,Wire,4);
            }
        }
    }
}

// OSM W991702879. Slender sports-centre wing between the two crossings.
// Ramp-side return walls, glazing and opening sizes are approximate.
static void KollenServiceWing(FWorld& W)
{
    if(W.Start>2858. || W.Start+W.Length<2890.)return;
    auto& B=W.Batch;
    const double Height=W.Centre(2860.-W.Start).Z-45.;
    const FVector Front(128972.,-13167.,Height),End(129881.,-12584.,Height);
    const FVector Rear(132243.,-15476.,Height),Back(132836.,-14645.,Height);
    const FColor Concrete=Paint(0x969999),Trim=Paint(0x454e51),Cedar=Paint(0x74543d);
    const FColor Glass=Paint(0x3f535d),Doors=Paint(0x566068);
    const auto Face=[&](FVector A,FVector C,bool Public){
        const FVector Run=FDrivRoadFrame::Flat(C-A);
        const FArenaSpace Wall(B,A,Run);
        const double Len=(C-A).Size2D()*.01;
        Wall.Block(.5*Len,0.,-3.,Len,.23,14.7,Concrete);
        Wall.Block(.5*Len,.14,2.41,Len,.096,3.54,Cedar);
        Wall.Block(.5*Len,.25,4.26,Len+.61,.89,.3,Trim);
        Wall.Block(.5*Len,.27,4.43,Len+.62,.9,.061,Concrete);
        const int Count=Public?6:16;
        for(int I=0;I<Count;++I){
            const double Width=Len/Count,X=(I+.5)*Width;
            const bool Door=Public?(I==1 || I==2):(I%7==0);
            const double H=Door?2.96:1.55,Z=3.21-H*.5;
            Wall.Block(X,.22,Z,Width-.18,.11,H+.18,Trim);
            Wall.Block(X,.29,Z,Width-.31,.052,H,Door?Doors:Shade(Glass,.91+.23*std::sin(I*1.7)));
            Wall.Block(X,.32,3.04,Width-.34,.015,.042,Concrete);
            Wall.Block(X,.27,3.34,Width-.09,.29,.052,Trim);
            Wall.Block(X+.46*Width,.24,2.42,.06,.14,3.51,Shade(Cedar,1.28));
            if(Door)Wall.Block(X+.28*Width,.344,1.51,.044,.059,.41,Concrete);
        }
        if(Public)Wall.Block(3.67,1.01,3.64,6.07,2.13,.18,Trim);
    };
    Face(Front,End,true);Face(End,Back,false);Face(Back,Rear,true);Face(Rear,Front,false);
    B.Quad(Front+Up*431.,Rear+Up*431.,Back+Up*431.,End+Up*431.,Trim);
}

static void Try50Kollen(FWorld& W)
{
    const double Station=SkiJumpDistance-W.Start;
    if(Station<0.||Station>W.Length)return;
    // DTM at base of the inrun is 369 m ASL. The Z offset relative to the
    // local path preserves the vertical datum on 3 Kings and Oslo Spesial.
    const FVector Lip(131830.,-43000.,W.Centre(Station).Z+4570.);
    const FArenaSpace Arena(W.Batch,Lip,Radial(Turn*300.87/360.));
    DrivStands(Arena);
    Try50Overrun(Arena);
    Try50Masts(Arena);
    Try50Culvert(W,2808.,2846.);
    Try50Culvert(W,2890.,2912.);
    KollenDeckEdges(W,2808.,2846.);
    KollenDeckEdges(W,2890.,2912.);
    KollenServiceWing(W);
    Try50TimberBridge(W);
}
