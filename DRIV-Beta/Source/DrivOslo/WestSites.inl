// Procedural West Norway scenery, metres in the same frame as the road graph.
namespace Fjord47 {
static void Post(Gfx& G,V A,V B,double R,C Col){Shaft(G,A,B,R,R,Col,5,true);}
// Evaluate the same physical roadside in either direction. Phase is world
// referenced, avoiding a seam when passing to the next streamed road tile.
static void EdgeDetail(Gfx& G,Frame A,Frame B,int S,double Clear,const FString& Zone,int K,int I){
    const V X=A.X,Y=A.Y*S,P=A.P+Y*A.W,Q=B.P+B.Y*(B.W*S);
    if((Zone==TEXT("nibbe") || Zone==TEXT("djup")) && A.P.Z>994. && A.P.Z<1445. && Clear>5.){
        auto Depth=[](V O) {
            const double U=.47+.38*std::sin(.022*O.X+.017*O.Y)+.31*std::sin(.041*O.Y-.019*O.X);
            return FMath::Min(2.96,FMath::Max(.0,U)*FMath::Clamp((O.Z-994.)*.009,.48,3.12));
        };
        auto Shape=[&](V O,V N,double H,V& L,V& M,V& R,V& T){
            L=O+N*1.05-Up*.38;M=O+N*1.24+Up*(H*.77-.065);
            R=O+N*(1.48+.19*H)+Up*H;T=O+N*4.98-Up*1.97;
        };
        const double H=Depth(P),H2=Depth(Q);
        if(H>.06 || H2>.06){
            V L,M,R,T,L1,M1,R1,T1;
            Shape(P,Y,H,L,M,R,T);Shape(Q,B.Y*S,H2,L1,M1,R1,T1);
            const auto Cold=Tone(0xc3d0d7);
            G.Quad(L,L1,M1,M,-Y,Tone(0x939fa7),Cold);
            G.Quad(M,M1,R1,R,Up-Y,Cold,Snow);
            G.Quad(R,R1,T1,T,Up+Y,Snow,Cold);
            if(I%10==0 && H>.65){
                V T2=P+Y*.93;
                Post(G,T2-Up*.41,T2+Up*(H+.84),.039,Tone(0xca5434));
                Post(G,T2+Up*(H+.68),T2+Up*(H+.79),.043,Snow);
            }
        }
    }else if(Zone==TEXT("troll") && Clear>2. && I%3==0 && A.P.Z>110.){
        V O=P+Y*.81;
        Shaft(G,O-Up*.54,O+Up*(.61+.018*(K%8)),.252,.19,K%3?Tone(0x827f78):Tone(0xa39f95),6,true);
    }else if(Zone==TEXT("valldal") && A.P.Z<116. && A.P.Z>24. && Clear>25.){
        // Parallel raised strawberry rows with a tapered headland at each end.
        const V Y2=B.Y*S;
        for(int J=0;J<7;J++){
            double D=9.1+J*1.56;
            V O=P+Y*D,E=Q+Y2*D;
            G.Quad(O-Y*.78-Up*.48,E-Y2*.78-Up*.48,E+Y2*.78-Up*.48,O+Y*.78-Up*.48,Up,Oak,Tone(0x795734));
            V H=Up*(.075+.045*std::sin(.32*O.X));
            for(int L:{-1,1})G.Quad(O+Y*(.46*L)-Up*.49,E+Y2*(.46*L)-Up*.49,E+H,O+H,Up+Y*L,Tone(0x34572b),Tone(0x83a946));
            if((K+J)%3==0)Face(G,O+Up*.026-Y*.31,X*.08,Up*.061,-Y,Red);
        }
    }
}
static void Foundation(Gfx& G,V O,V X,V Y,double Width,double Depth,double Drop){
    G.Box(O-Up*(Drop*.5+.05),X*Width,Y*Depth,Up*(Drop*.5),Tone(0x6c706e));
    G.Box(O-Up*.046,X*(Width+.13),Y*(Depth+.13),Up*.092,Sand);
}
static void Tree(Gfx& G,V O,double H,int K){
    // A mixture of Norway spruce and small broadleaf trees at lower elevations.
    // Each branch tier shares a trunk, but the azimuth and length vary with site.
    bool Birch=K%7<2 && O.Z<360.;
    const double A=K*.715;
    const V X(std::cos(A),std::sin(A),0.),Y=V::CrossProduct(Up,X);
    const V Stem=Up*H+X*(H*.019);
    Shaft(G,O-Up*2.8,O+Stem*.82,H*(Birch?.014:.018),H*.005,Birch?Tone(0xb5afa1):Oak,6);
    if(Birch){
        const C Colour=Tone(K%17<5?0xb9943b:K%3==0?0x918b39:K%3==1?0x82944b:0x617e3f);
        for(int I=0;I<5;I++){
            double T=I*2.4;
            V Branch=X*std::cos(T)+Y*std::sin(T);
            V P=O+Stem*(.50+.081*I)+Branch*(H*(I==4?.008:.124));
            double R=H*(.142+.008*(I%3));
            Shaft(G,O+Stem*(.25+.073*I),P,H*.009,H*.004,Steel,4);
            Shaft(G,P-Up*(R*1.08),P+X*(R*.11),R*.37,R,Multiply(Colour,.69+.046*I),6);
            Shaft(G,P+X*(R*.11),P+Up*(R*.9),R,R*.65,Multiply(Colour,.92+.05*I),6);
            Shaft(G,P+Up*(R*.9),P+Up*(R*1.23),R*.65,0.,Multiply(Colour,1.15+.044*I),6);
        }
        return;
    }
    const C Leaf=Tone(K%4==0?0x335945:K%4==1?0x567344:K%4==2?0x365e57:0x466b4c);
    const int Rows=H>9.?7:5;
    const double Width=H*(.138+.008*(K%7));
    for(int J=0;J<Rows;J++){
        double T=double(J)/(Rows-1);
        double Scale=Width*(1.-.7*T),Height=H*(.137+.68*T);
        V Base=O+Stem*(Height/H),Top=Base+Up*(H*(.291-.105*T)),Under=Base+Up*(H*.033);
        C Branch=Multiply(Leaf,.73+.5*T);
        auto Point=[&](int I){
            int L=I%14;
            double U=L*UE_TWO_PI/14.+J*2.177;
            double Radius=Scale*(L%2?.69:.96+.048*((K+L+J)%5));
            return Base+(X*std::cos(U)+Y*std::sin(U))*Radius+Up*(Scale*(L%2?.14:-.16+.048*((J*3+K+L)%5)));
        };
        V A0=Point(0);
        for(int I=1;I<=14;I++){
            V B=Point(I);
            const V Facing=A0+B-Base*2.;
            G.Tri(A0,B,Top,Multiply(Branch,I%2?.94:1.07),Facing);
            G.Tri(A0,B,Under,Multiply(Branch,.58),-Up);
            A0=B;
        }
    }
}
static void Farm(Gfx& G,V P,V X,V Y,int K,bool Lit){
    static constexpr uint32 Colour[]={0xa4372e,0xd6b574,0xe7e2ce,0x985043,0xd9d9c9,0x8c392f};
    const C Wall=Tone(Colour[K%6]);
    const C Roof=(K%5==1)?Tone(0x8b492f):Slate;
    const double H=K%3==1?3.8:5.94;
    V O=P+Y*13.+Up*.18;
    Foundation(G,O,X,Y,5.47,4.54,14.);
    Ridge(G,O,-Y,X,5.,4.,H,2.57,Wall,Roof);
    V Front=O-Y*4.04;
    for(int S:{-1,1}){
        V Half=X*(4.85*S);
        G.Box(Front+Half+Up*H*.5,X*.14,Y*.075,Up*H*.5,Snow);
        V E=O+Up*H+X*(S*5.);
        G.Box(E,Y*4.25,Up*.104,X*.14,Snow);
        G.Box(Front+Up*(H+1.23)+X*(S*2.59),Y*.18,X*2.66-Up*(1.32*S),Up*.13,Snow);
        Window(G,Front+Up*1.69+X*(S*2.7),-Y,X,.71,.82,Lit || (K%3==0));
        for(int I:{-1,1})Window(G,E-Up*(H-1.76)+X*(S*.045)+Y*(I*2.03),X*S,Y,.59,.86,Lit);
        if(H>5.)Window(G,Front+Up*4.27+X*(S*2.7),-Y,X,.71,.72,Lit);
    }
    Window(G,Front+Up*(H+.62),-Y,X,.48,.52,Lit);
    G.Box(Front+Up*1.29,Y*.08,X*.74,Up*1.29,Snow);
    G.Box(Front+Up*1.28-Y*.085,Y*.06,X*.62,Up*1.2,Ink);
    G.Box(Front+Up*2.74-Y*.56,X*1.47,Y*.86+Up*.21,Up*.08,Roof);
    G.Box(Front-Up*.17-Y*.65,X*1.18,Y*.87,Up*.29,Slate);
    G.Box(O+X*1.46+Y*1.61+Up*(H+1.9),X*.36,Y*.46,Up*1.73,Ink);
    G.Box(O+X*1.46+Y*1.61+Up*(H+3.69),X*.45,Y*.56,Up*.10,Steel);
}
static void Van(Gfx& G,V O,V X,V Y,bool Bus){
    const double D=Bus?5.9:3.3,H=Bus?3.29:2.54;
    G.Box(O+Up*(H*.5+.26),X*D,Y*1.17,Up*(H*.5-.22),Snow);
    G.Box(O+Up*1.82,X*(D+.011),Y*1.18,Up*(Bus?.65:.43),Glass);
    G.Box(O+Up*.99,X*(D+.018),Y*1.19,Up*.083,Bus?Tone(0x008a8a):Red);
    G.Box(O+Up*(H+.16)-X*1.05,X*.89,Y*.62,Up*.14,Steel);
    for(int S:{1,-1}){
        for(int J:{-1,1}){
            V P=O+X*(.65*D*J)+Y*(1.03*S)+Up*.47;
            Shaft(G,P-Y*.22,P+Y*.22,.46,.46,Ink,10,true);
            Shaft(G,P-Y*.236,P+Y*.236,.24,.24,Steel,8,true);
            G.Box(O+X*((D+.03)*J)+Y*(.81*S)+Up*.71,X*.042,Y*.23,Up*.106,J>0?Sun:Red);
        }
        for(int J=-int(D)+1;J<D;J+=2)
            G.Box(O+X*J+Y*1.19*S+Up*1.83,X*(Bus?.05:.33),Y*.03,Up*.69,Snow);
    }
}
static void CameraFan(Gfx& G,V P,V Forward,int K){
    Fan(G,P,Forward,K,false);
    const V X=V::CrossProduct(Up,Forward);
    G.Box(P+Forward*.33+Up*1.57,Forward*.065,X*.142,Up*.082,Ink);
    Post(G,P+Forward*.37+Up*1.57,P+Forward*.54+Up*1.57,.067,Slate);
}
static void Deck(Gfx& G,V O,V X,V Y,double D,bool GlassWall){
    const C Rust=Tone(0x904332);
    const V Mid=O+Y*(D*.5);
    G.Box(Mid-Up*.28,X*2.51,Y*(D*.5),Up*.29,Rust);
    G.Box(Mid,X*2.47,Y*(D*.5),Up*.05,Sand);
    for(int S:{-1,1}){
        V Start=O+X*(2.42*S);
        for(int I=0;I<6;I++){
            V P=Start+Y*(D*I/5.);
            Post(G,P,P+Up*1.24,.057,Steel);
            if(I<5 && GlassWall)G.Box(P+Y*(D*.1)+Up*.53,X*.007,Y*(D*.1),Up*.159,Tone(0x85bfc5));
        }
        G.Box(Start+Y*(D*.5)+Up*1.2,X*.064,Y*(D*.5),Up*.058,Steel);
        Post(G,Start+Y*(D*.1)-Up*9.,Start+Y*(D*.88)-Up*.45,.17,Rust);
    }
    V End=O+Y*D;
    G.Box(End+Up*1.2,X*2.5,Y*.066,Up*.061,Steel);
    for(int I=-2;I<=2;I++)Post(G,End+X*I,End+X*I+Up*1.2,.037,Steel);
    if(GlassWall)G.Box(End+Up*.55,X*2.47,Y*.012,Up*.154,Tone(0x9bd6da));
    CameraFan(G,End-Y*1.25+X*1.47,Y,812); CameraFan(G,End-Y*2.3-X*1.38,Y,517);
}
static void Waterfall(Gfx& G,V Origin,V X,V Y,double H,double W,double Time,bool Moving){
    static const C Ice=Tone(0xd7f4f0),Foam=Tone(0x9edce5);
    auto P=[&](double U,double J){
        const double Offset=.3*std::sin(7.*U)+.13*std::cos(11.*U);
        return Origin+Up*(U*H)+Y*(H*(.12*U+.37*U*U))+X*(W*(Offset+J*(1.-.34*U)));
    };
    if(!Moving){
        for(int K=0;K<16;K++){
            const double U=K/16.,T=(K+1.)/16.;
            for(int S=-4;S<4;S++){
                const double A=S*.25,B=A+.255;
                const C Col=(K+S)%3?Ice:Foam;
                G.Quad(P(U,A),P(U,B),P(T,B),P(T,A),-Y,Col,(K+S)%2?Snow:Foam);
            }
        }
        for(int S:{1,-1})for(int J=0;J<14;J++){
            V A=P(J/15.,S*1.58)+Y*(3.+1.1*std::sin(3.42*J));
            const C Stone=Tone(J%3==1?0x5f6063:J%3==0?0x696c65:0x4e555b);
            Shaft(G,A-Up*8.,A+Y*6.+X*(3.3*std::cos(J))+Up*(H*.17),W*.96,W*.38,Stone,6,true);
        }
    }else{
        for(int I=0;I<52;I++){
            double U=1.-FMath::Fmod(Time*(.19+.007*(I%9))+.1537*I,1.);
            const double D=.83*std::sin(2.17*I);
            V A=P(U,D)-Y*.37,B=P(U+.045,D)-Y*.37;
            G.Panel((A+B)*.5,X*(W*.032),(B-A)*.5,-Y,Snow,Foam);
        }
        for(int I=0;I<34;I++){
            double U=FMath::Fmod(Time*.81+.277*I,1.);
            V A=Origin-Y*(U*W*1.52)+Up*(3.+std::sin(U*3.14)*(1+I%4))+X*(W*std::sin(1.67*I));
            Face(G,A,X*(.025+.045*U),Up*(.048+.062*U),-Y,Ice);
        }
    }
}
static void Cabin(Gfx& G,V O,V X,V Y,const FString& Name,bool Grand){
    const double W=Grand?14.:5.8,D=Grand?6.:4.1,H=Grand?14.:5.6;
    Foundation(G,O,X,Y,W+.24,D+.5,11.);
    Ridge(G,O,-Y,X,W,D,H,2.44,Grand?Tone(0xefdebc):Tone(0x9f4934),Grand?Tone(0x8c4535):Slate);
    for(int I=0;I<(Grand?4:2);I++){
        double Level=2.+3.1*I;
        for(int J=Grand?-5:-2;J<=(Grand?5:2);J++){
            if(!I && !J)continue;
            V B=O-Y*(D+.033)+Up*Level+X*(J*2.36);
            Window(G,B,-Y,X,.72,.88,(I+J)%4==0,true);
            if(Grand && I){
                G.Box(B-Y*.58-Up*.97,X*.98,Y*.65,Up*.065,Slate);
                G.Box(B-Y*1.2-Up*.55,X*.99,Y*.061,Up*.33,Snow);
            }
        }
    }
    V Door=O-Y*(D+.052);
    G.Box(Door+Up*1.33,X*.84,Y*.035,Up*1.29,Glass);
    G.Box(Door+Up*3.4,X*3.6,Y*.116,Up*.496,Ink);
    Label(G,Door-Y*.128+Up*3.4,-X,-Y,Name.ToUpper().Replace(TEXT("Å"),TEXT("A")).Replace(TEXT("Ø"),TEXT("O")),6.7,.53,Snow);
    Norsk(G,Door+X*(W+1.4),X,.94);
}
static void Chapel47(Gfx& G,V O,V X,V Y){
    Foundation(G,O,X,Y,7.4,7.5,9.5);
    Shaft(G,O,O+Up*6.1,6.3,6.3,Snow,8,true);
    Shaft(G,O+Up*6.,O+Up*10.2,6.87,1.88,Tone(0x5c5e5b),8,true);
    for(int J=0;J<8;J++){
        V A=X*std::cos((J+.5)*UE_TWO_PI/8)+Y*std::sin((J+.5)*UE_TWO_PI/8);
        V B=V::CrossProduct(Up,A);
        Window(G,O+A*5.86+Up*3.12,A,B,.71,1.62,false,true);
    }
    G.Box(O+Up*10.31,X*1.48,Y*1.48,Up*2.14,Snow);
    for(int S:{-1,1}){
        Window(G,O+Up*11.12+X*(1.49*S),X*S,Y,.39,.64,false,true);
        Window(G,O+Up*11.12+Y*(1.49*S),Y*S,X,.39,.64,false,true);
    }
    Shaft(G,O+Up*12.4,O+Up*18.8,2.55,.047,Slate,4);
    G.Box(O+Up*19.,X*.065,Y*.054,Up*.96,Sun);
    G.Box(O+Up*19.29,X*.49,Y*.058,Up*.058,Sun);
}
static void Animals(Gfx& G,V O,V X,V Y,int I){
    const V P=O+Up*.59;
    Shaft(G,P-X*.44,P+X*.35,.295,.34,I?Sand:Snow,7,true);
    Shaft(G,P+X*.26,P+X*.54+Up*.31,.225,.155,I?Oak:Ink,6,true);
    for(int S:{-1,1})for(int J:{-1,1}){
        V A=O+X*(S*.29)+Y*(J*.14);
        Post(G,A-Up*.25,A+Up*.54,.058,Oak);
    }
    if(I)for(int S:{-1,1})Shaft(G,P+X*.45+Up*.41,P+X*.29+Up*.67+Y*(.1*S),.052,.012,Snow,5);
}
}


