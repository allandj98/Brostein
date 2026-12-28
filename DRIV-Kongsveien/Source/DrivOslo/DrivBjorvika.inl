// Included after creation of Batch in BuildDrivScenery.
// Two bespoke Bjørvika landmarks. Horizontal anchors are OSM building
// centres (Mapcarta). Library's set-out is aligned with Operagata. The
// facade rhythm and floor layouts are original, simplified interpretations.
{
    using DrivScenery::Paint;
    using DrivScenery::Mix;
    using DrivScenery::Shade;
    struct FQuaysideLandmarks
    {
        DrivScenery::FBatch& Geo;
        const FVector Sky=FVector(0.,0.,1.);
        const FVector Library=FVector(77.,145.,2.6);
        const FVector LocalX=FVector(-.43051,.902586,0.);
        const FVector LocalY=FVector(-.902586,-.43051,0.);
        const FVector Museum=FVector(-254.,294.4,2.5);
        const FVector TowerX=FVector(.902586,.43051,0.);
        const FVector TowerY=FVector(-.43051,.902586,0.);
        const FColor Iron=Paint(0x263646),Rib=Paint(0xd7e0dc),White=Paint(0xedefe9);
        const FColor Glass=Paint(0x48717f),Blue=Paint(0x7797a2),SkyTint=Paint(0xaac0c6);
        const FColor Steel=Paint(0x89979b),Warm=Paint(0xd7ae7b),Eaves=Paint(0xa7aba6);
        explicit FQuaysideLandmarks(DrivScenery::FBatch& Input):Geo(Input){}
        FVector P(double X,double Y,double H=0.) const{return (Library+LocalX*X+LocalY*Y+Sky*H)*100.;}
        FVector M(double X,double Y,double H=0.) const{return (Museum+TowerX*X+TowerY*Y+Sky*H)*100.;}
        static FVector L(const FVector& A,const FVector& B,double S){return A+(B-A)*S;}
        void Metal(FVector A,FVector B,double W,double H,FColor Colour) const
        {
            Geo.Box((A+B)*.5,FVector((B-A).Size(),W,H),Colour,(B-A).GetSafeNormal());
        }
        // Lamp dots, café windows, curtain-wall fins and stepped overhang.
        void LibraryBay(FVector A,FVector B,double Low,double High,int32 Floor,int32 Wall) const
        {
            const FVector U=(B-A).GetSafeNormal(),N=FVector::CrossProduct(U,Sky);
            const double Size=(B-A).Size(),Height=(High-Low)*100.;
            const int32 Count=FMath::Max(1,int32(Size/135.));
            const FVector V=Sky*Height;
            A=A+Sky*(Low*100.);B=B+Sky*(Low*100.);
            for(int32 I=0;I<Count;++I)
            {
                const double S=double(I)/Count,T=double(I+1)/Count;
                const double Reflect=.5+.5*std::cos(9.*S+Floor*.66+Wall*3.1);
                const double Flicker=.5+.5*std::sin(I*1.89+Floor*2.96);
                const bool Open=Floor==0 || (Floor==1 && Wall==1 && S<.75)
                    || (Floor<4 && Wall==3 && S>.47 && S<.68)
                    || (Floor==3 && Wall==0 && S<.17);
                const FVector Left=L(A,B,S),Right=L(A,B,T);
                const FColor Tint=Open?Mix(Iron,Blue,.24+.36*Reflect+.14*Flicker):
                    Mix(Steel,SkyTint,.18+.59*Reflect+.22*Flicker);
                const FColor C=(Open && Flicker>.88)?Mix(Tint,Warm,.48):Tint;
                Geo.Quad(Left,Right,Right+V,Left+V,C);
                if(Open)
                {
                    Geo.Quad(Left+V*.63+N,Right+V*.63+N,Right+V+N,Left+V+N,Shade(C,1.15));
                    Geo.Quad(Left+N*2.,Left+N*2.+U*8.,Left+N*2.+U*8.+V,Left+N*2.+V,Steel);
                }
                else
                {
                    // The fins project 26 cm. Both side faces remain visible
                    // from the steep approach on Dronning Eufemias gate.
                    const FVector J=Left+N*27.,K=J+U*37.;
                    const FColor Tint2=Shade(White,.955+.04*Flicker);
                    Geo.Quad(J,K,K+V,J+V,Tint2);
                    Geo.Quad(Left,J,J+V,Left+V,Shade(Tint2,.81));
                    Geo.Quad(K,Left+U*37.,Left+U*37.+V,K+V,Rib);
                    const FVector G=Right-U*11.+N*2.;
                    Geo.Quad(G,G+U*11.,G+U*11.+V,G+V,Rib);
                }
            }
            Metal(A+V-Sky*11.,B+V-Sky*11.,59.,22.,Floor==0?Iron:Rib);
            Metal(A+Sky*6.,B+Sky*6.,49.,12.,Steel);
            if(Floor!=0)
            {
                for(int32 K=1;K<=2;++K)
                {
                    const FVector Delta=Sky*(Height*K/3.)+N*28.;
                    Geo.Quad(A+Delta,B+Delta,B+Delta+Sky*4.,A+Delta+Sky*4.,Eaves);
                }
            }
        }
        // Narrow geometric letters on the dark fascia at the west entrance.
        void Sign(FVector O,FVector Axis,double Scale) const
        {
            const FVector Normal=FVector::CrossProduct(Axis,Sky);
            Geo.Box(O,FVector(1220.*Scale,33.,138.*Scale),Iron,Axis);
            const char* Glyphs[]={"06 01 15 57 76","20 06 68 35","17 02 68","20 06 68","06 35 28","60 04 42 28","61 18 35","60 08 82"};
            for(int32 G=0;G<8;++G)
            {
                const auto Point=[&](int32 K)
                {return O+Axis*((G-3.5)*119.+(K%3-1)*32.)*Scale+Sky*((1-K/3)*43.*Scale)+Normal*19.;};
                for(const char* E=Glyphs[G];*E;)
                {
                    const FVector A=Point(E[0]-'0'),B=Point(E[1]-'0');
                    const FVector T=FVector::CrossProduct(Normal,B-A).GetSafeNormal()*(5.2*Scale);
                    Geo.Quad(A-T,B-T,B+T,A+T,White);
                    E+=2;
                    if(*E==' ') ++E;
                }
            }
        }
        void Deichman() const
        {
            // Five storeys with a clipped western plan. The upper floor
            // extends about 18 m beyond the lower hall at the corner.
            const FVector A=P(-34.1,-19.),B=P(32.8,-19.);
            const FVector C=P(32.8,26.3),D=P(-19.7,26.3),E=P(-39.1,-11.);
            const FVector F=P(-3.,26.3),G=P(-3.,10.8);
            const FVector Lower[]={A,B,C,F,G,E,A};
            const FVector Upper[]={A,B,C,D,E,A};
            const double H[]={-4.,4.85,10.75,16.3,21.2,31.6};
            for(int32 Floor=0;Floor<4;++Floor)
            {
                for(int32 I=0;I<6;++I)
                    LibraryBay(Lower[I],Lower[I+1],H[Floor],H[Floor+1],Floor,I);
            }
            for(int32 I=0;I<5;++I)
            {
                LibraryBay(Upper[I],Upper[I+1],H[4],H[5],4,I);
                const FVector Z=Sky*(100.*H[5]);
                Geo.Tri(Upper[I]+Z,Upper[I+1]+Z,P(1.,2.,H[5]),Paint(0x849799));
            }
            // Folded underside of the cantilever. Every fin has a shaded
            // riser and an actual down-facing soffit visible from below.
            constexpr int32 Steps=10;
            for(int32 I=0;I<Steps;++I)
            {
                const double S=double(I)/Steps,T=double(I+1)/Steps;
                const FVector V=L(E,D,S),W=L(E,D,T),X=L(E,G,T),Y=L(E,G,S);
                const FVector Depth=Sky*(2120.-I*13.);
                Geo.Tri(V+Depth,W+Depth,X+Depth,Eaves);
                if(I>0) Geo.Tri(V+Depth,X+Depth,Y+Depth,Eaves);
                if(I>0) Geo.Quad(V+Depth,Y+Depth,Y+Depth+Sky*13.,V+Depth+Sky*13.,Steel);
                if(I>0) Geo.Quad(W+Depth,V+Depth,V+Sky*2120.,W+Sky*2120.,Rib);
            }
            const FVector Z=Sky*2003.;
            Geo.Tri(D+Z,F+Z,G+Z,Eaves);
            Geo.Quad(F+Z,D+Z,D+Sky*2120.,F+Sky*2120.,Rib);
            // Café and its elevated terrace facing the opera.
            const FVector J=P(-19.7,18.5),K=P(-3.,18.5);
            LibraryBay(F,D,-3.,4.3,0,1);
            LibraryBay(D,J,-3.,4.3,0,1);
            LibraryBay(J,K,-3.,4.3,0,1);
            Geo.Box(P(-11.35,22.4,4.36),FVector(1690.,810.,27.),Rib,LocalX);
            for(int32 I=0;I<=12;++I)
                Geo.Box(P(-19.46+I*1.35,26.1,5.02),FVector(4.,4.,112.),Steel,LocalX);
            Metal(P(-19.46,26.1,5.57),P(-3.25,26.1,5.57),7.,6.,Iron);
            for(int32 I=0;I<4;++I)
            {
                const double X=-17.4+I*3.9;
                Geo.Pole(P(X,23.,4.5),P(X,23.,5.27),5.,5.,Steel,6);
                Geo.Pole(P(X,23.,5.27),P(X,23.,5.35),60.,60.,Warm,9,true);
                for(int32 Q=-1;Q<2;Q+=2)
                    Geo.Box(P(X+Q*.88,23.,4.81),FVector(49.,68.,56.),Paint(0x905e3e),LocalX);
            }
            const FVector Gate=(E-G).GetSafeNormal(),Out=FVector::CrossProduct(Gate,Sky);
            Sign(G+Gate*525.+Out*35.+Sky*393.,Gate,.63);
            Sign(P(14.8,26.55,3.88),LocalX*(-1.),.62);
            for(int32 I=0;I<3;++I)
            {
                const FVector Center=I==0?P(-9.,-9.,31.67):I==1?P(13.,-6.,31.67):P(4.,9.,31.67);
                Geo.Pole(Center,Center+Sky*80.,483.,443.,Rib,6);
                Geo.Pole(Center+Sky*80.,Center+Sky*114.,443.,428.,Blue,6,true);
            }
        }
        // MUNCH. Actual cladding folds rather than horizontal decal strips.
        // Each awning band projects in front of the attenuated lower face.
        void Silver(FVector A,FVector B,FVector D,FVector C,int32 Rows) const
        {
            const FVector Out=FVector::CrossProduct((B-A).GetSafeNormal(),Sky);
            const int32 Count=FMath::Max(2,int32((B-A).Size()/1050.));
            for(int32 I=0;I<Rows;++I)
            {
                const double S=double(I)/Rows,T=double(I+1)/Rows,U=S*.41+T*.59;
                const FVector A0=L(A,D,S),B0=L(B,C,S),A1=L(A,D,T),B1=L(B,C,T);
                const FVector J=L(A,D,U)+Out*21.,K=L(B,C,U)+Out*21.;
                for(int32 Q=0;Q<Count;++Q)
                {
                    const double M0=double(Q)/Count,M1=double(Q+1)/Count;
                    const double R=.97+.033*std::sin(I*2.33+Q*3.4)+.069*std::cos(.57*I+.89*Q);
                    Geo.Quad(L(A0,B0,M0),L(A0,B0,M1),L(J,K,M1),L(J,K,M0),Shade(Eaves,.94*R));
                    Geo.Quad(L(J,K,M0),L(J,K,M1),L(A1,B1,M1),L(A1,B1,M0),Shade(Rib,R));
                }
            }
        }
        void Lookout(FVector A,FVector B,FVector D,FVector C,int32 Rows) const
        {
            const FVector U=(B-A).GetSafeNormal(),N=FVector::CrossProduct(U,Sky);
            const int32 Count=FMath::Max(3,int32((B-A).Size()/176.));
            for(int32 K=0;K<Count;++K)
            {
                const double S=double(K)/Count,T=double(K+1)/Count;
                const FVector A0=L(A,B,S),B0=L(A,B,T),A1=L(D,C,S),B1=L(D,C,T);
                const double W=.5+.5*std::sin(3.9*K);
                const FColor Tint=Mix(Paint(0x142d3c),Paint(0x446774),.56*W+.31);
                for(int32 I=0;I<Rows;++I)
                {
                    const double V=double(I)/Rows,F=double(I+1)/Rows;
                    const FColor G=(I==Rows-1 && W<.52)?Mix(Tint,Warm,.61):Shade(Tint,.85+.16*std::sin(I*1.93));
                    Geo.Quad(L(A0,A1,V),L(B0,B1,V),L(B0,B1,F),L(A0,A1,F),G);
                }
                Geo.Quad(A0+N*3.,A0+N*3.+U*9.,A1+N*3.+U*9.,A1+N*3.,Steel);
            }
            for(int32 J=1;J<Rows;++J)
            {
                const double S=double(J)/Rows;
                Metal(L(A,D,S)+N*5.,L(B,C,S)+N*5.,22.,J%2==0?29.:10.,J%2==0?Iron:Steel);
            }
            Metal(D+N*20.,C+N*20.,85.,62.,Rib);
        }
        void Munch() const
        {
            // Height 60 m. The museum guide and facade engineer document a
            // 20 degree inclination from about level +40 and a 7 m lean.
            const FVector Low[]={M(-44.9,-22.2),M(42.1,-30.3),M(41.9,22.8),M(-44.7,22.8),M(-44.9,-22.2)};
            const FVector Podium=Sky*1370.,Glazing=Sky*446.;
            for(int32 I=0;I<4;++I)
            {
                const FVector A=Low[I],B=Low[I+1];
                Geo.Quad(A-Sky*670.,B-Sky*670.,B,A,Iron);
                Lookout(A,B,A+Glazing,B+Glazing,2);
                Silver(A+Glazing,B+Glazing,A+Podium,B+Podium,10);
            }
            Geo.Quad(Low[0]+Podium,Low[1]+Podium,Low[2]+Podium,Low[3]+Podium,Paint(0x808950));
            const FVector Foot[]={M(-44.7,-3.5),M(23.,-3.5),M(23.,22.8),M(-44.7,22.8),M(-44.7,-3.5)};
            const FVector Bend=Sky*4000.,Lean=Sky*5930.-TowerY*698.;
            for(int32 I=0;I<4;++I)
            {
                const FVector A=Foot[I],B=Foot[I+1];
                Silver(A+Podium,B+Podium,A+Bend,B+Bend,27);
                FVector V=A+Bend,W=B+Bend,X=A+Lean,Y=B+Lean;
                if(I==0)
                    Lookout(V,W,X,Y,6);
                else if(I==1)
                {
                    Lookout(V,L(V,W,.31),X,L(X,Y,.31),6);
                    Silver(L(V,W,.31),W,L(X,Y,.31),Y,20);
                }
                else if(I==3)
                {
                    Silver(V,L(V,W,.69),X,L(X,Y,.69),20);
                    Lookout(L(V,W,.69),W,L(X,Y,.69),Y,6);
                }
                else
                {
                    const FVector L0=L(V,X,.69),L1=L(W,Y,.69);
                    Silver(V,W,L0,L1,14);
                    Silver(L0,L(L0,L1,.61),X,L(X,Y,.61),6);
                    Lookout(L(L0,L1,.61),L1,L(X,Y,.61),Y,2);
                }
                Metal(X+Sky*25.,Y+Sky*25.,65.,80.,Rib);
            }
            Geo.Quad(Foot[0]+Lean,Foot[1]+Lean,Foot[2]+Lean,Foot[3]+Lean,Paint(0x47505a));
            Geo.Box(M(-8.7,6.,59.7),FVector(5500.,1475.,73.),Rib,TowerX);
            for(int32 K=0;K<9;++K)
            {
                const double X=-30.+5.75*K;
                Geo.Box(M(X,6.,60.3),FVector(254.,926.,54.),Steel,TowerX);
                Geo.Box(M(X,-4.6,14.1),FVector(562.,432.,67.),Glass,TowerX);
            }
            // Roof light cones and canal edge.
            for(int32 K=0;K<4;++K)
                Geo.Pole(M(-36.+K*14.,-11.,13.7),M(-36.+K*14.,-11.,14.25),138.,125.,Steel,9,true);
            const FVector Edge0=M(-44.8,-25.9,-.75),Edge1=M(42.1,-34.,-.75);
            Metal(Edge0,Edge1,915.,145.,Paint(0x998879));
            Metal(Edge0-TowerY*443.+Sky*70.,Edge1-TowerY*443.+Sky*70.,38.,25.,Rib);
            for(int32 K=0;K<=18;++K)
            {
                const FVector O=L(Edge0,Edge1,K/18.)-TowerY*402.;
                Geo.Pole(O-Sky*500.,O,24.,24.,Iron,6);
            }
        }
    };
    const FQuaysideLandmarks BjLandmarks(Batch);
    BjLandmarks.Deichman();
    BjLandmarks.Munch();
}
