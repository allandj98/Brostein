// Optional street furniture on the approaches to Operaen.
// Coordinates follow the actual BRouter GPX in Route, relative to Deichman.
{
    using DrivScenery::Paint;
    struct FOperagataFurniture
    {
        DrivScenery::FBatch& Geo;
        const FVector U=FVector(-.43051,.902586,0.);
        const FVector V=FVector(-.902586,-.43051,0.);
        const FVector W=FVector(0.,0.,1.);
        const FColor Steel=Paint(0x626e75),Dark=Paint(0x24303a),Wood=Paint(0xae7752);
        const FColor Stone=Paint(0xc0bbae),White=Paint(0xebece2),Light=Paint(0xfad396);
        explicit FOperagataFurniture(DrivScenery::FBatch& G):Geo(G){}
        FVector P(double X,double Y,double Z) const
        {
            return (FVector(77.,145.,Z)+U*X+V*Y)*100.;
        }
        void Mast(double X,double Y,double Z,double Phase) const
        {
            const FVector Foot=P(X,Y,Z);
            Geo.Pole(Foot-W*170.,Foot+W*32.,22.,17.,Dark,8,true);
            Geo.Pole(Foot,Foot+W*1060.,11.,6.5,Steel,8,true);
            for(int32 I=0;I<3;++I)
            {
                const double A=Phase+I*2.0944;
                const FVector F=U*std::cos(A)+V*std::sin(A);
                const FVector Base=Foot+W*(994.-I*53.);
                const FVector Head=Base+F*34.;
                const FVector Spot=Head+F*28.-W*(29.+I*5.);
                Geo.Pole(Base,Head,5.,4.,Dark,5);
                Geo.Pole(Head,Spot,10.,17.,Dark,8,true);
                Geo.Pole(Spot,Spot+F*2.-W*2.,15.,15.,Light,8,true);
            }
        }
        void CycleParking(double X,double Y,double Z,int32 Count) const
        {
            for(int32 J=0;J<Count;++J)
            {
                const FVector O=P(X+J*.81,Y,Z);
                const FVector A=O+V*46.,B=O-V*46.,Top=W*88.;
                Geo.Pole(A-W*42.,A+Top,3.6,3.6,Dark,5,true);
                Geo.Pole(B-W*42.,B+Top,3.6,3.6,Dark,5,true);
                Geo.Pole(A+Top,B+Top,3.6,3.6,Steel,5);
                Geo.Pole(A+W*46.,B+W*46.,2.2,2.2,Steel,5);
            }
        }
        void Seat(double X,double Y,double Z) const
        {
            const FVector O=P(X,Y,Z);
            Geo.Box(O-W*7.,FVector(426.,77.,84.),Stone,U);
            for(int32 I=0;I<7;++I)
                Geo.Box(O+V*(I-3)*10.5+W*39.,FVector(421.,9.,9.),Paint(0xb7885b,.94+.065*std::cos(I*3.3)),U);
            for(int32 I=-1;I<=1;I+=2)
            {
                const FVector Anchor=O+U*(I*201.);
                Geo.Pole(Anchor-V*24.+W*43.,Anchor-V*24.+W*68.,3.,3.,Dark,5,true);
                Geo.Pole(Anchor+V*24.+W*43.,Anchor+V*24.+W*68.,3.,3.,Dark,5,true);
                Geo.Pole(Anchor-V*24.+W*68.,Anchor+V*24.+W*68.,3.,3.,Dark,5,true);
            }
        }
        // The north end of the footbridge terminates on a sloping stone
        // apron, leaving a gap to Operagata for the asphalt shoulder.
        void Landing() const
        {
            const FVector A=P(-52.5,40.5,3.07),B=P(-34.,40.5,3.07);
            const FVector C=P(-34.,53.2,3.025),D=P(-52.5,53.2,3.025);
            const FVector Edge[]={A,B,C,D,A};
            for(int32 I=0;I<4;++I)
            {
                const FVector L=Edge[I],R=Edge[I+1];
                Geo.Quad(L-W*610.,R-W*610.,R,L,Steel);
                const FVector Out=FVector::CrossProduct((R-L).GetSafeNormal(),W)*2.;
                Geo.Quad(L-W*57.+Out,R-W*57.+Out,R+Out,L+Out,White);
            }
            for(int32 I=0;I<16;++I)
            {
                const double S=double(I)/16.,T=double(I+1)/16.;
                Geo.Quad(A+(B-A)*S,A+(B-A)*T,D+(C-D)*T,D+(C-D)*S,Paint(0xb8b5ad,.985+.015*std::cos(I*3.17)));
            }
        }
        // Reflecting pool in Operaallmenningen. Low contrast, irregular
        // surface facets and sun streaks are integrated into the static mesh.
        void Basin() const
        {
            const FVector A=P(-111.5,-17.8,3.01),B=P(-76.8,-17.8,3.01);
            const FVector C=P(-69.2,24.3,3.01),D=P(-111.5,24.3,3.01);
            constexpr int32 Rows=86,Cols=15;
            const auto Water=[&](int32 I,int32 J)
            {
                const double X=double(I)/Cols+((I==0||I==Cols)?0.:.026*std::sin(3.45*I+4.01*J));
                const double Y=double(J)/Rows+((J==0||J==Rows)?0.:.0038*std::cos(2.98*I+3.52*J));
                const FVector L=A+(D-A)*Y,R=B+(C-B)*Y;
                const double H=.67*std::sin(I*6.86+J*2.96)+.43*std::sin(I*8.12-J*3.31);
                return L+(R-L)*X+W*H;
            };
            for(int32 J=0;J<Rows;++J)
            {
                for(int32 I=0;I<Cols;++I)
                {
                    const double Wave=.91+.051*std::cos(I*.82+J*2.82)+.046*std::sin(2.1*I+J*4.03);
                    const double Ref=.5+.42*std::cos((I+J*.08)*.34)+.074*std::sin(I*.67+J*.43);
                    const FVector L=Water(I,J),R=Water(I+1,J),S=Water(I+1,J+1),T=Water(I,J+1);
                    const FColor Tone=DrivScenery::Mix(Paint(0x325768),Paint(0x698b92),Ref);
                    Geo.Tri(L,R,S,DrivScenery::Shade(Tone,Wave));
                    Geo.Tri(L,S,T,DrivScenery::Shade(Tone,Wave+.048*std::cos(I*8.9-J*2.5)));
                    if((I*71+J*13)%11==0)
                    {
                        const FVector O=(L+R+S+T)*.25+W*1.9;
                        Geo.Tri(O-U*52.,O+U*95.,O+V*5.,Paint(0x99aca8,Wave));
                    }
                }
            }
            const FVector Border[]={A,B,C,D,A};
            for(int32 I=0;I<4;++I)
            {
                const FVector L=Border[I],R=Border[I+1],Dir=(R-L).GetSafeNormal(),Out=FVector::CrossProduct(Dir,W);
                const double Size=(R-L).Size();
                for(int32 J=0;J<5;++J)
                {
                    const FVector Center=(L+R)*.5+Out*(23.+46.*J)+W*(1.7+J*1.84);
                    Geo.Box(Center,FVector(Size+J*79.,45.,11.),Paint(0xad9a81,.98+.04*std::sin(J*4.91)),Dir);
                }
            }
        }
        void Pavers(double X0,double X1,double Y0,double Y1,double H,int32 Count,FColor Tint) const
        {
            for(int32 I=0;I<Count;++I)
            {
                const double X=X0+(X1-X0)*I/Count,Xb=X0+(X1-X0)*(I+1)/Count;
                const double K=.973+.023*std::cos(I*4.52)+.018*std::sin(I*3.34);
                Geo.Quad(P(X,Y0,H),P(Xb,Y0,H),P(Xb,Y1,H),P(X,Y1,H),DrivScenery::Shade(Tint,K));
            }
        }
        void Paving() const
        {
            Pavers(-120.,-111.5,-20.,24.3,2.97,11,Stone);
            Pavers(-120.,34.,24.3,29.5,3.015,168,Paint(0xa5a099));
            Pavers(-120.,33.7,-21.75,-17.8,3.015,143,Paint(0xb2b2ab));
            Pavers(-69.2,34.,-17.8,24.3,3.014,98,Paint(0xa7a5a1));
            Geo.Tri(P(-76.8,-17.8,3.014),P(-69.2,-17.8,3.014),P(-69.2,24.3,3.014),Paint(0xaba79f));
            Geo.Box(P(-37.,-1.,2.78),FVector(16590.,5500.,27.),Stone,U);
            Geo.Box(P(-46.,34.7,2.78),FVector(16590.,1440.,24.),Steel,U);
            Pavers(-129.,40.,29.5,39.9,2.928,112,Paint(0x898986));
            Geo.Box(P(-47.,29.5,2.83),FVector(15400.,18.,37.),Steel,U);
            Geo.Box(P(-45.,39.9,2.83),FVector(16720.,18.,37.),Steel,U);
            Pavers(-129.,-52.5,39.9,48.,3.014,88,Paint(0xb7b3ab));
            Pavers(-34.,32.,39.9,48.,3.014,77,Paint(0xb7b3ab));
            Pavers(-52.5,-34.,39.9,40.5,3.035,19,Stone);
            // Quay retaining wall and slim granite capping.
            for(int32 I=0;I<2;++I)
            {
                const FVector A=P(I==0?-129.:-34.,47.88,1.25),B=P(I==0?-52.5:32.,47.88,1.25);
                Geo.Box((A+B)*.5,FVector((B-A).Size(),48.,350.),Steel,U);
                Geo.Box((A+B)*.5+W*154.,FVector((B-A).Size(),53.,47.),White,U);
            }
        }
        void Planter(double X,double Y,double Span,double Width) const
        {
            const FVector O=P(X,Y,3.26);
            Geo.Box(O,FVector(Span*100.,Width*100.,47.),Wood,U);
            Geo.Box(O+W*23.,FVector(Span*100.-28.,Width*100.-28.,7.),Paint(0x547040),U);
            for(int32 J=0;J<3;++J)
            {
                const FVector Base=O+U*((J-1)*Span*31.)+W*26.+V*std::sin(X+J*83.)*Width*23.;
                const FVector Top=Base+W*(387.+72.*std::sin(J+Y))+U*18.;
                Geo.Pole(Base,Top,8.,3.,Paint(0x685040),6);
                for(int32 K=0;K<11;++K)
                {
                    const double A=K*2.38+J;
                    const FVector Axis=U*std::cos(A)+V*std::sin(A);
                    const FVector Leaf=Top+Axis*(93.-7.*K)+W*(K*22.-132.);
                    Geo.Pole(Top+W*(K*14.-188.),Leaf,3.,1.4,Paint(0x645240),4);
                    constexpr int32 Seg=7;
                    for(int32 F=0;F<Seg;++F)
                    {
                        const auto Vertex=[&](int32 Q)
                        {
                            const double R=A+(Q%Seg)*6.283185307/Seg;
                            const double T=.5+.5*std::cos(12.46*R+X);
                            return Leaf+(U*std::cos(R)+V*std::sin(R))*(49.+28.*T)+W*std::sin(R*1.8)*29.;
                        };
                        const FVector L=Vertex(F),R=Vertex(F+1);
                        const FVector Cap=Leaf+W*(53.+K*1.9)-Axis*14.;
                        const FVector Middle=(L+R)*.5+Axis*(8.+6.*std::sin(A+F*3.));
                        const FColor Tone=Paint(K<5?0x557a41:0x80a653,.89+.17*std::cos(F*4.02+A));
                        Geo.Tri(L,Middle,Cap,Tone);
                        Geo.Tri(Middle,R,Cap,DrivScenery::Shade(Tone,1.12));
                        Geo.Tri(R,Middle,Leaf-W*40.,Paint(0x33512d,1.+K*.055));
                        Geo.Tri(Middle,L,Leaf-W*40.,Paint(0x375236,1.+K*.052));
                    }
                }
            }
        }
        void Street() const
        {
            Mast(-118.,41.5,3.,.47); Mast(-96.,41.5,3.,2.3);
            Mast(-73.,41.5,3.,1.1); Mast(-30.,45.,3.,.61);
            Mast(-28.,14.,3.,2.1); Mast(-62.,-8.,3.,1.83);
            Mast(-14.,42.,3.,2.39); Mast(7.,42.,3.,.61);
            Mast(28.,42.,3.,1.92);
            CycleParking(-20.,28.25,3.,9);
            CycleParking(4.,28.25,3.,9);
            CycleParking(-32.,4.8,3.,6);
            Seat(-106.,42.,3.); Seat(-84.,42.,3.);
            Seat(-16.,43.,3.); Seat(-22.,11.,3.);
            Seat(-8.,12.6,3.);
            Planter(-65.,5.,6.4,3.7); Planter(-60.,19.,7.5,3.2);
            Planter(-26.,23.,9.,3.7); Planter(-12.,5.,6.8,2.9);
        }
    };
    const FOperagataFurniture StreetProps(Batch);
    StreetProps.Paving();
    StreetProps.Basin();
    StreetProps.Landing();
    StreetProps.Street();
}
