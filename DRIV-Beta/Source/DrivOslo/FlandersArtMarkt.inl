namespace DrivFlanders::Art
{
static void House(Gfx& G,V O,V N,V Y,double W,int ID,const FString& Shop,bool Cafe,bool Barn=false)
{
    static constexpr uint32 Brick[]={0x9a4b39,0xd0b083,0x8d4c3d,0xb96346,0xddcdb6,0x886051,0x9c5a42,0xe1ded1};
    const C Wall=Tone(Brick[ID%8]),Roof=ID%3?Tone(0x904133):Slate;
    const double H=Barn?4.8:6.32+(ID%4==1?2.86:0.)+.09*(ID%5);
    const bool Gabled=!Barn && ID%5<2;
    const double D=Barn?6.:4.68;
    if(Gabled)Ridge(G,O,N,Y,W,D,H,W*1.04,Wall,Roof);
    else Ridge(G,O,Y,N,D,W,H,Barn?2.7:2.24,Wall,Roof);
    const V Front=O+N*(D+.045);
    if(Gabled)
    {
        // Stepped parapet with separate pale coping at each level.
        for(int I=-4;I<=4;++I)
        {
            const double L=(5-FMath::Abs(I))*.228*W;
            const V A=Front+Y*(W*I/4.5);
            G.Box(A+Up*(H+L*.5-.07),Y*(W/9.+.013),N*.17,Up*(L*.5+.07),Wall);
            G.Box(A+Up*(H+L+.05),Y*(W/9.+.07),N*.24,Up*.057,Sand);
        }
        Window(G,Front+N*.19+Up*(H+W*.37),N,Y,.35,.46,false);
    }
    G.Box(O-Y*(W*.65)+N*.85+Up*(H+1.86),Y*.28,N*.35,Up*1.45,Multiply(Wall,.86));
    G.Box(O-Y*(W*.65)+N*.85+Up*(H+3.29),Y*.335,N*.41,Up*.085,Sand);
    if(Barn)
    {
        Face(G,Front+Up*1.94,Y*(W*.53),Up*1.97,N,Tone(0x39483c));
        for(int I=-5;I<=5;++I)Face(G,Front+Up*1.94+N*.012+Y*(W*.093*I),Y*.038,Up*1.97,N,Tone(0x232d29));
        return;
    }
    G.Box(Front+Up*.23,Y*W,N*.064,Up*.22,Slate);
    for(int Level=0;Level<(H>8.?3:2);++Level)
    {
        const V Row=Front+Up*(Level*2.85+1.66);
        if(!Level && !Shop.IsEmpty())
        {
            G.Panel(Front+Up*1.25,Y*(W-.25),Up*1.22,N,Glass,Ink);
            for(int J=-3;J<=3;++J)Face(G,Front+N*.03+Y*((W-.27)*J/3.)+Up*1.25,Y*.053,Up*1.24,N,Snow);
            const C Sign=Cafe?Tone(0x185047):Tone(0x252738);
            G.Box(Front+Up*2.96,Y*W,N*.166,Up*.426,Sign);
            Label(G,Front+N*.181+Up*2.96,Y,N,Shop,W*1.81,.435,Snow);
            const V A=Front+Up*2.55,B=A+N*1.24-Up*.339;
            for(int J=-5;J<=5;++J)
            {
                const V L=Y*(W*(2*J-1)/11.),R=Y*(W*(2*J+1)/11.);
                const C Dye=J%2?Snow:(Cafe?Sign:Red);
                G.Quad(A+L,A+R,B+R,B+L,Up,Dye,Dye);
                G.Quad(B+L-Up*.23,B+R-Up*.23,B+R,B+L,N,Dye,Dye);
            }
            if(Cafe)for(int S:{-1,1})
            {
                const V P=Front+Y*(S*W*.53)+N*1.33;
                Shaft(G,P-Up*.2,P+Up*.73,.04,.05,Ink);
                Shaft(G,P+Up*.73,P+Up*.795,.395,.395,Sand,10,true);
                for(int T:{-1,1})G.Box(P+Y*(T*.54)+Up*.2,Y*.145,N*.18,Up*.245,Oak);
            }
            continue;
        }
        Face(G,Row+Up*1.16,Y*W,Up*.058,N,Sand);
        for(int J=-1;J<=1;++J)
        {
            if(Level==0 && J==-1)
            {
                const V Q=Front-Y*(W*.62);
                G.Box(Q+Up*1.27,N*.094,Y*.64,Up*1.305,Sand);
                Face(G,Q+Up*1.21+N*.11,Y*.54,Up*1.21,N,ID%3?Tone(0x22463e):Oak);
                Face(G,Q+Up*1.89+N*.12,Y*.4,Up*.38,N,Glass);
                Face(G,Q+Up*1.03+N*.12+Y*.41,Y*.027,Up*.125,N,Sun);
            }
            else Window(G,Row+Y*(J*W*.62),N,Y,FMath::Min(.53,W*.169),.82,(J+ID+Level)%7==0);
        }
    }
}

static void Museum(Gfx& G,V O,V N,V Y)
{
    const V Front=O+N*5.24;
    G.Box(O+Up*2.8,N*5.18,Y*10.,Up*4.66,Tone(0xb9aa91));
    G.Box(O-Y*6.15+Up*5.69,N*5.21,Y*4.08,Up*5.21,Snow);
    for(int J=0;J<3;++J)for(int I=0;I<2;++I)
        Window(G,Front+Y*(-8.86+J*2.62)+Up*(5.66+I*3.),N,Y,.78,1.,false,false);
    G.Panel(Front+Y*3.89+Up*6.18,Y*6.08,Up*.87,N,Ink,Glass);
    G.Panel(Front+Up*1.87,Y*9.84,Up*1.94,N,Ink,Glass);
    for(int J=-6;J<=6;++J)
        G.Box(Front+Y*(J*1.57)+Up*1.81,N*.091,Y*.06,Up*1.86,Steel);
    for(int S:{-1,1})Shaft(G,Front+Y*(S*6.)+N*1.21-Up*.3,Front+Y*(S*6.)+N*1.21+Up*3.71,.325,.305,Snow,10);
    G.Box(Front+N*.76+Up*3.84,Y*8.53,N*1.48,Up*.51,Sun);
    Label(G,Front+N*2.267+Up*3.84,Y,N,TEXT("CENTRUM RONDE VAN VLAANDEREN"),15.84,.67,Ink,.094);
    G.Box(Front+Up*4.42,Y*8.49,N*2.24,Up*.056,Ink);
    // The museum's disc projects toward riders approaching along the street.
    const V Sign=Front+N*1.38-Y*8.58+Up*6.22;
    Shaft(G,Sign-Y*.077,Sign+Y*.077,1.23,1.23,Sun,22,true);
    for(int S:{-1,1})
    {
        const V A=Sign+Y*(.081*S);
        Shaft(G,A,A+Y*(.04*S),1.09,1.09,Ink,20,true);
        Label(G,A+Y*(.062*S),N*(-S),Y*S,TEXT("DE RONDE"),1.98,.283,Sun);
    }
}

static void Spire(Gfx& G,V A,double R,double H)
{
    Shaft(G,A,A+Up*H,R,0.,Slate,8);
    Shaft(G,A+Up*H,A+Up*(H+1.28),.058,.058,Ink);
    G.Box(A+Up*(H+.87),V(.41,0.,0.),V(0.,.056,0.),Up*.057,Ink);
}

static void Clock(Gfx& G,V A,V N,V Y,double R)
{
    Shaft(G,A,A+N*.22,R,R,Sun,16,true);
    const V D=A+N*.25;
    Shaft(G,D,D+N*.03,R*.89,R*.89,Ink,16,true);
    for(int I=0;I<12;++I)
    {
        const double P=I*(UE_TWO_PI/12.);
        const V Vect=Y*std::cos(P)+Up*std::sin(P);
        Face(G,D+N*.053+Vect*(R*.76),Vect*(R*.08),V::CrossProduct(N,Vect)*(.028*R),N,Sun);
    }
    for(V Hand:{Up*.56-Y*.21,Y*.32+Up*.16})
        Face(G,D+N*.067+Hand*(R*.5),Hand*(R*.5),V::CrossProduct(N,Hand).GetSafeNormal()*(R*.046),N,Snow);
}

static void Gothic(Gfx& G,V O,V N,V Y,bool Hall,bool Large,bool Abbey,bool Whitewashed)
{
    const C Wall=Whitewashed?Tone(0xe9e6db):Hall?Tone(0xd5bda0):Large?Tone(0xb5a997):Tone(0xb58a6c);
    const double W=Hall?14.8:Large?17.2:10.3,D=Hall?7.1:Large?8.2:5.53;
    const double H=Hall?14.5:Large?16.4:9.76;
    Ridge(G,O,Y,N,D,W,H,D*1.18,Wall,Slate);
    const V Front=O+N*(D+.05);
    const int Bays=Hall?4:Large?3:2;
    const double Step=W/(Bays+.5);
    for(int J=-Bays;J<=Bays;++J)
    {
        const V A=Front+Y*(Step*J);
        if(Hall)
        {
            Arch(G,A,N,Y,1.26,4.46,Ink);
            Arch(G,A+Up*5.12,N,Y,.83,3.84,Glass);
            Arch(G,A+Up*9.81,N,Y,.78,3.72,Ink);
            Ridge(G,A-N*1.68+Up*(H+1.31),N,Y,.66,1.,1.16,1.3,Sand,Slate);
            Face(G,A-N*.62+Up*(H+1.84),Y*.39,Up*.55,N,Ink);
        }
        else
        {
            const double R=Large?1.47:1.12;
            Arch(G,A+Up*1.9,N,Y,R,H-3.45,Tone(0x2e3944));
            for(int I=-1;I<=1;++I)Face(G,A+N*.045+Up*(H*.47)+Y*(I*R*.51),Y*.061,Up*(H*.35),N,Sand);
        }
        const V Pillar=A+Y*(Step*.5);
        G.Box(Pillar+Up*(H*.48),N*.46,Y*.217,Up*(H*.52),Sand);
        G.Box(Pillar+Up*(H*.265),N*.66,Y*.34,Up*(H*.31),Wall);
        Spire(G,Pillar+Up*H,.49,Hall?2.67:2.);
    }
    const V T=Hall?Front-N*1.46:O-Y*(W-1.82);
    const double Top=Hall?29.4:Large?47.:18.6,R=Hall?2.43:Large?5.7:3.31;
    G.Box(T+Up*(Top*.5-1.),N*R,Y*R,Up*(Top*.5+1.),Whitewashed?Tone(0xb2a493):Wall);
    for(int I=0;I<4;++I)
    {
        const V X=I==0?N:I==1?Y:I==2?-N:-Y,B=V::CrossProduct(X,Up);
        const V F=T+X*(R+.062);
        if(I==0)Arch(G,F,X,B,R*.47,5.,Oak);
        for(int S:{-1,1})Arch(G,F+Up*(Top*.74)+B*(R*.431*S),X,B,R*.31,Top*.174,Ink);
        Clock(G,F+Up*(Top*.622),X,B,R*.47);
        G.Box(F+B*R+Up*(Top*.49),X*.331,B*.331,Up*(Top*.53),Sand);
        Spire(G,F+B*R+Up*(Top*1.02),.574,Hall?4.1:2.7);
    }
    for(double T0:{.47,.715,.948,1.})G.Box(T+Up*(Top*T0),N*(R+.31),Y*(R+.31),Up*.17,Sand);
    const V Cap=T+Up*Top;
    if(Hall || Large)
    {
        Shaft(G,Cap,Cap+Up*(R*1.17),R*1.09,R*.63,Slate,8);
        Shaft(G,Cap+Up*(R*1.17),Cap+Up*(R*1.74),R*.64,R*.64,Sand,8);
        Spire(G,Cap+Up*(R*1.74),R*.71,R*.83);
    }
    else Spire(G,Cap,R*1.31,Whitewashed?5.93:9.46);
    if(Abbey)Ridge(G,O-N*11.,Y,N,4.55,W+6.,7.,3.85,Wall,Slate);
}

// The Oudenberg has a low, round slate dome, lantern and stone-trimmed
// entrance gable. It must not read as a village parish spire.
static void Chapel(Gfx& G,V O,V N,V Y,bool Muur)
{
    const C Wall=Tone(0xaf654b);
    if(!Muur)
    {
        Ridge(G,O,N,Y,1.94,2.66,3.38,1.91,Wall,Slate);
        Arch(G,O+N*2.705,N,Y,.74,2.62,Oak);
        Spire(G,O+Up*4.96,.54,1.31);
        return;
    }
    const V Roof=O+Up*6.82;
    Shaft(G,O-Up*2.65,Roof,4.96,4.96,Wall,8);
    Shaft(G,Roof,Roof+Up*.32,5.23,5.19,Sand,8);
    for(int J=0;J<6;++J)
    {
        auto Q=[&](int I){return Roof+Up*(.32+4.76*std::sin(I*.228));};
        auto R=[&](int I){return 5.12*std::cos(I*.228);};
        Shaft(G,Q(J),Q(J+1),R(J),R(J+1),Slate,16);
    }
    Shaft(G,Roof+Up*4.88,Roof+Up*6.66,1.08,1.08,Sand,8);
    for(int I=0;I<8;++I)
    {
        const V D=N*std::cos((I+.5)*UE_PI*.25)+Y*std::sin((I+.5)*UE_PI*.25);
        const V B=V::CrossProduct(D,Up);
        Face(G,Roof+D*1.025+Up*5.8,B*.281,Up*.61,D,Ink);
        Arch(G,O+D*4.62+Up*1.28,D,B,.56,3.66,Glass);
    }
    Spire(G,Roof+Up*6.66,1.24,1.36);
    Ridge(G,O+N*4.28,N,Y,3.1,2.91,5.62,2.39,Wall,Slate);
    const V F=O+N*7.26;
    G.Box(F+Up*5.57,Y*3.29,N*.31,Up*.16,Sand);
    for(int S:{-1,1})G.Box(F+Up*2.63+Y*(S*2.72),N*.166,Y*.26,Up*2.91,Sand);
    Arch(G,F,N,Y,1.37,4.44,Oak);
    Arch(G,F+Up*5.88,N,Y,.43,1.32,Sand);
    G.Box(F+Up*8.58,N*.08,Y*.074,Up*.71,Ink);
    G.Box(F+Up*8.79,N*.078,Y*.385,Up*.064,Ink);
}

// Molen Ten Hotond is a white, sail-less mill converted to a cafe and
// observation deck. Its silhouette differs from the Wannegem post mill.
static void Hotond(Gfx& G,V O,V N,V Y)
{
    const V Deck=O+Up*12.8;
    Shaft(G,O-Up*2.,Deck,5.58,3.46,Snow,24,true);
    for(int K=0;K<24;++K)
    {
        auto Pt=[&](int I){return Deck+(N*std::cos(I*UE_PI/12.)+Y*std::sin(I*UE_PI/12.))*3.26;};
        const V A=Pt(K),B=Pt(K+1);
        Shaft(G,A,A+Up*1.19,.053,.049,Slate,4);
        Shaft(G,A+Up*1.19,B+Up*1.19,.065,.065,Slate,4);
    }
    for(int K=0;K<7;++K)
    {
        const double Angle=K*1.39;
        const V M=N*std::cos(Angle)+Y*std::sin(Angle);
        const V P=O+M*(5.16-K*.186)+Up*(1.34+K*1.412);
        Face(G,P,V::CrossProduct(M,Up)*(K?.45:.89),Up*(K?.69:1.44)-M*(K?.1:.21),M,Ink);
    }
    G.Box(O+N*5.17+Up*3.17,Y*2.18,N*.17,Up*.358,Ink);
    Label(G,O+N*5.37+Up*3.17,Y,N,TEXT("HOTOND CAFE"),3.88,.32,Snow);
    for(int S:{-1,1})
    {
        const V P=O+N*6.54+Y*(3.12*S);
        Shaft(G,P-Up*.62,P+Up*2.47,.059,.046,Slate,6);
        Shaft(G,P+Up*2.4,P+Up*3.12,2.37,0.,Ink,8);
        Shaft(G,P+Up*.82,P+Up*.91,.86,.86,Oak,12,true);
    }
}

// The 1960s pilgrimage chapel at Kerselare has a cantilevered concrete
// shell over a glazed front. Establish the silhouette before fitting mullions.
static void Kerselare(Gfx& G,V O,V N,V Y)
{
    const C Concrete=Tone(0xbeb7a4);
    const V A=O+Up*4.35-N*9.,B=O+Up*11.84+N*9.25;
    G.Box((A+B)*.5,(B-A)*.5,Y*8.97,Up*.275,Concrete);
    for(int S:{-1,1})
    {
        const V R=Y*(S*8.78);
        G.Quad(O-N*9.+R-Up*1.25,O+N*3.68+R-Up*1.25,B+R,A+R,Y*S,Steel,Concrete);
        G.Box((B+O+N*3.68-Up*1.25)*.5+R,(B-O-N*3.68+Up*1.25)*.5,Y*.26,N*.21,Concrete);
    }
    const V P=O+N*2.96;
    G.Box(O-N*3.11+Up*2.68,N*6.,Y*8.8,Up*4.21,Concrete);
    G.Panel(P+Up*5.73,Y*8.51,Up*2.92,N,Ink,Glass);
    for(int K=-7;K<=7;++K)Face(G,P+N*.05+Y*(K*1.14)+Up*5.73,Y*.049,Up*2.95,N,Slate);
    G.Box(P+Up*3.16,N*.88,Y*8.74,Up*.53,Concrete);
    G.Box(P+Up*4.55+N*1.03-Y*4.07,Y*.084,N*.11,Up*1.56,Ink);
    G.Box(P+Up*5.39+N*1.03-Y*4.07,Y*.82,N*.11,Up*.084,Ink);
}

static void Mill(Gfx& G,V O,V N,V Y)
{
    for(int S:{-1,1})for(int T:{-1,1})
        Shaft(G,O+Y*(2.6*S)+N*(2.6*T)-Up*.86,O+Up*6.36,.36,.36,Oak,4);
    Ridge(G,O+Up*5.9,N,Y,2.95,3.26,4.43,2.25,Tone(0x533c31),Slate);
    for(int K=0;K<18;++K)
        Face(G,O+N*3.3+Up*(3.67+K*.38),Y*2.94,Up*.017,N,Ink);
    const V Hub=O+N*4.25+Up*9.83;
    Shaft(G,Hub-N*1.44,Hub+N*.37,.41,.37,Oak,10,true);
    for(int I=0;I<4;++I)
    {
        const double Phi=.32+I*UE_PI*.5;
        const V D=Y*std::cos(Phi)+Up*std::sin(Phi),A=V::CrossProduct(D,N);
        G.Box(Hub+D*4.39,D*4.43,A*.14,N*.144,Oak);
        for(int J=1;J<=3;++J)G.Box(Hub+D*5.04+A*(J*.44),D*3.77,A*.044,N*.045,Ink);
        for(int J=0;J<18;++J)G.Box(Hub+D*(1.33+.43*J)+A*.66,A*.795,D*.055,N*.047,Oak);
    }
}
}
