// Additional ground follows the skier's side of the ridge beyond the bike
// circuit. The last terrain row in FDrivRoadFrame ends at X=447.98.
static void Try50LiftSlope(Batch& Ground,Batch* Grove,const V& Origin)
{
    const auto P=[&](double X,double Y){
        return Origin+V(X,Y,Try50SummitHeight(X,Y)-(X<447.8?.025:0.));
    };
    for(int I=0;I<42;++I)
    {
        const double X=447.78+I*8.;
        for(int J=0;J<69;++J)
        {
            const double Y=-372.+J*8.;
            const V A=P(X,Y),B=P(X+8.,Y),C=P(X+8.,Y+8.),D=P(X,Y+8.);
            const double Drift=.027*std::cos(I*.3+J*.51)+.061*std::sin(I+J*.44);
            Ground.Quad(A,B,C,D,Col(0x647344,.95+Drift));
            if(!I)Ground.Quad(D-Z*117.,A-Z*117.,A,D,Col(0x5a583c));
        }
    }
    if(!Grove)return;
    FRandomStream Cluster(13441);
    for(int I=0;I<440;++I)
    {
        const double X=450.+330.*Cluster.FRand(),Y=-365.+515.*Cluster.FRand();
        // Keep roof edges, pylons, the two corridors and unloading aprons clear.
        const double Skip=19.+9.*std::sin(.03*X)+3.*Cluster.FRand();
        if(std::abs(Y+6.+.1156*(X-486.))<Skip || std::abs(.81*(X-453.)+.59*(Y+58.6))<Skip)continue;
        if(X<515. && Y>-83. && Y<24.)continue;
        const V A=P(X,Y)-Z*2.65;
        const V Width=Dir(I*1.117)*(2.3+Cluster.FRand()*2.7);
        const V Peak=Z*(10.+Cluster.FRand()*11.);
        for(V Edge:{Width,V::CrossProduct(Z,Width)})
            OsloTuft(*Grove,A,Edge,Peak,I%7?1:5,I%7?0x40583b:0x6e854d,.87+.25*Cluster.FRand(),.17);
    }
}


