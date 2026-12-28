// Included in BuildDrivScenery, with DrivScenery::FBatch& Batch in scope.
// Operahuset, Bjørvika. Original procedural facade and terrain model.
// Set-out estimated from Statsbygg Ferdigmelding 2008, pp. 65, 67, 70–71
// (20 m graphic scale), Snøhetta site plan and OSM control points. Heights,
// facade reflections, panel seams and small details are artistic estimates.
// Local metres: +X towards the workshops, +Y towards the fjord, 0 on plaza.
{
    using DrivScenery::Paint;
    using DrivScenery::Mix;
    using DrivScenery::Shade;
    struct FOperaStage
    {
        DrivScenery::FBatch& Geo;
        const FVector Along = FVector(-.43051,.902586,0.);
        const FVector Across = FVector(-.902586,-.43051,0.);
        const FVector Vertical = FVector(0.,0.,1.);
        // Fit the north factory corner, the southeast studio wall and the
        // knuckle of the foyer to the surveyed map outline, OSM 810259696.
        const FVector Fly = FVector(-71.7,158.8,3.0);
        const FColor Snow=Paint(0xeeeae1), Stone=Paint(0xd4d4ce), White=Paint(0xfaf9f4);
        const FColor Iron=Paint(0x2c4049), Lead=Paint(0x829398), Rim=Paint(0xb6c4c4);
        const FColor Warm=Paint(0xf6c080), Bronze=Paint(0xad784a);
        explicit FOperaStage(DrivScenery::FBatch& Input):Geo(Input) {}
        FVector Pos(double X,double Y,double H) const
        {
            return (Fly+Along*(X-127.3)+Across*(Y+48.95)+Vertical*H)*100.;
        }
        FVector Level(FVector V,double H) const
        {
            V.Z=(Fly.Z+H)*100.;
            return V;
        }
        static FVector L(const FVector& A,const FVector& B,double T){return A+(B-A)*T;}
        static FVector Dir(FVector A,FVector B)
        {
            A.Z=0.; B.Z=0.;
            return (B-A).GetSafeNormal();
        }
        void Block(double X,double Y,double Low,double High,double W,double D,FColor C) const
        {
            Geo.Box(Pos(X,Y,(High+Low)*.5),FVector(W,D,High-Low)*100.,C,Along);
        }
        // A strip on the outward face of a perimeter. Plan winding follows
        // the local X,Y axes so the facade faces screen-left along A to B.
        void Clad(FVector A,FVector B,FVector C,FVector D,FColor Colour) const
        {
            if((A-D).Size()<.08) Geo.Tri(A,B,C,Colour);
            else if((B-C).Size()<.08) Geo.Tri(A,B,D,Colour);
            else Geo.Quad(A,B,C,D,Colour);
        }
        void Band(FVector A,FVector B,double Low,double High,FColor C,double Offset=0.) const
        {
            const FVector N=FVector::CrossProduct(Dir(A,B),Vertical)*Offset;
            Geo.Quad(Level(A,Low)+N,Level(B,Low)+N,Level(B,High)+N,Level(A,High)+N,C);
        }
        void Coping(FVector A,FVector B,double Height,FColor C,double Offset=0.) const
        {
            const FVector N=FVector::CrossProduct(Dir(A,B),Vertical)*Offset;
            Geo.Quad(A+N-Vertical*Height,B+N-Vertical*Height,B+N,A+N,C);
        }
        void Flat(FVector A,FVector B,FVector C,FColor Tint) const
        {
            const double Area=FVector::CrossProduct(B-A,C-A).Z;
            if(std::abs(Area)<.0001) return;
            if(Area>0.) Geo.Tri(A,B,C,Tint);
            else Geo.Tri(C,B,A,Tint);
        }
        // Marble courses taper at the folds. The joint itself is a strip of
        // the surface, never additional coplanar geometry on top of the roof.
        void Pave(FVector A,FVector B,FVector C,FVector D,int32 Count,FColor Tint) const
        {
            for(int32 J=0;J<Count;++J)
            {
                const double S=double(J)/Count,T=(J+.975)/Count,U=double(J+1)/Count;
                const FVector A0=L(A,B,S),A1=L(A,B,T),A2=L(A,B,U);
                const FVector B0=L(D,C,S),B1=L(D,C,T),B2=L(D,C,U);
                const FColor Tile=Shade(Tint,.979+.016*std::cos(5.15*J)+.012*std::sin(2.9*J));
                Flat(A0,A1,B1,Tile); Flat(B1,B0,A0,Tile);
                Flat(A1,A2,B2,Shade(Tile,.87)); Flat(B2,B1,A1,Shade(Tile,.87));
            }
        }
        void Quay() const
        {
            const FVector SW=Pos(0,0,-3.3),NW=Pos(-17,-101,-3.3);
            const FVector S=Pos(31,0,0),N=Pos(5,-103,0);
            const FVector SE=Pos(238,0,0),NE=Pos(215,-124,0);
            const FVector NS=Pos(160,-122,0);
            Pave(SW,S,N,NW,13,Stone);
            Pave(S,SE,NS,N,106,Snow);
            Flat(SE,NE,NS,Stone);
            const FVector Border[]={NW,N,NS,NE,SE,S,SW,NW};
            for(int32 I=0;I<7;++I)
            {
                const FVector A=Border[I],B=Border[I+1];
                Clad(Level(A,-7.),Level(B,-7.),B,A,Paint(0x81817b));
                Coping(A,B,63.,Stone,2.);
                Coping(A-Vertical*63.,B-Vertical*63.,6.,Iron,2.);
            }
            // Waterline drifts upwards towards the dry stone. Darker bands
            // mark the intertidal edge and shade below the granite nosing.
            Pave(SW+Vertical*1.,L(SW,S,.185)+Vertical*1.,L(NW,N,.185)+Vertical*1.,NW+Vertical*1.,6,Paint(0xb1aa95));
            const FVector DockA=Pos(16,-103.25,.06),DockB=Pos(13,-128.75,.06);
            const FVector Axis=Dir(DockA,DockB),Side=FVector::CrossProduct(Vertical,Axis);
            const double Length=(DockB-DockA).Size();
            Geo.Box((DockA+DockB)*.5-Vertical*33.,FVector(Length,625.,64.),Stone,Axis);
            Geo.Box((DockA+DockB)*.5-Vertical*62.,FVector(Length,585.,43.),Iron,Axis);
            for(int32 I=-1;I<=1;I+=2)
            {
                const FVector Delta=Side*(I*298.);
                const FVector A=DockA+Delta,B=DockB+Delta;
                Geo.Box((A+B)*.5+Vertical*11.,FVector(Length,26.,25.),Snow,Axis);
                Geo.Box((A+B)*.5+Vertical*110.,FVector(Length,8.,7.),White,Axis);
                for(int32 K=0;K<=24;++K)
                {
                    const FVector C=L(A,B,K/24.);
                    Geo.Box(C+Vertical*66.,FVector(5.,7.,86.),Lead,Axis);
                    if(K<24)
                    {
                        const FVector D=L(A,B,(K+1)/24.);
                        Geo.Box((C+D)*.5+Vertical*65.,FVector(106.,4.,6.),Rim,Axis);
                    }
                }
            }
            // Mooring bollards, a few recessed steel strips along the jetty.
            for(int32 K=0;K<19;++K)
            {
                const double X=35.+K*8.;
                Block(X,-1.2,-.07,.025,.19,2.33,Lead);
                if(K%3==0)
                {
                    Geo.Pole(Pos(X,-.64,.025),Pos(X,-.64,.43),14.,14.,Iron,8,true);
                    Block(X,-.64,.4,.49,.54,.32,Iron);
                }
            }
        }
        // Glazed walls use the same opaque vertex-colour material as the
        // course. Fins, reflected sky, oak tiers and column silhouettes are
        // layered in the facade to suggest the interior at cycling speed.
        void Glass(FVector A,FVector B,FVector D,FVector C,int32 Bays,int32 Rows,int32 Style) const
        {
            const FVector U=Dir(A,B),N=FVector::CrossProduct(U,Vertical);
            const double Length=(Level(B,0.)-Level(A,0.)).Size();
            const auto At=[&](double S,double T){return L(L(A,B,S),L(D,C,S),T);};
            for(int32 I=0;I<Bays;++I)
            {
                const double S=double(I)/Bays,T=double(I+1)/Bays,M=(S+T)*.5;
                const double Wave=.5+.5*std::sin(11.*M+Style*2.37);
                const double Ref=.044*std::sin(1.74*I)+.045*std::cos(7.51*I);
                const double Core=Style==1?std::sin(M*3.14159):Style==2?.5+.5*std::cos(M*8.5):.1;
                for(int32 J=0;J<Rows;++J)
                {
                    const double V=double(J)/Rows,W=double(J+1)/Rows;
                    FColor Tone=Mix(Paint(0x305462),Paint(0x8ebdc5),.27+Wave*.27+V*.45);
                    if(Style==1 || Style==2)
                    {
                        const double K=Core*(1.-.43*V)*(J==Rows-1?.18:1.);
                        Tone=Mix(Tone,Mix(Bronze,Warm,Wave*.85),K);
                    }
                    if(Style==3) Tone=Mix(Tone,Wave>.77?Paint(0xd3b48b):Paint(0x325b67),Wave>.77?.4:.29);
                    if(Style==0) Tone=Shade(Tone,.82);
                    Clad(At(S,V),At(T,V),At(T,W),At(S,W),Shade(Tone,1.+Ref));
                }
                const double F=FMath::Min(.42/Bays,6./Length);
                Clad(At(S,0.)+N*7.,At(S+F,0.)+N*7.,At(S+F,1.)+N*7.,At(S,1.)+N*7.,Iron);
                Clad(At(S+F,0.)+N*7.,At(S+F*1.64,0.)+N*7.,At(S+F*1.64,1.)+N*7.,At(S+F,1.)+N*7.,Rim);
                if(Style==1 || Style==2)
                {
                    for(int32 J=1;J<4;++J)
                    {
                        const double V=J*.219-.051+.047*std::cos((S-.38)*4.8);
                        const double W=J*.219-.051+.047*std::cos((T-.38)*4.8);
                        const FVector P=At(S,V)+N*2.,Q=At(T,W)+N*2.;
                        Clad(P,Q,At(T,W+.062)+N*2.,At(S,V+.062)+N*2.,Mix(Iron,Paint(0x614d3e),Core));
                        Clad(P+N,Q+N,At(T,W+.011)+N*3.,At(S,V+.011)+N*3.,Mix(Lead,Warm,Core));
                    }
                }
            }
            for(int32 J=1;J<Rows;++J)
            {
                const double V=double(J)/Rows;
                Coping(At(0.,V),At(1.,V),4.,Iron,6.);
            }
            if(Style==1 || Style==2 || Style==3)
            {
                const int32 Columns=FMath::Max(2,int32(Length/675.));
                for(int32 I=0;I<Columns;++I)
                {
                    const double T=(I+.5)/Columns;
                    const double Lean=(I%2==0?1.:-1.)*.18/Columns;
                    const FVector P=At(T-Lean,0.)+N*4.,Q=At(T+Lean,1.)+N*4.;
                    Clad(P-U*24.,P+U*24.,Q+U*24.,Q-U*24.,Paint(0xb3c7bb));
                    Clad(P+U*24.,P+U*33.,Q+U*33.,Q+U*24.,Paint(0x658083));
                }
            }
            Coping(D,C,24.,Iron,8.);
            Coping(D,C,12.,Rim,9.);
        }
        void Portal(FVector A,FVector B) const
        {
            const FVector U=Dir(A,B),N=FVector::CrossProduct(U,Vertical);
            const FVector Base=Level(L(A,B,.411),0.);
            const auto P=[&](double X,double H,double Z)
            { return Base+U*(X*100.)+Vertical*(H*100.)+N*Z; };
            for(int32 I=-1;I<=1;++I)
            {
                const double X=I*5.6;
                Geo.Box(P(X,1.37,14.),FVector(478.,9.,276.),Paint(0x213c47),U);
                for(int32 M=0;M<8;++M)
                {
                    const double K=M/8.,L1=(M+1.)/8.;
                    const FVector V=P(X+4.7*(K-.5),.04,25.+80.*std::sin(K*3.14159));
                    const FVector W=P(X+4.7*(L1-.5),.04,25.+80.*std::sin(L1*3.14159));
                    Clad(V,W,W+Vertical*269.,V+Vertical*269.,Paint(0x335866,.79+.38*std::sin(M*1.24)));
                    Geo.Box(V+Vertical*135.,FVector(8.,12.,270.),Rim,U);
                    Coping(V+Vertical*267.,W+Vertical*267.,9.,Lead,3.);
                }
            }
            Geo.Box(P(0.,2.98,66.),FVector(1910.,136.,53.),Paint(0x273440),U);
            Geo.Box(P(0.,3.255,66.),FVector(1920.,139.,4.),Rim,U);
            // Fine monoline OPERAEN lettering above the revolving doors.
            for(int32 J=0;J<7;++J)
            {
                const double X=(J-3)*1.46;
                const auto Pt=[&](int32 K)
                { return P(X+(K%3-1)*.115,3.125-(K/3)*.151,138.); };
                const auto Stroke=[&](int32 K,int32 H)
                {
                    const FVector V=Pt(K),W=Pt(H);
                    const FVector T=FVector::CrossProduct(N,W-V).GetSafeNormal()*1.8;
                    Geo.Quad(V-T,W-T,W+T,V+T,White);
                };
                if(J==0)
                {
                    const int32 Ring[]={1,2,5,8,7,6,3,0,1};
                    for(int32 K=0;K<8;++K) Stroke(Ring[K],Ring[K+1]);
                }
                else if(J==1 || J==3)
                {
                    Stroke(6,0); Stroke(0,2); Stroke(2,5); Stroke(5,3); if(J==3) Stroke(4,8);
                }
                else if(J==2 || J==5)
                {
                    Stroke(2,0); Stroke(0,6); Stroke(6,8); Stroke(3,5);
                }
                else if(J==4)
                {
                    Stroke(6,1); Stroke(1,8);
                    Geo.Box(P(X,2.935,138.),FVector(16.,2.,3.5),White,U);
                }
                else { Stroke(6,0); Stroke(0,8); Stroke(8,2); }
            }
        }
        void Tower(double X,double Y,double W,double D,double Bottom,double Height) const
        {
            const FVector Edges[]={Pos(X-W*.5,Y-D*.5,Height),Pos(X+W*.5,Y-D*.5,Height),
                Pos(X+W*.5,Y+D*.5,Height),Pos(X-W*.5,Y+D*.5,Height),Pos(X-W*.5,Y-D*.5,Height)};
            for(int32 K=0;K<4;++K)
            {
                const FVector A=Edges[K],B=Edges[K+1];
                const int32 Count=1+int32((B-A).Size()/360.);
                const int32 Rows=1+int32((Height-Bottom)/.6);
                for(int32 J=0;J<Rows;++J)
                {
                    const double Low=Bottom+(Height-Bottom)*J/Rows,Hi=Bottom+(Height-Bottom)*(J+1)/Rows;
                    for(int32 I=0;I<Count;++I)
                    {
                        const double V=.96+.014*std::sin(J*1.9)+.035*std::sin(I*5.72+J*2.13)+.024*std::cos(I+J*.75);
                        Band(L(A,B,double(I)/Count),L(A,B,double(I+1)/Count),Low,Hi,Paint(0xdce0de,V));
                    }
                    Band(A,B,Hi-.029,Hi,Paint(0x9ba8ae),2.);
                }
                Coping(A,B,12.,Rim,4.);
                Geo.Pole(A,A+Vertical*157.,3.5,1.75,Lead,5,true);
            }
            Geo.Quad(Edges[0],Edges[1],Edges[2],Edges[3],Paint(0x38434c));
            for(int32 I=-1;I<=1;++I)
            {
                Block(X+I*4.,Y+3.,Height,Height+.35,1.65,1.85,Lead);
                Block(X+I*4.,Y+3.,Height+.35,Height+.41,1.76,2.,Rim);
            }
        }
        void Windows(FVector A,FVector B,int32 Floors) const
        {
            const FVector U=Dir(A,B),N=FVector::CrossProduct(U,Vertical);
            const double Length=(B-A).Size();
            const int32 Count=FMath::Max(1,int32(Length/165.));
            for(int32 I=0;I<Floors;++I)
            {
                const double Floor=I*4.65,GlassTop=Floor+(I?2.69:3.88);
                for(int32 K=0;K<Count;++K)
                {
                    const FVector P=L(A,B,double(K)/Count),Q=L(A,B,double(K+1)/Count);
                    const double R=.5+.5*std::sin(K*1.72+I*11.1);
                    const FColor Pane=Mix(Paint(0x2a4552),Paint(0x6d8e93),R*.7);
                    Band(P,Q,Floor,GlassTop,Pane);
                    Band(P,Q,GlassTop-.78,GlassTop,Shade(Pane,1.18),1.8);
                    Band(P,Q,GlassTop,Floor+4.65,Shade(Stone,.94+.07*R),16.);
                    Band(P,P+U*8.,Floor,GlassTop,Iron,3.);
                    if(K%5==0) Band(P,P+U*18.,Floor,GlassTop,Rim,4.);
                }
                Geo.Box(Level((A+B)*.5,GlassTop)+N*8.,FVector(Length,35.,14.),Lead,U);
                Geo.Box(Level((A+B)*.5,Floor+4.60)+N*8.,FVector(Length,33.,15.),Snow,U);
                Band(A,B,GlassTop+.45,GlassTop+.50,Rim,19.);
                if(I>0) Band(A,B,GlassTop+1.15,GlassTop+1.20,Rim,19.);
            }
        }
        void Factory() const
        {
            const FVector A=Pos(160,-123.8,18.6),B=Pos(214,-123.8,18.6);
            const FVector C=Pos(236,-12.8,18.6),D=Pos(160,-12.8,18.6);
            // Slightly splayed studio wing on the river and the long ribbon
            // windows of the elevated rehearsal rooms facing Operastranda.
            Windows(A,B,4); Windows(B,C,4); Windows(C,D,4);
            Band(D,A,-.05,18.6,Iron);
            Geo.Quad(A,B,C,D,Paint(0x4e5a64));
            for(int32 I=0;I<5;++I)
            {
                const double Y=-122.+2.4*I;
                Block(186.,Y,18.6,19.2,38.5,1.98,Lead);
                Block(186.,Y,19.2,19.27,38.2,1.73,Paint(0x8fa9b5));
            }
            Block(196.,-81.,18.6,19.25,32.,15.,Paint(0x3d494e));
            for(int32 I=0;I<17;++I)
                Block(181.+I*1.88,-81.,19.25,19.37,.10,15.,Rim);
            Block(188.,-45.9,18.6,19.15,29.,28.,Stone);
            Block(188.,-45.9,19.15,19.18,27.5,26.,Paint(0x44585f));
            for(int32 J=0;J<3;++J) Block(188.,-55.+9.*J,19.18,19.43,22.,6.9,Paint(0x78938b));
            // Deep north-side jamb finishing the acute join to the foyers.
            Band(Pos(160,-121.6,0.),A,-.12,18.6,Lead);
            Block(159.93,-121.64,-.2,18.67,.45,.45,Snow);
        }
        void Carpet() const
        {
            // West apron, upper roof, front crevasse and southeast walkway.
            const FVector A=Pos(34,-12.8,.07),B=Pos(27,-42,.07);
            const FVector C=Pos(103,-114.8,18.7),D=Pos(124,-87,18.35);
            const FVector E=Pos(67,-54,5.58),F=Pos(72,-25,5.14);
            const FVector G=Pos(172,-25,18.62),H=Pos(206,-12.8,19.4);
            const FVector J=Pos(160,-121.6,18.5),K=Pos(160,-60,18.75);
            const FVector Ep=Level(E,22.1),Fp=Level(F,22.45);
            // The linear seams turn with the three folds. Tie all edges
            // exactly at the corner stations to avoid pinhole sky leaks.
            Pave(A,F,E,B,17,Snow); Pave(B,C,D,E,37,Snow); Pave(A,H,G,F,55,Snow);
            Flat(Ep,D,G,White); Flat(Fp,Ep,G,Snow);
            Flat(C,D,J,Snow); Flat(D,J,K,Stone); Flat(D,G,K,White);
            const FVector G2=Pos(160,-25,18.6);
            Flat(K,G,G2,Snow);
            Clad(Level(G,18.6),Level(H,18.6),H,G,Stone);
            Flat(A,Pos(31,0,.03),B,Snow);
            // Stage-house glass and its deep white crown beam.
            Glass(F,E,Fp-Vertical*115.,Ep-Vertical*115.,18,5,1);
            Glass(E,D,Ep-Vertical*115.,D,36,5,2);
            Glass(G,F,G,Fp-Vertical*115.,50,5,2);
            Coping(Fp,Ep,119.,White,1.);
            Clad(Ep-Vertical*116.,D, D,Ep,White);
            Clad(G,Fp-Vertical*116.,Fp,G,White);
            Coping(Ep,D,65.,White,12.); Coping(G,Fp,65.,White,12.);
            // Inclined entrance. Its foyer reveals the three low revolving
            // doors and a narrow charcoal canopy bearing the house name.
            const FVector Recess=FVector::CrossProduct(Dir(B,C),Vertical)*-140.;
            const FVector T=L(B,C,.072);
            const FVector T1=T-Vertical*131.+Recess,T2=C-Vertical*131.+Recess;
            Glass(Level(T1,0.),Level(T2,0.),T1,T2,48,5,3);
            Geo.Quad(T-Vertical*130.,T1,T2,C-Vertical*130.,Lead);
            Clad(Level(B,0.),Level(T,0.),T,B,Snow);
            Coping(B,C,130.,White,1.);
            Coping(B-Vertical*123.,C-Vertical*123.,9.,Rim,5.);
            // Complete returns where a deep reveal meets the lateral wall.
            Clad(Level(C,0.),Level(T2,0.),T2,C,Lead);
            Clad(Level(T1,0.),Level(T,0.),T,T1,Lead);
            Portal(T1,T2);
            const FVector N=Pos(33.,-106.,.033);
            const FVector W=L(B,C,.545);
            const FVector Wb=Level(W,0.),Ct=Level(C,11.7);
            Pave(N,Ct,Wb,N,28,Stone);
            Glass(Level(N,0.),Level(C,0.),N,Ct,31,4,3);
            Coping(N,Ct,47.,Snow,6.);
            Glass(Level(C,0.),Level(J,0.),C-Vertical*113.,J-Vertical*113.,27,6,0);
            Coping(C,J,115.,White,0.);
            // The underside of the southern arcade and the shaded brasserie.
            const FVector V=L(A,H,.077),R=L(A,H,126./172.);
            Glass(Level(R,0.),Level(V,0.),R-Vertical*130.,V-Vertical*130.,45,4,0);
            Clad(Level(V,0.),Level(A,0.),A,V,Stone);
            Coping(H,A,130.,Snow,18.);
            Coping(H-Vertical*118.,A-Vertical*118.,16.,Rim,22.);
            for(int32 Q=0;Q<14;++Q)
            {
                const double Y=3.5+.44*Q,X=34.+172.*(Y+1.35)/19.35;
                if(X<155.) Band(Pos(158.,-12.8,Y),Pos(X,-12.8,Y),Y,Y+.13,Lead,9.);
            }
            Tower(127.3,-48.95,31.5,24.,18.75,32.9);
            Tower(147.6,-91.5,20.4,22.1,17.9,24.5);
            for(int32 I=0;I<7;++I)
            {
                const double X=71.+I*5.2;
                const FVector Stem=Pos(X,-9.,3.);
                Geo.Pole(Level(Stem,0.),Stem,4.,4.,Rim,5);
                Geo.Pole(Level(Stem,2.68),Level(Stem,3.65),245.,8.,Snow,8);
                Geo.Pole(Level(Stem,2.65),Level(Stem,2.68),245.,245.,Stone,8,true);
                Block(X,-9.,.77,.87,1.55,1.55,White);
                for(int32 Side=-1;Side<=1;Side+=2)
                    Block(X+Side*1.06,-9.,.06,.57,.5,1.2,Bronze);
            }
            // Axial bands in the piazza, long stone benches and brass
            // strips along the shallow steps nearest the sill.
            for(int32 I=0;I<5;++I)
            {
                const FVector P=Pos(11.+I*5.,-86.+I*2.,.03);
                Geo.Box(P+Vertical*21.,FVector(410.,66.,40.),Stone,Across);
                Geo.Box(P+Vertical*43.,FVector(415.,68.,5.),Snow,Across);
            }
            const FVector Axis=Dir(B,C);
            const FVector Outer=FVector::CrossProduct(Axis,Vertical);
            for(int32 I=0;I<3;++I)
            {
                const FVector P=Level(L(T1,T2,.411),.012)+Outer*(213.+I*52.);
                Geo.Box(P,FVector(2210.,10.,1.4),Lead,Axis);
            }
        }
    };
    const FOperaStage Opera(Batch);
    Opera.Quay();
    Opera.Factory();
    Opera.Carpet();
}