static void WestSite(Gfx& G,Frame F,const FString& Kind,const FString& Name,double Side){
    using namespace Fjord47;
    V Y=F.Y*Side,X=F.X*Side,P=F.P+Y*(F.W+1.38);
    const C Rust=Tone(0xa3603a),Sea=Tone(0x327788);
    if(Kind==TEXT("falls")){
        Waterfall(G,P+Y*12.-Up*3.,X,Y,108.,7.5,0.,false);
        V Pool=P+Y*12.-Up*2.7;
        for(int J=0;J<12;J++){
            auto Run=[&](double U){return Pool-Y*(U*4.)-Up*(.007*U*U*U)+X*std::sin(U*.38)*1.26;};
            V A=Run(J),B=Run(J+1.);
            G.Quad(A-X*6.7,A+X*6.7,B+X*6.7,B-X*6.7,Up,Sea,Tone(0x8fced6));
            for(int K=-2;K<=2;K++){
                V R0=A+X*(2.*K+std::sin(J+K))+.22*Up;
                Face(G,R0,X*.26,(B-A)*.26,Up,Snow);
            }
        }
    }else if(Kind==TEXT("bridge")){
        // Both road edges are built in Norway47::Street, never from
        // a tangent segment which could cut across a curve or a grade.
        G.Panel(F.P-Up*3.,Y*50.,X*9.,Up,Tone(0x5cb8b6),Sea);
    }else if(Kind==TEXT("gorge") || Kind==TEXT("lookout") || Kind==TEXT("skywalk")){
        bool Glass47=Kind==TEXT("skywalk") || Name.Contains(TEXT("Ørne"));
        if(Name.Contains(TEXT("rnesvingen"))){
            // Inbound and outbound legs share the balcony on this hairpin.
            if(Side>0.){
                V Entry=P+X*5.-Y*.36;
                Deck(G,Entry+Y*1.34+Up*.84,X,Y,8.5,true);
                for(int Step=0;Step<5;Step++){
                    double Lift=(Step+1)*.17;
                    G.Box(Entry+Y*(.14+Step*.27)+Up*(Lift*.5-.04),X*2.46,Y*.14,Up*(Lift*.5+.04),Sand);
                }
            }
        }else Deck(G,P-Y*.44,X,Y,Glass47?13.:8.,Glass47);
        if(Kind==TEXT("gorge")){
            for(int J=0;J<5;J++){
                V A=P+Y*(8.+J*3.3)+X*std::sin(J)*2.4;
                G.Box(A-Up*1.4,Y*2.18,X*2.1,Up*.71,Rust);
            }
            G.Panel(P+Y*13.-Up*4.,Y*28.,X*7.,Up,Sea,Snow);
        }
        if(Kind==TEXT("skywalk")){
            Norsk(G,P+X*3.7,-X,1.02);
            G.Box(P+Up*2.85+X*4.,X*1.7,Y*.13,Up*.52,Ink);
            Label(G,P+Up*2.85+X*4.-Y*.14,-X,-Y,TEXT("SKYWALK"),3.1,.48,Snow);
            for(double Off:{2.65,5.4})Post(G,P+X*Off-Up*.5,P+X*Off+Up*2.6,.06,Steel);
        }
    }else if(Kind==TEXT("station")){
        Cabin(G,P+Y*6.,X,Y,TEXT("ANDALSNES"),false);
        for(int J:{-1,1})
            G.Box(P+Y*(15.+J*.72),X*65.,Y*.071,Up*.09,Steel);
        for(int J=-38;J<=38;J++)G.Box(P+Y*15.+X*(J*1.6)-Up*.121,X*.18,Y*1.37,Up*.11,Oak);
    }else if(Kind==TEXT("gondola")){
        V O=P+Y*9.;
        Foundation(G,O,X,Y,8.,6.,7.);
        G.Box(O+Up*4.1,X*8.,Y*5.95,Up*4.13,Glass);
        G.Box(O+Up*8.83,X*8.47,Y*6.4,Up*.68,Slate);
        Label(G,O-Y*6.42+Up*8.76,-X,-Y,TEXT("ROMSDALSGONDOLEN"),14.9,.78,Snow);
    }else if(Kind==TEXT("hotel")){
        Cabin(G,P+Y*9.,X,Y,Name,Name.Contains(TEXT("Union")) || Name==TEXT("Geiranger"));
        // At Djupvasshytta the approach doubles back behind the building.
        // Put the bus on the exit side so the other lane remains unobstructed.
        const V Parking=Name==TEXT("Djupvasshytta")?P-X*16.+Y*5.:P+X*21.+Y*5.;
        Foundation(G,Parking,X,Y,6.8,3.9,6.);
        Van(G,Parking,X,Y,true);
    }else if(Kind==TEXT("visitor")){
        V O=P+Y*7.;
        Foundation(G,O,X,Y,14.,6.,9.);
        for(int J=-2;J<=2;J++){
            V A=O+X*(5.5*J);
            double H=4.8+1.2*std::cos(J*1.17);
            G.Box(A+Up*(H*.5),X*2.75,Y*5.94,Up*(H*.5),Glass);
            G.Box(A+Up*H,X*2.79+Up*(J>0?-.75:.58),Y*6.27,Up*.27,Rust);
            for(int I=-1;I<=1;I++)G.Box(A+X*I*1.79-Y*6.+Up*(H*.5),X*.081,Y*.14,Up*(H*.5),Slate);
        }
        Norsk(G,P-X*12.,X,1.);
        Label(G,O-Y*6.15+Up*3.3,-X,-Y,Name.Contains(TEXT("veggen"))?TEXT("TROLLVEGGEN"):TEXT("TROLLSTIGEN"),13.,.74,Snow);
        Foundation(G,O+X*18.,X,Y,3.7,4.6,8.);
        G.Box(O+X*18.+Up*1.65,X*3.2,Y*4.,Up*1.65,Oak);
        G.Box(O+X*18.-Y*4.04+Up*1.66,X*2.82,Y*.07,Up*.97,Glass);
        G.Box(O+X*18.+Up*3.38,X*3.52,Y*4.55,Up*.22,Slate);
        Label(G,O+X*18.-Y*4.16+Up*2.91,-X,-Y,TEXT("SOUVENIR"),4.05,.39,Snow);
    }else if(Kind==TEXT("church")){
        Chapel47(G,P+Y*8.,X,Y);
    }else if(Kind==TEXT("camp")){
        Foundation(G,P+Y*7.,X,Y,12.,6.,5.);
        Van(G,P+Y*4.-X*6.,X,Y,false);Van(G,P+Y*9.,-X,-Y,false);
        Ridge(G,P+Y*5.+X*7.,-Y,X,3.5,3.1,2.89,1.56,Tone(0xb63d28),Slate);
        Window(G,P+Y*1.86+X*7.+Up*1.67,-Y,X,.9,.6,true);
        Animals(G,P+Y*1.1-X*8.,X,Y,0);Animals(G,P+Y*1.1-X*6.,X,Y,1);
    }else if(Kind==TEXT("berry")){
        Foundation(G,P+Y*3.5,X,Y,5.,3.4,3.);
        G.Box(P+Y*3.+Up*.55,X*2.4,Y*.7,Up*.5,Oak);
        for(int S:{-1,1})Post(G,P+X*S*2.2+Y*3.,P+X*S*2.2+Y*3.+Up*3.1,.062,Steel);
        for(int I=-5;I<=5;I++){
            G.Box(P+Y*3.+X*(I*.49)+Up*3.,X*.248,Y*1.6+Up*.49,Up*.086,I%2?Red:Snow);
            for(int J=0;J<5;J++)G.Box(P+Y*(2.6+.16*J)+X*(I*.39)+Up*1.14,X*.12,Y*.073,Up*.096,Red);
        }
        Label(G,P+Y*1.24+Up*2.18,-X,-Y,TEXT("JORDBAER"),4.4,.43,Snow);
    }else if(Kind==TEXT("toll")){
        V Q=P+Y*1.1;
        Foundation(G,Q,X,Y,1.95,1.69,5.);
        G.Box(Q+Up*1.49,X*1.69,Y*1.44,Up*1.49,Red);
        G.Box(Q+Up*1.94,X*1.72,Y*1.47,Up*.64,Glass);
        G.Box(Q+Up*3.04,X*2.,Y*1.73,Up*.13,Ink);
        for(int I=0;I<12;I++)
            G.Box(P-X*2.7-Y*.93+Up*(.9+.32*I),X*.048,Y*.075,Up*.16,I%2?Snow:Red);
    }else if(Kind==TEXT("pass")){
        for(int S:{1,-1}){
            V A=F.P+Y*(S*(F.W+1.28));
            Shaft(G,A-Up*.74,A+Up*1.49,1.2,.72,Slate,8,true);
            Norsk(G,A+Up*1.48,X,1.16);
        }
    }else if(Kind==TEXT("lake")){
        V A=P+Y*67.-Up*(Name==TEXT("Djupvatnet")?7.5:4.);
        G.Panel(A,Y*61.,X*118.,Up,Tone(0x65b5c5),Tone(0x264e75));
        for(int J=0;J<56;J++){
            V B=A+X*std::sin(J*7.4)*106.+Y*std::cos(J*7.1)*58.+Up*.044;
            Face(G,B,X*(1.+J%5),Y*.18,Up,Tone(0x98cfce));
        }
    }else if(Kind==TEXT("quay") || Kind==TEXT("ferry")){
        Foundation(G,P+Y*6.,X,Y,12.,5.9,24.);
        for(int J=-4;J<=4;J++){
            V A=P+Y*11.4+X*J*2.7;
            Shaft(G,A-Up*.1,A+Up*.65,.135,.19,Ink,7,true);
        }
        if(Kind==TEXT("ferry"))Cabin(G,P+Y*6.,X,Y,TEXT("FERJE"),false);
    }
    if(Kind!=TEXT("falls") && Kind!=TEXT("wall")){
        V Sign=P-X*Side*7.4;
        FString Text47=Name.ToUpper().Replace(TEXT("Å"),TEXT("A")).Replace(TEXT("Ø"),TEXT("O")).Replace(TEXT("Æ"),TEXT("AE"));
        Post(G,Sign-Up*.63,Sign+Up*2.54,.049,Steel);
        G.Box(Sign+Up*2.17,F.X*.04,F.Y*1.38,Up*.398,Snow);
        G.Box(Sign+Up*2.17,F.X*.048,F.Y*1.33,Up*.35,Tone(0x78442d));
        Label(G,Sign+Up*2.17-F.X*.054,F.Y,-F.X,Text47,2.39,.31,Snow);
    }
}