// Dark timber gables of W169748883 and adjoining rental building W102866321.
// Half-extents and bearings follow their mapped footprints. Several facing
// bays receive pale glazing like the sheltered terrace photographed in summer.
static void Try50Facilities(Batch& B,Batch& Ground,const V& Origin)
{
    const V North(1.,0.,0.),East(0.,1.,0.);
    const Tint Zinc=Col(0x8b908f),Glass=Col(0x506775),Steel=Col(0x354048);
    const Tint Coal=Col(0x282b2d),Wood=Col(0x473b34),Slate=Col(0x3c4040);
    const Tint White=Col(0xe1ded2),Cast=Col(0x9b978f),Red=Col(0xa9362b);
    auto P=[&](double X,double Y){return Origin+V(X,Y,Try50AnchorHeight(X,Y));};
    for(int I=0;I<2;++I)
    {
        const V Site=I?P(318.,-102.9):P(327.7,-129.4);
        const V X=Dir(I?.248:.262),Y=V::CrossProduct(Z,X);
        const double L=I?14.82:16.3,W=I?7.96:8.14;
        const double H=I?4.18:5.28,R=I?6.41:8.91;
        const V Start=Site+Z*(I?1.92:1.26);
        auto Walk=[&](double A,double C,double D){return Start+X*A+Y*C+Z*D;};
        auto Box=[&](double A,double C,double D,double U,double J,double K,Tint T){
            B.Box(Walk(A,C,D),X*(U*.5),Y*(J*.5),Z*(K*.5),T);};
        Box(.0,.0,-3.48,L*2.+.16,W*2.+.2,7.11,Cast);
        Box(.0,.0,H*.5,L*2.,W*2.,H,Wood);
        Box(.0,.0,R,.21+2.*L,.21,.19,Zinc);
        for(double Hand:{-1.,1.})
        {
            const double A=L*Hand,C=W*Hand;
            B.Tri(Walk(A,-C,H),Walk(A,C,H),Walk(A,0.,R),Coal);
            const V U=Walk(-A-Hand*.73,0.,R),V0=Walk(A+Hand*.73,0.,R);
            const V T=Walk(A+Hand*.73,C+Hand*.93,H-.11),K=Walk(-A-Hand*.73,C+Hand*.93,H-.11);
            B.Quad(U,V0,T,K,Slate);
            B.Quad(K-Z*.18,T-Z*.18,V0-Z*.18,U-Z*.18,Coal);
            B.Pole(U,K,.17,.17,Coal,4);
            B.Pole(V0,T,.17,.17,Coal,4);
            B.Pole(T,K,.12,.12,Zinc,5);
            for(int J=0;J<15;++J)
            {
                const double D=-L+.972+J*(2.*L-1.944)/14.;
                Box(D,C+Hand*.05,H*.41,1.74,.16,H*.64,Coal);
                Box(D,C+Hand*.119,H*.4,1.49,.055,H*.57,Col(0x596e78,.91+.16*std::sin(J+Hand)));
                Box(D,C+Hand*.18,H*.51,1.53,.082,.12,Steel);
                B.Pole(Walk(D,.0,R+.012),Walk(D,C+Hand*.93,H-.1),.043,.043,Coal,4);
            }
            for(int J=-4;J<=4;++J)
            {
                const double E=J*(2.*W-1.95)/8.;
                const double Height=R-.64-std::abs(E)*(R-H)/W;
                Box(A+Hand*.073,E,Height*.5, .21,1.65,Height,Coal);
                Box(A+Hand*.182,E,Height*.5+.14,.093,1.47,Height-.75,
                    J==0||J==-1?Glass:Col(0x637b83,.9+.16*std::sin(Hand+J)));
                Box(A+Hand*.24,E,2.88,.125,1.51,.15,Coal);
                Box(A+Hand*.24,E,4.21,.125,1.51,.145,Coal);
            }
            Box(A+Hand*.32,-.89,1.45,.13,.086,2.87,Zinc);
            for(int J=0;J<4;++J)
                Box(A+Hand*(.62+.31*J),0.,-.132-.155*J,1.3,9.52,.28,Cast);
        }
    }
    // Depots around the tower, compact plant kiosk and the accessible
    // outer part of the office. Omit the low connecting wing where the
    // old turn passes through the real building's footprint.
    auto Depot=[&](double X,double Y,double L,double W,double H,double Heading,int N,bool Office){
        const V Axis=Dir(Heading),Side=V::CrossProduct(Z,Axis);
        const V Base=P(X,Y)+Z*.31;
        auto Q=[&](double U,double R,double Lift){return Base+Axis*U+Side*R+Z*Lift;};
        auto Box=[&](double U,double R,double Lift,double Length,double Width,double Height,Tint T){
            B.Box(Q(U,R,Lift),Axis*(Length*.5),Side*(Width*.5),Z*(Height*.5),T);};
        Box(0.,0.,-1.85,2.*L+.08,2.*W+.09,3.74,Col(0x807e76));
        Box(0.,0.,H*.5,2.*L,2.*W,H,Office?Col(0xd4cfc2):Wood);
        Box(0.,0.,H,2.*L+.55,2.*W+.58,.27,Coal);
        Box(0.,0.,H+.16,2.*L+.61,2.*W+.66,.079,Zinc);
        for(double Hand:{-1.,1.})
        {
            const double Face=W*Hand;
            Box(0.,Face,.16,2.*L+.12,.16,.27,Cast);
            Box(0.,Face,H-.22,2.*L+.2,.17,.19,Steel);
            for(int J=0;J<N;++J)
            {
                const double U=(L-.17)*(2.*(J+.5)/N-1.);
                const double D=2.*(L-.17)/N;
                if(Office || Hand>0.)
                {
                    Box(U,Face,H*.54,D-.16,.22,H*.51,Steel);
                    Box(U,Face+Hand*.12,H*.54,D-.27,.067,H*.46,Col(0x49626e,.93+.14*std::sin(J*2.7)));
                    Box(U,Face+Hand*.19,H*.64,D-.19,.076,.081,Zinc);
                    Box(U,Face+Hand*.19,H*.29,D-.07,.29,.098,White);
                }
                else
                {
                    Box(U,Face,H*.441,D-.31,.22,H*.875,Steel);
                    Box(U,Face-.11,H*.43,D-.44,.059,H*.79,Zinc);
                    for(int K=1;K<7;++K)
                        Box(U,Face-.16,H*(.03+.112*K),D-.47,.053,.039,Slate);
                    Box(U,Face-.18,H*.69,D-.89,.067,.35,Glass);
                    Box(U,Face-.18,H*.29,.54,.066,.088,Slate);
                }
            }
            for(double Tip:{-1.,1.})
                B.Pole(Q(Tip*(L-.2),Face+Hand*.11,.04),Q(Tip*(L-.2),Face+Hand*.22,H),.076,.078,Steel,7);
            for(int J=0;J<6;++J)
            {
                const double R=(W-.15)*((J+.5)/3.-1.);
                Box(L*Hand,R,H*.52,.19,(2.*W-.3)/6.-.098,H*.93,Office?Cast:Col(0x594a40,1.+.068*J));
            }
            Box((L+.14)*Hand,0.,1.31,.17,1.52,2.67,Steel);
            Box((L+.25)*Hand,0.,1.31,.091,1.29,2.46,Office?Red:Wood);
            Box((L+.32)*Hand,0.,1.89,.073,.91,.81,Glass);
            Box((L+.39)*Hand,-.43,1.11,.12,.29,.044,White);
            Box((L+.54)*Hand,0.,2.79,1.31,2.06,.16,Zinc);
            Box((L+.51)*Hand,0.,-.39,1.1,1.96,.86,Cast);
        }
    };
    Depot(357.28,-37.12,6.43,3.59,3.89,-.015,3,false);
    Depot(386.27,4.68,6.79,2.11,3.09,-.069,4,false);
    Depot(393.11,-63.69,4.6,3.11,3.23,-.076,5,true);
    Depot(417.8,-44.2,5.75,7.82,3.65,-.073,7,true);
    // OSM N1196034310. Place the pedestal beside the asphalt and leave
    // the boom raised, clear above the two-way access even in summer.
    const V Gate=P(217.2,-35.99);
    B.Box(Gate+Z*.37,North*.48,East*.46,Z*.48,Cast);
    B.Box(Gate+Z*1.02,North*.27,East*.199,Z*.54,Red);
    B.Box(Gate+Z*1.55,North*.29,East*.22,Z*.065,Steel);
    B.Pole(Gate+Z*1.37-North*.37,Gate+Z*1.37+North*.37,.12,.12,Coal,8);
    const V Arm=Z*.982+East*.189;
    for(int J=0;J<9;++J)
        B.Box(Gate+North*.32+Z*1.37+Arm*(.195+J*.39),North*.063,
              (East*.982-Z*.189)*.081,Arm*.195,J%2?Red:White);
    for(double E:{-36.91,-27.72})
    {
        const V C=P(217.2,E);
        B.Pole(C-Z*.49,C+Z*1.24,.111,.092,Steel,9);
        B.Pole(C+Z*1.02,C+Z*1.17,.105,.105,White,9);
    }
    // Skid-steer width aggregate apron at the eastern depot, and fine,
    // weathered concrete slabs at the service entrance into the rotunda.
    for(int I=0;I<8;++I)for(int J=0;J<3;++J)
    {
        const double X=379.38+1.71*I,Y=-.75-1.82*J;
        const V C=P(X,Y)+Z*.097;
        Ground.Panel(C,North*.848,East*.901,Col(0x948e80,.94+.06*std::sin(I+J*3.)));
    }
    for(int I=0;I<3;++I)for(int J=0;J<8;++J)
    {
        const V C=Origin+V(376.25+1.73*I,-41.57+1.84*J,12.264);
        Ground.Panel(C,North*.856,East*.916,Col(0x95918c,.96+.057*std::sin(I*2.+J)));
    }
}

