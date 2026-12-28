// Operastranda, Bjørviksutstikkeren and the head of Sukkerbiten.
// OSM 382745523, 810259713, 962957058, 1286922781, 1199244194,
// 866192883 and 936514851. Coordinates in metres north, east from DRIV datum.
// The beach apron conceals the 5 m terrain steps. Planting and furniture
// are an artistic interpretation. Keep the western strip open for bathing.
{
    using DrivScenery::Paint;
    using DrivScenery::Shade;
    struct FStrandpark
    {
        DrivScenery::FBatch& G;
        const FVector Sky=FVector(0.,0.,1.);
        const FColor Paving=Paint(0xdbd2c2),Quay=Paint(0x796f66),Timber=Paint(0xb88150);
        const FColor Metal=Paint(0x374347),Orange=Paint(0xf77923);
        explicit FStrandpark(DrivScenery::FBatch& In):G(In){}
        static FVector P(double N,double E,double H=2.76){return FVector(N,E,H)*100.;}
        static FVector D(double A){return FVector(std::cos(A),std::sin(A),0.);}
        static double Rand(double S)
        {
            const double V=std::sin(S*52.412+12.71)*9268.211;
            return V-std::floor(V);
        }
        void Run(FVector A,FVector B,double W,double H,FColor Colour) const
        {
            G.Box((A+B)*.5-Sky*(50.*H),P((B-A).Size()*.01+.08,W,H),Colour,(B-A).GetSafeNormal());
        }
        void Edge(FVector A,FVector B,double W) const
        {
            Run(A-Sky*14.,B-Sky*14.,W,3.68,Quay);
            Run(A,B,W+.1,.21,Paving);
            const int32 Count=1+int32((B-A).Size()/530.);
            for(int32 I=0;I<Count;++I)
            {
                const FVector F=A+(B-A)*((I+.5)/Count);
                G.Pole(F,F+Sky*31.,9.,9.,Metal,5,true);
            }
        }
        // Shared angular rings, with a compressed shadow side and flared
        // shoulder. Vary the lobe radii and placement for each crown.
        void Crown(FVector A,double Width,double Height,FColor ShadeCol,double Seed) const
        {
            const double Angle=Rand(Seed)*6.28;
            const FVector Low=A-Sky*(Height*.72),High=A+Sky*Height+D(Angle)*(Width*.19);
            FVector Ring[2][7];
            for(int32 I=0;I<7;++I)
            for(int32 J=0;J<2;++J)
            {
                const double Variation=Rand(Seed+23.*I+J);
                Ring[J][I]=A+D(Angle+.8975979*I+.21*J)*(Width*(.84+.28*Variation-.24*J))
                    +Sky*(Height*(-.29+.74*J+.22*Variation));
            }
            for(int32 I=0;I<7;++I)
            {
                const int32 K=(I+1)%7;
                G.Tri(Low,Ring[0][K],Ring[0][I],Shade(ShadeCol,.65));
                G.Quad(Ring[0][I],Ring[0][K],Ring[1][K],Ring[1][I],Shade(ShadeCol,.83+.22*Rand(Seed+I)));
                G.Tri(High,Ring[1][I],Ring[1][K],Shade(ShadeCol,1.04+.18*Rand(Seed-I)));
            }
        }
        void Grove(double N,double E,double X,double Y,double Angle,int32 Count,double Seed,double Floor=2.84) const
        {
            const FVector Base=P(N,E,Floor),U=D(Angle)*X*100.,V=D(Angle+1.5707963)*Y*100.;
            auto Leaf=[&](double T)
            {
                const double A=T*6.2831853;
                return Base+(U*std::cos(A)+V*std::sin(A))*(.98+.06*std::sin(3.*A+Seed)+.035*std::cos(5.*A));
            };
            for(int32 I=0;I<28;++I)
            {
                const FVector A=Leaf(I/28.),B=Leaf((I+1)/28.);
                G.Tri(Base+Sky*27.,A,B,Paint(0x799e46,.94+.09*Rand(I+Seed)));
                G.Quad(A-Sky*54.,B-Sky*54.,B,A,Paint(0x986957));
                if(!Count || I%2)continue;
                const FVector O=Base+(A-Base)*.83;
                Crown(O+Sky*45.,68.+88.*Rand(Seed+I),47.+76.*Rand(Seed-I),Paint(I%6?0x507832:0x9eac43),I+Seed);
            }
            for(int32 I=0;I<Count;++I)
            {
                const double S=Seed+I*73.,T=I*2.39+Seed,F=.19+.54*std::sqrt(double(I)/Count);
                const FVector Root=Base+(U*std::cos(T)+V*std::sin(T))*F;
                const double H=(610.+580.*Rand(S))*(Y<5?.76:1.);
                const FVector Top=Root+Sky*(.7*H)+D(T)*54.;
                G.Pole(Root-Sky*54.,Top,14.,7.,Paint(0x5c4934));
                const uint32 Tints[]={0x466a32,0x67883a,0xa5a832,0x467943,0x729639,0x40704c,0xb87828,0x8ca137};
                const FColor Col=Paint(Tints[int32(Rand(S+31.)*8.)]);
                for(int32 K=0;K<5;++K)
                {
                    const double Variation=Rand(S+K*9.);
                    const FVector Lobe=Top+D(T+K*1.57)*(K==4?0.:H*(.105+.076*Variation))
                        +Sky*(H*(K==4?.119:.12*Variation-.074));
                    G.Pole(Root+(Top-Root)*.46,Lobe,8.,3.,Paint(0x685539),4);
                    Crown(Lobe,H*(.127+.068*Variation),H*(.166+.116*Rand(S+K)),Shade(Col,.89+.26*Variation),S+K);
                }
            }
        }
        void Beach() const
        {
            // Sand, damp sand just below the waterline, and shallow ripples.
            const double Banks[][2]={{-121,138},{-127,142},{-134,144},{-142,144},{-150,140},
                {-154,126},{-159,131},{-166,136},{-174,139},{-182,142},{-193,142},
                {-203,140},{-212,136},{-220,132},{-224,130}};
            const double X[]={-7.6,-5.15,-4.4,-2.,.24,5.,13.};
            const double H[]={-.34,.11,.46,1.81,2.79,2.81,2.82};
            const uint32 Sand[]={0x9a895e,0xb09d6d,0xd2b880,0xe0c994,0xe9d49e,0xe6ce9c};
            for(int32 I=0;I<14;++I)
            for(int32 J=0;J<6;++J)
            {
                auto At=[&](int32 A,int32 B){return P(Banks[A][0],Banks[A][1]+X[B],H[B]);};
                G.Quad(At(I,J),At(I,J+1),At(I+1,J+1),At(I+1,J),Paint(Sand[J],.976+.046*Rand(I*27.+J)));
            }
            for(int32 I=0;I<66;++I)
            {
                const double T=I/65.;
                Crown(P(-150.-2.1*Rand(I)-5.4*T,144.-27.*T,.66+2.*(1.-T)*(1.-T)),
                    95.+54.*Rand(I+51.),64.+71.*Rand(70.+I),Paint(0x918b7e,.86+.25*Rand(I)),I);
            }
            // Limestone shoulders on either side of the rubble jetty.
            for(int32 I=0;I<42;++I)
            {
                const double T=I/41.;
                Crown(P(-148.-1.7*Rand(I)-5.45*T,145.-24.5*T,.52+2.27*(1.-T)*(1.-T)),
                    96.+35.*Rand(I+16.),58.+55.*Rand(90.+I),Paint(0xaea598,.83+.32*Rand(I)),I+5.);
            }
            for(int32 I=0;I<27;++I)
            {
                const double T=I/26.;
                Crown(P(-225.-3.9*T,129.+13.*T,1.65+Rand(I)*.34),
                    127.+67.*Rand(I),125.+68.*Rand(96.+I),Paint(0x847f75,.83+.26*Rand(I)),I+6.);
            }
            G.Pole(P(-221.7,129.,-.4),P(-221.7,129.,2.89),455.,455.,Quay,16,true);
            G.Box(P(-224.3,134.4,6.31),P(2.47,2.47,7.22),Orange,D(.38));
            for(int32 I=0;I<4;++I)
                G.Box(P(-224.3,134.4,5.+I*1.25),P(2.5,2.5,.12),Paint(0xffac3d),D(.38));
            G.Pole(P(-220.,127.,2.8),P(-220.,127.,3.7),22.,29.,Orange,8,true);
            // Warm timber deck and tethered swimming float.
            for(int32 I=0;I<14;++I)
                G.Box(P(-185.+I*.39,110.,.27),P(.38,4.1,.47),Shade(Timber,.84+.18*Rand(I)),D(0.));
            for(int32 I=0;I<2;++I)G.Pole(P(-183.+I,108.,-.6),P(-183.+I,108.,1.2),4.,4.,Metal);
            for(int32 I=0;I<14;++I)
            {
                const FVector Q=P(-146.-5.2*I,107.-11.*std::sin(.244*I),.05);
                G.Pole(Q-Sky*18.,Q+Sky*19.,23.,16.,I%2?Orange:Paving,7,true);
            }
        }
        void Build() const
        {
            Beach();
            Edge(P(-228.,129.7),P(-263.5,219.8),2.5);
            Edge(P(-263.5,219.8),P(-306.4,205.),3.9);
            Edge(P(-306.4,205.),P(-273.,120.2),2.7);
            Edge(P(-273.,120.2),P(-350.,99.5),2.);
            Edge(P(-350.,99.5),P(-367.7,153.3),2.2);
            Edge(P(-311.,216.),P(-222.,245.),2.9);
            Edge(P(-222.,245.),P(-163.,266.),2.9);
            Run(P(-261.,225.,2.81),P(-309.,211.,2.81),7.,3.54,Paving);
            Run(P(-127.,164.,2.79),P(-164.,244.,2.79),5.,.51,Paving);
            Run(P(-165.,244.,2.82),P(-186.,290.,2.82),5.3,1.,Paving);
            const FVector Walk[]={P(-130,158,2.88),P(-147,159,2.88),P(-168,153,2.88),P(-202,155,2.88),
                P(-221,156,2.88),P(-233,171,2.88),P(-252,212,2.88),P(-262,225,2.88)};
            for(int32 I=0;I<7;++I)Run(Walk[I],Walk[I+1],3.7,.58,Paving);
            const FVector Arc[]={P(-144,183),P(-159,182),P(-191,192),P(-214,189),P(-231,177)};
            for(int32 I=0;I<4;++I)Run(Arc[I],Arc[I+1],3.1,.21,Paving);
            Grove(-150,169,17,8,-.02,3,14.,2.93);
            Grove(-192,172,19,13,.12,0,10.,2.94);
            Grove(-213,169,10,10,.12,0,11.,2.96);
            Grove(-163,202,16,8,-1.,5,13.);
            Grove(-188,228,18,11,.35,10,44.);
            Grove(-167,230,8,5,-1.,3,8.);
            Grove(-183,203,9,6,-.6,3,47.);
            Grove(-213,211,19,11,.7,6,27.);
            Grove(-235,205,14,8,-1.,4,32.);
            Grove(-238,185,8,4,-1.21,3,73.);
            Grove(-313,145,28,18,.07,7,23.,2.91);
            Grove(-340,133,19,9,-1.,4,28.);
            Grove(-325,184,20,9,.3,5,57.,2.89);
            // Low wood-and-glass service pavilion at mapped amenity.
            const FVector Axis=D(-.084);
            G.Box(P(-149.1,186.5,4.28),P(6.3,5.44,3.15),Paint(0x436470),Axis);
            G.Box(P(-149.1,186.5,5.97),P(8.1,6.64,.32),Timber,Axis);
            G.Box(P(-149.1,186.5,6.18),P(8.26,6.8,.13),Metal,Axis);
            for(int32 I=0;I<15;++I)
                G.Box(P(-149.1,186.5,4.23)+Axis*((I-7)*43.)-D(1.486796)*278.,P(.117,.14,3.28),Timber,Axis);
            for(int32 I=0;I<8;++I)
            {
                const FVector O=P(-172.-I*6.48,157.45-.045*I,3.23);
                G.Box(O,P(3.6,.68,.18),Timber);
                G.Box(O+P(0,.29,.22),P(3.6,.1,.54),Timber);
                for(double Q:{-1.48,1.48})G.Box(O+P(Q,0,-.32),P(.12,.6,.51),Metal);
            }
            // Small splashes of colour break up the sand at viewing distance.
            const uint32 Cloth[]={0x4a849b,0xeee0bf,0xb65a39,0x668b7f,0xfac061,0xe7b58e};
            for(int32 I=0;I<21;++I)
            {
                const double N=I<17?-168.-I*2.89:-125.-(I-17)*4.75;
                const double E=I<17?145.+5.7*Rand(I):148.+5.*Rand(I);
                const FVector Q=P(N,E,2.886),H=D(1.+.82*Rand(12.+I));
                G.Box(Q,P(1.77,1.,.038),Paint(Cloth[I%6]),H);
                G.Box(Q+H*66.+Sky*3.,P(.104,1.,.03),Paving,H);
            }
            for(int32 I=0;I<6;++I)
            {
                const FVector O=P(-254.+I*16.,229.8+I*5.35,2.68);
                G.Pole(O,O+Sky*385.,7.,5.,Metal);
                G.Pole(O+Sky*385.,O+Sky*408.,15.,35.,Paint(0xffe6a5),7,true);
                G.Pole(O+Sky*408.,O+Sky*414.,39.,32.,Metal,7,true);
            }
        }
    };
    FStrandpark(Batch).Build();
}

