// Kind 30. Map axes are north/east. A and B are the surveyed plan extents,
// yaw follows the long axis. Elevations and facade details are illustrative.
// All five landmarks share their existing cell's draw call and cull distance.
struct FMaridalenSite
{
    Batch& Mesh;
    const Prop& Site;
    V X,Y;
    FMaridalenSite(Batch& In,const Prop& Mark,double Length,double Depth)
        : Mesh(In),Site(Mark),X(Dir(Mark.Yaw)),Y(V::CrossProduct(Z,X))
    {
        if(Mark.A>0.)X*=Mark.A/Length;
        if(Mark.B>0.)Y*=Mark.B/Depth;
    }
    V At(double A,double B,double H) const {return Site.P+X*A+Y*B+Z*H;}
    void Block(double A,double B,double Base,double Width,double Depth,double Top,uint32 Paint)
    {
        Mesh.Box(At(A,B,(Base+Top)*.5),X*(Width*.5),Y*(Depth*.5),Z*((Top-Base)*.5),Col(Paint));
    }
    // Independent lettering in the building plane. Adjacent dots share a face.
    void Letters(const char* Word,V Mid,V Right,V Up,double Size,uint32 Paint)
    {
        static constexpr char Keys[]="ADEIKLMNOSTUV";
        static constexpr uint8 Ink[][7]={
            {14,17,17,31,17,17,17},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},
            {31,4,4,4,4,4,31},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
            {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
            {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
            {17,17,17,17,17,10,4}};
        int Count=0;
        while(Word[Count])++Count;
        for(int I=0;I<Count;++I){
            int G=0;
            while(Keys[G]&&Keys[G]!=Word[I])++G;
            if(!Keys[G])continue;
            for(int Row=0;Row<7;++Row){
                int Mask=Ink[G][Row];
                for(int K=0;K<5;){
                    if(!(Mask&(16>>K))){++K;continue;}
                    const int Start=K;
                    while(K<5&&(Mask&(16>>K)))++K;
                    V C=Mid+Right*((6.*I+(K+Start)*.5+.5-3.*Count)*Size)+Up*((3-Row)*Size);
                    Mesh.Panel(C,Up*(.515*Size),Right*((K-Start)*.51*Size),Col(Paint));
                }
            }
        }
    }

    void Museum()
    {
        // Red-brick wings, stepped river frontage, roof lanterns and the
        // screened glass foyer on the short end facing the parking area.
        constexpr uint32 Brick=0xaa4935,Shade=0x7c382c,Alu=0x989fa5,Glass=0x2a414b;
        auto Wing=[&](double A,double B,double W,double D,double H){
            Block(A,B,-7.,W,D,1.,0x77736c);
            Block(A,B,.94,W-.35,D-.35,H,Brick);
            Block(A,B,H-.33,W,D,H+.09,Alu);
            Block(A,B,H+.06,W-3.,D-3.,H+1.31,Glass);
            Block(A,B,H+1.28,W-2.54,D-2.54,H+1.67,0x7e878c);
            for(double S:{-1.,1.}){
                V O=At(A,B+S*(D*.5-.12),0.);
                Mesh.Panel(O+Z*3.31,X*(-S*(W*.5-.63)),Z*1.64,Col(Glass));
                for(int I=1;I<int(W/2.);++I){
                    V U=O+X*(2.*I-W*.5);
                    Mesh.Box(U+Z*3.31,X*.042,Y*.10,Z*1.66,Col(Alu));
                }
                for(double Base:{1.56,5.03})Mesh.Box(O+Z*Base,X*(W*.5-.56),Y*.11,Z*.067,Col(Alu));
            }
        };
        Wing(-10.,7.2,98.,35.6,10.7);
        Wing(-45.8,25.2,26.,8.,10.7);
        Wing(-23.,-20.,46.,19.7,12.9);
        Wing(39.,-20.,35.,19.4,9.4);
        for(int I=0;I<8;++I)Block(-44.+I*9.7,7.,12.3,5.9,20.,13.05,0x94a9ad);
        Block(47.9,-.8,-4.,17.,20.,9.22,Glass);
        Block(37.1,14.3,-6.,12.5,21.6,9.58,Brick);
        for(int I=0;I<6;++I){
            double T=9.9+I*2.56;
            Block(43.22,T,1.,.25,2.18,3.95,Glass);
            Block(43.22,T,5.29,.25,2.18,7.75,Glass);
            Block(43.28,T,4.01,.56,2.45,4.25,Alu);
        }
        for(int I=0;I<=23;++I){
            double T=I*.89;
            Block(56.48,-10.8+T,.1,.44,.126,9.48,Alu);
        }
        for(int I=0;I<4;++I){
            double U=-9.9-I*5.25;
            Block(56.56,U,.1,.66,4.57,7.75,0x715046);
            Block(56.91,U,.1,.04,4.29,3.07,Glass);
            Block(56.92,U,5.58,.04,4.12,7.61,Glass);
            for(int J=-1;J<=1;++J)Block(57.,U+J*1.08,5.51,.08,.069,7.63,Alu);
            Block(57.11,U-2.58,-.24,1.8,.71,7.8,Brick);
            Block(57.15,U-2.58,.5,1.76,.8,7.6,Shade);
        }
        Block(57.09,-18.1,7.66,2.07,21.96,8.05,Brick);
        Block(58.,-3.38,-.5,5.,5.7,13.3,Glass);
        Block(58.,-3.38,3.68,5.16,5.88,13.,0xc31824);
        Block(59.73,-3.38,3.3,6.18,6.7,3.58,Alu);
        for(int I=-2;I<=2;++I)Block(60.54,-3.38+I*1.34,-.45,.14,.107,3.33,Alu);
        Letters("TEKNISK",At(60.62,-3.38,8.6),-Y,Z,.123,0xfff8ee);
        Letters("MUSEUM",At(60.62,-3.38,7.19),-Y,Z,.123,0xfff8ee);
        Letters("TEKNISK MUSEUM",At(-22.,-29.84,9.1),-X,Z,.267,0x332f32);
    }

    void Chapel()
    {
        constexpr uint32 Snow=0xf2f0df,Trim=0xe1ddca,Roof=0x466965,Stone=0x635e57;
        Block(.42,0.,-2.4,16.55,10.38,.47,Stone);
        Block(.42,0.,.46,16.47,10.33,5.52,Snow);
        Block(7.44,0.,-1.9,6.33,12.29,5.34,Trim);
        for(double S:{-1.,1.}){
            Mesh.Box(At(7.44,6.145*S,.11),X*3.17,Y*.075,Z*.31,Col(Stone));
            for(int J=0;J<15;++J)Mesh.Box(At(4.46+.423*J,6.15*S,2.83),X*.029,Y*.031,Z*2.44,Col(Snow));
            for(double Along:{6.13,8.81}){
                V C=At(Along,6.21*S,2.97);
                Mesh.Panel(C,X*(-S*.77),Z*1.13,Col(Snow));
                Mesh.Panel(C+Y*(S*.035),X*(-S*.63),Z*.99,Col(0x303f41));
                Mesh.Box(C+Y*(S*.049),X*.036,Y*.046,Z*.99,Col(Snow));
                Mesh.Box(C+Y*(S*.049)+Z*.31,X*.63,Y*.046,Z*.043,Col(Snow));
            }
            V Ridge=At(.32,0.,8.51),Edge=At(.32,S*5.65,5.52),Span=X*(8.59*S);
            Mesh.Quad(Edge+Span,Edge-Span,Ridge-Span,Ridge+Span,Col(Roof));
            Mesh.Box(Edge,X*8.59,Y*.12,Z*.16,Col(Trim));
            V End=At(.42+8.235*S,0.,5.52);
            Mesh.Tri(End-Y*(5.165*S),End+Y*(5.165*S),End+Z*3.,Col(Snow));
            for(int I=0;I<31;++I)Mesh.Box(At(-7.58+.387*I,5.167*S,2.94),X*.025,Y*.032,Z*2.43,Col(Trim));
            for(int I=0;I<3;++I){
                V H=At(-5.75+I*3.94,5.23*S,3.51);
                Mesh.Panel(H,X*(-.89*S),Z*1.31,Col(0xbdb8a5));
                Mesh.Panel(H+Y*(.027*S),X*(-.77*S),Z*1.19,Col(0x384845));
                for(double K:{-.36,.36})Mesh.Box(H+X*K+Y*(.045*S),X*.037,Y*.045,Z*1.19,Col(Snow));
                Mesh.Box(H+Z*.49+Y*(.045*S),X*.77,Y*.046,Z*.048,Col(Snow));
                Mesh.Box(H-Z*1.31,X*.92,Y*.17,Z*.069,Col(Trim));
            }
            V E=At(7.44,S*6.49,5.31),Peak=At(7.44,0.,7.3),D=X*(3.46*S);
            Mesh.Quad(E+D,E-D,Peak-D,Peak+D,Col(Roof));
            V G=At(7.44+3.165*S,0.,5.34);
            Mesh.Tri(G-Y*(6.145*S),G+Y*(6.145*S),G+Z*1.94,Col(Trim));
        }
        Block(-8.71,0.,-1.54,3.88,4.08,.44,Stone);
        Block(-8.71,0.,.41,3.84,4.,10.51,Snow);
        Block(-8.71,0.,9.91,4.09,4.19,10.12,Trim);
        Block(-8.71,0.,10.49,4.48,4.5,10.76,Snow);
        for(int I=-4;I<=4;++I)Block(-10.64,.439*I,.44,.09,.06,9.9,Trim);
        for(int J=0;J<4;++J)Block(-10.63-J*.314,0.,-1.,.39,2.4,.36-J*.115,Stone);
        for(double S:{-1.,1.}){
            Block(-10.51,1.96*S,.12,.26,.19,9.9,Trim);
            Mesh.Pole(At(-11.66,S*1.13,.02),At(-11.66,S*1.13,.92),.032,.029,Col(Stone));
            Mesh.Pole(At(-11.66,S*1.13,.92),At(-10.57,S*1.13,1.31),.041,.041,Col(Stone));
            Mesh.Panel(At(-8.5,2.04*S,2.47),X*(-.33*S),Z*.57,Col(0x384845));
            Mesh.Box(At(-8.5,2.06*S,2.47),X*.036,Y*.035,Z*.57,Col(Trim));
            Mesh.Box(At(-8.5,2.06*S,2.47),X*.33,Y*.035,Z*.046,Col(Trim));
        }
        Block(-10.66,0.,.33,.2,2.2,3.35,0x85352e);
        Block(-10.76,0.,.33,.055,.047,3.35,Stone);
        Block(-10.41,0.,3.34,.93,2.57,3.68,Roof);
        V Peak=At(-8.71,0.,13.35);
        for(int I=0;I<4;++I){
            V O=Dir(Site.Yaw+I*UE_TWO_PI*.25),R=V::CrossProduct(Z,O),T=At(-8.71,0.,10.75);
            Mesh.Tri(T+O*2.32-R*2.32,T+O*2.32+R*2.32,Peak,Col(Roof));
            for(int J=-2;J<=2;++J)Mesh.Panel(T+O*2.034-Z*1.21+R*(.324*J),R*.103,Z*.26,Col(Stone));
        }
        Mesh.Pole(Peak,Peak+Z*1.58,.052,.033,Col(0x8f742e));
        Mesh.Pole(Peak+Z*1.15-Y*.43,Peak+Z*1.15+Y*.43,.043,.043,Col(0xa28430));
    }

    void Ruin()
    {
        // St. Margaret's. The high masonry survives at the west and south,
        // with two through-portals, one narrow window and a lower east choir.
        const Tint Mortar=Col(0x756c5d),Cap=Col(0x514d43);
        FRandomStream Pattern(1842);
        auto Wall=[&](V A,V B,double Top,double Bottom=0.){
            const V U=(B-A).GetSafeNormal(),R=V::CrossProduct(Z,U);
            const double L=(B-A).Size(),Foot=Bottom==0.?-1.1:Bottom;
            const V Mid=(A+B)*.5;
            Mesh.Box(Mid+Z*((Foot+Top)*.5),U*(L*.5),R*.506,Z*((Top-Foot)*.5),Mortar);
            Mesh.Box(Mid+Z*Top,U*(L*.5+.018),R*.534,Z*.041,Cap);
            for(double H=Bottom;H<Top-.05;){
                const double J=FMath::Min(Top,H+.205+Pattern.FRand()*.194);
                for(double D=0.;D<L-.056;){
                    const double E=FMath::Min(L,D+.316+Pattern.FRand()*.51);
                    V C=A+U*((D+E)*.5)+Z*((H+J)*.5);
                    for(double S:{-1.,1.}){
                        const uint32 Tones[]={0xa58b6e,0x82796a,0x948979,0x806e52,0x796151,0x93826e};
                        Mesh.Panel(C+R*(S*(.519+.044*Pattern.FRand())),U*(-S*((E-D)*.5-.014)),
                                   Z*((J-H)*.5-.017),Col(Tones[Pattern.RandRange(0,5)],.8+Pattern.FRand()*.35));
                    }
                    D=E;
                }
                H=J;
            }
        };
        auto Arch=[&](V C,V U,double Radius,double Spring,double Top){
            const V D=V::CrossProduct(Z,U)*.536;
            const Tint Brick=Col(0x8f5440);
            auto Rim=[&](int I){double T=I*UE_TWO_PI/24.;return C+U*(Radius*std::cos(T))+Z*(Spring+Radius*std::sin(T));};
            for(int I=0;I<12;++I){
                const V A=Rim(I),B=Rim(I+1),Q=A+Z*(Top+C.Z-A.Z),R=B+Z*(Top+C.Z-B.Z);
                Mesh.Quad(A-D,B-D,B+D,A+D,Brick);
                Mesh.Quad(Q-D,Q+D,R+D,R-D,Cap);
                Mesh.Quad(A-D,Q-D,R-D,B-D,Mortar);
                Mesh.Quad(A+D,B+D,R+D,Q+D,Mortar);
                for(double S:{-1.,1.}){
                    V A1=A+D*(S*1.02),B1=B+D*(S*1.02),O=C+D*(S*1.02)+Z*Spring;
                    V A2=A1+(A1-O)*.32,B2=B1+(B1-O)*.32;
                    Tint BrickFace=Col(0xb06e51,.81+.3*Pattern.FRand());
                    if(S>0.) Mesh.Quad(A1,B1,B2,A2,BrickFace);
                    else Mesh.Quad(A2,B2,B1,A1,BrickFace);
                }
            }
        };
        auto W=[&](double T){return At(-10.7,T,0.);};
        auto S=[&](double T){return At(T,4.79,0.);};
        Wall(W(-5.29),W(-3.73),3.26); Wall(W(-3.73),W(-1.9),3.58); Wall(W(-1.9),W(-.77),3.72);
        Arch(W(0.),Y.GetSafeNormal(),.77,1.97,3.72);
        Wall(W(.77),W(2.84),3.88); Wall(W(2.84),W(5.31),4.14);
        Wall(S(-10.19),S(-7.61),4.06); Wall(S(-7.61),S(-6.81),3.9,0.);
        Wall(S(-6.81),S(-6.09),2.);
        Arch(S(-6.45),X.GetSafeNormal(),.36,2.83,3.9);
        Wall(S(-6.09),S(-3.92),3.92);
        Arch(S(-3.25),X.GetSafeNormal(),.67,2.06,3.48);
        Wall(S(-2.58),S(-1.36),3.32);Wall(S(-1.36),S(-.12),2.51);
        Wall(S(-.12),S(1.84),1.55);Wall(S(1.84),S(4.82),.88);
        Wall(At(-10.18,-4.79,0.),At(4.82,-4.79,0.),.91);
        for(double K:{-1.,1.}){
            Wall(At(4.28,1.46*K,0.),At(4.28,4.26*K,0.),.91);
            Wall(At(4.8,2.71*K,0.),At(10.73,2.71*K,0.),.87);
        }
        Wall(At(10.73,-3.22,0.),At(10.73,3.22,0.),.95);
    }

    void Hammeren()
    {
        // Smooth ochre masonry over natural stone. The lower garage wing
        // faces the downstream end of the hydroelectric station.
        constexpr uint32 Pale=0xe7c477,Trim=0xf0e0bc,Metal=0x4b5154;
        Block(0.,0.,-5.,39.,15.,.62,0x696760);
        auto Hall=[&](double A,double W,double D,double H){
            Block(A,0.,.52,W,D,H,Pale);
            Block(A,0.,H-.92,W+.26,D+.23,H-.68,Trim);
            Block(A,0.,H,W+.27,D+.24,H+.16,Metal);
            for(double S:{-1.,1.}){
                for(int I=0;I<int(W/4.1);++I){
                    V C=At(A-W*.5+2.35+I*4.1,S*(D*.5+.06),H*.56);
                    Mesh.Panel(C,X*(-1.09*S),Z*(H*.199),Col(Trim));
                    Mesh.Panel(C+Y*(.033*S),X*(-.91*S),Z*(H*.187),Col(0x39444b));
                    Mesh.Box(C+Y*(.054*S),X*.047,Y*.05,Z*(H*.186),Col(Metal));
                    Mesh.Box(C+Y*(.054*S),X*.91,Y*.05,Z*.046,Col(Metal));
                }
            }
        };
        Hall(13.25,12.46,15.05,13.15);Hall(-1.78,17.62,14.57,10.15);Hall(-15.,8.85,14.82,4.91);
        Block(-19.48,2.,.03,.17,4.63,3.74,0x81372c);
        Block(-19.46,-2.65,.04,.22,1.47,2.64,0x623727);
        for(int I=-2;I<=2;++I)Block(-19.58,2.+I*.8,.03,.058,.044,3.65,0x4e312c);
        for(int I=-1;I<=1;++I){
            V P=At(10.,I*3.4,13.33);
            Mesh.Pole(P,P+Z*1.23,.19,.14,Col(Metal),9);
            for(int J=0;J<5;++J)Mesh.Pole(P+Z*(.33+J*.16),P+Z*(.41+J*.16),.32,.15,Col(0x575448),7);
        }
    }

    void Stadium()
    {
        // Continuous rounded corners follow the stadium envelope. Stair towers
        // are separate from the recessed glazing on both long elevations.
        constexpr uint32 Slate=0x343d48,Shell=0xebe7d8,Scarlet=0xc52034;
        auto Point=[&](int I,double Radius,double H){
            int K=I%48,Q=K/12;
            double T=(Q+(K%12)/11.)*(UE_TWO_PI*.25);
            double U=(Q==0||Q==3)?51.3:-51.3,W=Q<2?32.7:-32.7;
            return At(U+Radius*std::cos(T),W+Radius*std::sin(T),H);
        };
        for(int I=0;I<48;++I){
            auto Skin=[&](double R1,double H1,double R2,double H2,Tint Colour){
                Mesh.Quad(Point(I,R1,H1),Point(I+1,R1,H1),Point(I+1,R2,H2),Point(I,R2,H2),Colour);
            };
            Skin(42.8,-4.,42.8,4.83,Col(0x565a60));
            Skin(42.8,4.83,45.5,5.33,Col(0x303138));
            Skin(45.5,5.33,45.5,5.77,Col(Scarlet));
            Skin(45.5,5.77,44.9,6.26,Col(Slate));
            for(int Tier=0;Tier<4;++Tier){
                double H=6.26+Tier*3.61;
                Skin(44.9,H,44.9,H+2.22,Col(0x527084,.76+.21*std::cos(I*.43+Tier*.79)));
                Skin(44.9,H+2.22,44.9,H+3.61,Col(Slate));
            }
            Skin(44.9,20.7,45.13,21.17,Col(0x70767a));
            Skin(45.13,21.17,45.13,23.03,Col(0x3c424a));
            Skin(45.13,23.03,9.5,24.8,Col(0xbfc5ca));
            Skin(9.5,24.8,9.5,23.72,Col(0x737980));
            Skin(9.5,23.72,44.7,21.44,Col(0x46464a));
            Skin(41.,18.45,24.,10.3,Col(I/12==0?Scarlet:0x315b98));
            Skin(24.,10.3,22.,9.45,Col(Shell));
            Skin(22.,9.45,9.,1.43,Col(0x274e8d));
            const V A=Point(I,45.06,0.),B=Point(I+1,45.06,0.);
            const int Bays=FMath::Max(1,int((A-B).Size()/2.36));
            for(int J=0;J<Bays;++J){
                V C=A+(B-A)*(double(J)/Bays);
                Mesh.Pole(C+Z*6.13,C+Z*20.7,.097,.095,Col(0x292f35),4);
            }
            Mesh.Pole(Point(I,44.91,23.15),Point(I,9.41,24.97),.151,.147,Col(Shell),5);
            Mesh.Pole(Point(I,43.21,-1.7),Point(I,43.21,5.24),.38,.33,Col(0xb0b1ad),6);
        }
        for(double S:{-1.,1.}){
            for(double End:{-1.,1.}){
                double U=End*47.6;
                Block(U,74.95*S,-3.,14.7,5.64,23.66,0x242c37);
                for(int I=0;I<=5;++I){
                    double H=I*4.52;
                    Block(U,76.99*S,H-.24,14.68,3.63,H+.18,0x949397);
                    if(I<5)Block(U,78.31*S,H+.19,14.31,.45,H+1.28,Slate);
                }
                for(double K:{-1.,1.}){
                    double D=U+8.33*K;
                    Block(D,76.84*S,-3.1,3.87,4.18,25.92,Shell);
                    Block(D-1.77*K,79.02*S,-.21,.36,.29,25.94,Scarlet);
                    Block(D,76.84*S,25.89,4.01,4.24,26.23,Slate);
                }
                V Right=X*S;
                Letters("ULLEVAAL STADION",At(U-8.33*S,79.01*S,16.95),-Z,Right,.158,0x1f2e3b);
                V Banner=At(U,78.91*S,13.58);
                Mesh.Panel(Banner,Right*(-5.19),Z*6.7,Col(Scarlet));
                // Blue cross and white piping.
                Mesh.Panel(Banner+Y*(.048*S),-Right*3.92,Z*1.05,Col(Shell));
                Mesh.Panel(Banner+Y*(.048*S)-Right*.87,-Right*1.04,Z*2.61,Col(Shell));
                Mesh.Panel(Banner+Y*(.099*S),-Right*3.92,Z*.49,Col(0x19304b));
                Mesh.Panel(Banner+Y*(.099*S)-Right*.87,-Right*.49,Z*2.61,Col(0x19304b));
            }
            for(int I=-4;I<=4;++I){
                V Door=At(I*7.91,75.57*S,2.42);
                Mesh.Panel(Door,X*(-3.66*S),Z*2.18,Col(0x283945));
                Mesh.Panel(Door+Y*(.063*S),X*(-.08*S),Z*2.18,Col(0x9fa5a4));
                Mesh.Panel(Door+Y*(.07*S)+Z*.92,X*(-3.66*S),Z*.062,Col(0x9fa5a4));
            }
        }
        Mesh.Panel(At(0.,0.,1.08),X*60.,Y*41.9,Col(0x436b40));
        for(int I=-4;I<=4;I+=2)Mesh.Panel(At(I*11.68,0.,1.09),X*5.83,Y*34.,Col(0x547736));
        for(double S:{-1.,1.}){
            Mesh.Panel(At(0.,34.*S,1.12),X*52.6,Y*.094,Col(Shell));
            Mesh.Panel(At(52.5*S,0.,1.12),X*.094,Y*34.,Col(Shell));
        }
        Mesh.Panel(At(0.,0.,1.12),X*.094,Y*34.,Col(Shell));
    }
};

static void MaridalenArt(Batch& B,const Prop& A)
{
    if(A.Label==TEXT("MUSEUM"))FMaridalenSite(B,A,126.,60.).Museum();
    else if(A.Label==TEXT("CHAPEL"))FMaridalenSite(B,A,21.8,13.1).Chapel();
    else if(A.Label==TEXT("RUIN"))FMaridalenSite(B,A,22.5,10.7).Ruin();
    else if(A.Label==TEXT("HAMMEREN"))FMaridalenSite(B,A,39.6,15.5).Hammeren();
    else if(A.Label==TEXT("STADIUM"))FMaridalenSite(B,A,196.5,159.).Stadium();
}