static void WestMotion(Gfx& G,FNetwork47& R,const TArray<V>& Path,double S,double Time){
    using namespace Fjord47;
    if(Path.Num()<2)return;
    const V Here=FrameAt(R,Path,S).P;
    if(Here.Y>15200. && Here.Y<28250.){
        if(Here.Z>115.){
            // Geirangerfjord falls and the Knivsflå farm share the projected shoreline.
            V Drop(-16879.698,24844.434,1.),SeaFacing(.81,.586,0.),Along(-.586,.81,0.);
            for(int J=-3;J<=3;J++){
                const V Stream47=Drop+Along*(J*13.4);
                auto Ribbon=[&](double H){
                    const double Inset=H*.27+.0015*FMath::Square(FMath::Max(0.,H-154.))-32.;
                    return Stream47+Up*H-SeaFacing*Inset+Along*(3.6*std::sin(J+H*.031));
                };
                for(int K=0;K<10;K++){
                    V A=Ribbon(K*26.),B=Ribbon((K+1)*26.),W=Along*(2.38+.41*std::cos(J+K*1.34));
                    G.Quad(A-W,A+W,B+W,B-W,SeaFacing,Tone(0xabe1e4),Snow);
                }
            }
            V Farm(-16755.,24570.,251.);
            Foundation(G,Farm,Along,SeaFacing,24.,13.,53.);
            G.Box(Farm+Up*.1,Along*23.7,SeaFacing*12.8,Up*.15,Tone(0x789349));
            for(int I=-1;I<=1;I++)
                Ridge(G,Farm+Along*(I*13.),SeaFacing,Along,4.62,6.2,4.8,2.81,I?Red:Snow,Slate);
        }
        // The line of travel always remains in the open water between Grande and Homlong.
        const V X(.707,.707,0.),Y(-.707,.707,0.);
        V Ship=V(-11975.,24887.,.32)+X*(211.*std::sin(Time*.009));
        Boat(G,Ship,X,187.,true);
        Boat(G,V(-12430.,24440.,.22)+X*(72.*std::sin(Time*.045)),-X,27.,false);
        Boat(G,V(-11586.,25140.,.24),-X,13.,false);
        // A small rigid inflatable, shown on an ellipse to keep the
        // bow facing into the turn. The wakes grow with its actual speed.
        double T=.039*Time;
        V Hull=V(-11784.,24812.,.44)+X*(249.*std::cos(T))+Y*(68.*std::sin(T));
        V Tangent=-X*(249.*std::sin(T))+Y*(68.*std::cos(T));
        V Bow=Tangent.GetSafeNormal2D(),Starboard=V::CrossProduct(Up,Bow);
        const double Wake=.038*Tangent.Size2D();
        G.Box(Hull,Bow*4.15,Starboard*1.14,Up*.38,Slate);
        G.Box(Hull-Bow*2.3+Up*.78,Bow*.39,Starboard*.88,Up*.64,Snow);
        for(int Side:{-1,1}){
            V Side47=Starboard*Side;
            V Edge47=Hull+Side47*1.14+Up*.25;
            Post(G,Edge47-Bow*4.3,Edge47+Bow*3.74,.36,Ink);
            Post(G,Edge47+Bow*3.74,Hull+Bow*5.18+Up*.66,.36,Ink);
            V Tail=Hull-Bow*4.4+Side47*.92-Up*.23;
            V Foam=Tail-Bow*(Wake*1.57)+Side47*(Wake*.39);
            G.Quad(Tail,Tail+Side47*.32,Foam+Side47*1.49,Foam,Up,Snow,Tone(0x68a7b3));
            for(int K=0;K<4;K++){
                V Seat=Hull+Side47*.56+Bow*(K*1.04-.86)+Up*.51;
                Post(G,Seat,Seat+Up*.59,.21,Tone(0xe5622a));
                Post(G,Seat+Up*.6,Seat+Up*.91,.145,Ink);
            }
        }
        for(int I=0;I<4;I++){
            V A=V(-11760.,25114.,.27)+Y*(I*7.6)+X*(35.*std::sin(Time*.071+.42*I));
            Shaft(G,A-X*2.,A,.014,.41,I%2?Red:Sun,6);
            Shaft(G,A,A+X*2.,.41,.014,I%2?Red:Sun,6);
            Post(G,A+Up*.17,A+Up*.83,.18,Ink);
            V Paddle=Y+Up*(.4*std::sin(Time*3.1+I));
            Post(G,A+Up*.59-Paddle,A+Up*.59+Paddle,.038,Oak);
        }
    }
    if(Here.Y>2500. && Here.Y<7900.){
        V A(-12032.251,5069.981,.25),B(-12859.242,7528.008,.25);
        V X=(B-A).GetSafeNormal2D(),Y=V::CrossProduct(Up,X);
        A+=X*57.; B-=X*57.;
        const double U=R.Ferry?FMath::Clamp(R.FerryTime*.125,0.,1.):.08+.74*(.5+.5*std::sin(Time*.025));
        V O=FMath::Lerp(A,B,U);
        G.Box(O+Up*.77,X*37.,Y*8.,Up*1.52,Ink);
        G.Box(O+Up*2.6,X*37.,Y*8.2,Up*.64,Snow);
        for(int J:{1,-1}){
            G.Box(O+Y*(7.02*J)+Up*5.3,X*23.,Y*1.24,Up*2.08,Snow);
            G.Box(O+Y*(7.03*J)+Up*5.6,X*19.,Y*1.28,Up*.66,Glass);
        }
        G.Box(O+Up*8.7,X*6.,Y*9.,Up*1.71,Snow);
        G.Box(O+Up*9.1,X*6.2,Y*9.1,Up*.74,Glass);
        for(int J:{-1,1}){
            V Y1=Y*J;
            G.Box(O+Y1*8.32+Up*3.34,X*28.,Y1*.21,Up*.28,Tone(0x218894));
            Label(G,O+Y1*8.31+Up*4.32,X*J,Y1,TEXT("LINGE - EIDSDAL"),17.,.69,Ink);
            V Trail=O-X*33.+Y1*6.9+Up*.04;
            G.Quad(Trail,Trail+Y1*1.28,Trail-X*44.+Y1*9.1,Trail-X*53.+Y1*6.2,Up,Snow,Tone(0x438197));
        }
        for(int K:{-1,1}){
            V Ramp=O+X*(K*36.)+Up*2.7;
            G.Box(Ramp+X*(K*3.2),X*3.2+Up*(.44*K),Y*6.,Up*.17,Steel);
        }
        Post(G,O+Up*10.,O+Up*14.,.068,Ink);
        G.Box(O+Up*13.,X*1.63,Y*.29,Up*.22,Snow);
    }
    for(const auto& Site:R.Places){
        if(FMath::Abs(Site.S-S)>720.)continue;
        const Frame F=FrameAt(R,Path,Site.S);
        const V Y=F.Y*Site.Side,X=F.X*Site.Side,P=F.P+Y*(F.W+1.38);
        if(Site.Kind==TEXT("falls")){
            Waterfall(G,P+Y*12.-Up*3.,X,Y,108.,7.5,Time,true);
            for(int K=0;K<38;K++){
                double A=FMath::Fmod(Time*(.55+.07*(K%7))+.397*K,1.);
                V Drop=P+Y*(7.-8.4*A)+Up*(.44+std::sin(A*3.14)*(.9+.6*(K%4)))+X*(7.*std::sin(K*2.73));
                Face(G,Drop,X*.028,Up*(.055+.026*A),-Y,Tone(0xe0f1eb));
            }
            if(R.Surprise && U3::Get().Crowd && FMath::Abs(Site.S-S)<340.){
                V O=P+Y*39.+X*48.+Up*(14.+2.*std::sin(Time*.74));
                Shaft(G,O-Up*18.,O+Up*11.,6.,4.,Tone(0x576341),8,true);
                Shaft(G,O+Up*10.,O+Up*18.,4.,3.7,Tone(0x827865),8,true);
                Shaft(G,O+Up*14.-Y*3.,O+Up*12.-Y*7.,1.3,1.04,Tone(0x968c75),7,true);
                for(int K:{-1,1}){
                    Post(G,O+Up*15.-Y*3.7+X*(K*1.7),O+Up*15.-Y*4.+X*(K*1.7),.34,Sun);
                    Post(G,O+Up*7.+X*K*3.,O+Up*(7.+7.*std::sin(Time*1.5))+X*K*11.,1.64,Tone(0x68634f));
                }
            }
        }else if(Site.Kind==TEXT("gondola")){
            V A=P+Y*9.+Up*8.3,B=A+Y*720.+Up*565.;
            for(int J:{-1,1}){
                V D=X*J*1.84;
                Post(G,A+D,B+D,.063,Slate);
                double U=.018+.94*FMath::Fmod(Time*.009+(J==1?0.:.46),1.);
                V C47=FMath::Lerp(A+D,B+D,J==1?U:1.-U);
                Post(G,C47,C47-Up*2.11,.087,Slate);
                G.Box(C47-Up*3.05,X*1.33,Y*1.48,Up*1.23,Red);
                G.Box(C47-Up*2.86,X*1.37,Y*1.51,Up*.79,Glass);
            }
        }else if(Site.Kind==TEXT("station")){
            for(int J=-1;J<=1;J++){
                V O=P+Y*15.+X*(20.*std::sin(Time*.11)+J*21.5);
                G.Box(O+Up*2.29,X*10.15,Y*1.49,Up*1.81,Red);
                G.Box(O+Up*2.83,X*10.21,Y*1.52,Up*.78,Ink);
                G.Box(O+Up*4.17,X*10.06,Y*1.36,Up*.16,Slate);
                for(int K=-8;K<=8;K+=3) G.Box(O+X*K+Up*2.87,X*.16,Y*1.55,Up*.83,Red);
                for(int K:{1,-1})G.Box(O+X*K*8.4+Up*.34,X*1.27,Y*1.14,Up*.37,Ink);
            }
        }
    }
}

