// Local vehicle frame in metres. Positive X points forward, Y to the right.
// The open cockpit has a central driving position and a separate right forearm.
static V SportPivot(int Type)
{
    return V(-.128,.342,Type==1?.934:.913);
}

static Tint SportSkin(int Type)
{
    return Col(Type==1?0xf0aa78:0xc58157);
}

static void SportOval(Batch& B,V Mid,V Size,Tint Colour)
{
    auto Point=[&](int I,int J){
        const double A=I*UE_TWO_PI/10.,L=J*UE_PI/6.;
        return Mid+V(Size.X*std::cos(A)*std::cos(L),Size.Y*std::sin(A)*std::cos(L),Size.Z*std::sin(L));
    };
    for(int I=0;I<10;++I){
        B.Tri(Mid-Z*Size.Z,Point(I+1,-2),Point(I,-2),Colour);
        for(int J=-2;J<2;++J)B.Quad(Point(I,J),Point(I+1,J),Point(I+1,J+1),Point(I,J+1),Colour);
        B.Tri(Point(I,2),Point(I+1,2),Mid+Z*Size.Z,Colour);
    }
}

// Articulate about the elbow. With no rotation the wrist and finger point up.
// A small watch, a curled thumb and shaded gaps separate the folded fingers.
static void SportHand(Batch& B,int Type)
{
    const Tint Skin=SportSkin(Type),Light=Col(Type==1?0xffc394:0xe7a070);
    const Tint Fold=Col(Type==1?0xa75b41:0x84412c);
    const V Elbow(0.,0.,0.),Wrist(-.035,.103,.345),Axis=Wrist.GetSafeNormal();
    const V Across(.65,.7599,0.),Back(-.7599,.65,0.);
    B.Pole(Elbow,Wrist*.37,.059,.062,Skin,10);
    B.Pole(Wrist*.37,Wrist,.062,.041,Skin,10);
    B.Pole(Wrist-Axis*.059,Wrist-Axis*.016,.050,.047,Col(0x161b24),12);
    B.Pole(Wrist-Axis*.022,Wrist-Axis*.015,.048,.047,Col(0xe3b168),12);
    B.Box(Wrist-Axis*.039+Back*.045,Across*.019,-Back*.007,Z*.018,Col(0xf1c771));
    auto At=[&](double D,double H,double U){return Wrist+Across*D+Z*H+Back*U;};
    const V Palm=At(0.,.067,0.);
    B.Box(Palm,Across*.075,Back*.041,Z*.052,Skin);
    B.Pole(Wrist-Axis*.014,Palm,.041,.058,Skin,9);
    for(int J=0;J<4;++J){
        const double D=(J-1.5)*.042,H=J==3?.109:.121;
        const V Base=At(D,H,.009);
        B.Pole(At(D,.041,.012),Base,.020,.021,Light,8);
        SportOval(B,Base,V(.022,.022,.022),Skin);
        if(J==1){
            const V Bend=At(D-.002,H+.071,.008);
            const V Tip=At(D-.004,H+.141,.001);
            B.Pole(Base,Bend,.021,.020,Skin,9);
            B.Pole(Bend,Tip,.020,.0175,Light,9);
            SportOval(B,Tip,V(.0178,.0178,.018),Light);
            B.Box(Tip+Back*.016-Z*.012,Across*.011,Back*.002,Z*.014,Col(0xffd1aa));
        }else{
            B.Pole(Base,Base-Back*.057,.021,.020,Skin,8);
            B.Pole(Base-Back*.055,Base-Back*.056-Z*.049,.019,.016,Fold,8);
        }
    }
    B.Pole(At(-.058,.052,-.01),At(-.083,.078,-.038),.031,.023,Skin,8);
    B.Pole(At(-.083,.078,-.038),At(-.027,.101,-.055),.024,.019,Light,8);
}

static void SportBody(Batch& B,int Type)
{
    const bool Wedge=Type==2;
    const V X(1.,0.,0.),Y(0.,1.,0.);
    const uint32 Dye=Wedge?0xc4ec1c:0xf51c19;
    const Tint Paint=Col(Dye),Shade=Col(Dye,.62),Gleam=Col(Wedge?0xe3ff57:0xff5040);
    const Tint Coal=Col(0x10141d),Carbon=Col(0x242830),Metal=Col(0x838d96);
    const Tint Lamp=Col(0xff2014),Hot=Col(0xff8b63),Ice=Col(0xe8faff),Skin=SportSkin(Type);
    auto Block=[&](double L,double D,double H,double Length,double Width,double Height,Tint T){
        B.Box(V(L,D,H),X*(Length*.5),Y*(Width*.5),Z*(Height*.5),T);
    };
    // Two distinct silhouettes. A section's inner edge bounds the cockpit.
    struct Slice{double L,Width,Shoulder,Deck;};
    const Slice Rounded[]={
        {-2.30,.818,.756,.791},{-2.14,.975,.834,.854},{-1.85,1.01,.876,.865},
        {-1.39,1.035,.921,.851},{-.99,.989,.889,.813},{-.64,.951,.822,.795},
        {-.29,.923,.775,.716},{.23,.927,.749,.705},{.56,.945,.747,.711},
        {.97,.976,.778,.671},{1.4,1.011,.818,.625},{1.88,.948,.688,.546},
        {2.19,.844,.488,.481},{2.33,.62,.392,.433}};
    const Slice Angular[]={
        {-2.30,.952,.828,.849},{-2.14,1.005,.847,.866},{-1.85,1.03,.86,.855},
        {-1.39,1.045,.853,.834},{-.99,1.028,.849,.802},{-.64,.975,.835,.79},
        {-.29,.943,.819,.72},{.23,.939,.774,.695},{.56,.948,.748,.660},
        {.97,.993,.766,.608},{1.4,1.008,.797,.547},{1.88,.962,.591,.461},
        {2.19,.917,.451,.421},{2.33,.773,.382,.388}};
    const Slice* Shape=Wedge?Angular:Rounded;
    const double Wheels[]={-1.39,1.40};
    Block(0.,0.,.183,4.4,1.46,.131,Coal);
    Block(0.,0.,.362,4.46,1.36,.334,Carbon);
    for(double S:{-1.,1.}){
        auto Side=[&](V P,V Q,V R,V T,Tint Ink){
            if(S>0.)B.Quad(P,Q,R,T,Ink);else B.Quad(T,R,Q,P,Ink);
        };
        auto SkinAt=[&](double L,V* P){
            int K=1;
            while(K<13 && Shape[K].L<L)++K;
            const Slice& A=Shape[K-1];
            const Slice& C=Shape[K];
            const double F=(L-A.L)/(C.L-A.L);
            const double W=FMath::Lerp(A.Width,C.Width,F);
            const double H=FMath::Lerp(A.Shoulder,C.Shoulder,F);
            const double D=FMath::Lerp(A.Deck,C.Deck,F);
            const double R=FMath::Min(std::abs(L-Wheels[0]),std::abs(L-Wheels[1]));
            const double Foot=R<.365?.336+std::sqrt(.365*.365-R*R):.151;
            const double Arch=FMath::Clamp((Foot-.15)/.54,0.,1.);
            const double Belt=FMath::Max(H-.079,Foot+.024);
            P[0]=V(L,W*S*(.943+.048*Arch),Foot);
            P[1]=V(L,W*S*(.984+.013*Arch),Foot+(Belt-Foot)*.31);
            P[2]=V(L,W*S,Belt);
            P[3]=V(L,W*S*(Wedge?.967:.956),H);
            P[4]=V(L,W*S*(Wedge?.803:.849),H+(Wedge?.004:.021));
            P[5]=V(L,.525*S,D);
            P[6]=V(L,0.,D+.008);
        };
        const Tint Colours[]={Shade,Paint,Col(Dye,.92),Gleam,Paint,Paint};
        auto Strip=[&](double A,double C){
            V P[7],Q[7];SkinAt(A,P);SkinAt(C,Q);
            for(int K=0;K<6;++K){
                if(K==5 && A>=-.64 && C<=.56){
                    Side(P[5]-Z*.28,P[5],Q[5],Q[5]-Z*.28,Carbon);
                    continue;
                }
                const int Base=B.P.Num();
                Side(P[K],P[K+1],Q[K+1],Q[K],Colours[K]);
                if(K==1){
                    // The curved sill reflects the road below the shoulder.
                    B.Colours[Base+(S>0.?0:3)]=Col(Dye,.71);
                    B.Colours[Base+(S>0.?3:0)]=Col(Dye,.71);
                }
            }
            Side(P[0]-Y*(.26*S),P[0],Q[0],Q[0]-Y*(.26*S),Coal);
        };
        // Follow the tyre arcs instead of drawing wheels over closed side panels.
        double Prev=Shape[0].L;
        for(int I=1;I<=13;++I){
            const double End=Shape[I].L;
            const int Steps=FMath::Max(1,FMath::CeilToInt32((End-Prev)*21.));
            const double Start=Prev;
            for(int J=1;J<=Steps;++J){
                const double Next=J==Steps?End:FMath::Lerp(Start,End,double(J)/Steps);
                Strip(Prev,Next);
                Prev=Next;
            }
        }
        for(double L:Wheels){
            auto Rim=[&](int J,double D){
                const double T=UE_PI*J/18.;
                const double U=L+.37*std::cos(T);
                V P[7];SkinAt(U,P);
                return V(U,P[2].Y+D*S,.336+.37*std::sin(T));
            };
            for(int J=0;J<18;++J){
                B.Pole(Rim(J,.004),Rim(J+1,.004),.012,.012,Shade,5);
                Side(Rim(J,-.211),Rim(J,.003),Rim(J+1,.003),Rim(J+1,-.211),Coal);
            }
        }
        Block(.005,.924*S,.16,1.91,.115,.085,Carbon);
        Block(.043,.983*S,.20,1.817,.020,.028,Gleam);
        // A deep inlet ahead of the rear axle and a contrasting lower blade.
        auto Flank=[&](double L,double H){
            V P[7];SkinAt(L,P);
            return V(L,P[2].Y+S*.006,H);
        };
        const V A=Flank(-.96,.679),C=Flank(-.782,.24);
        const V D=Flank(Wedge?.645:-.241,Wedge?.239:.413),E=Flank(Wedge?.252:-.469,Wedge?.413:.672);
        Side(C,A,E,D,Coal);
        B.Pole(C,D,.020,.015,Shade);
        B.Pole(E,D,.022,.012,Gleam);
        for(int K=0;K<3;K++){
            const V U=FMath::Lerp(C,A,.20+K*.18)+Y*(.019*S);
            B.Pole(U,U+X*.148-Z*.009,.009,.009,Carbon,5);
        }
        B.Pole(Flank(.574,.267),Flank(.444,.672),.006,.006,Carbon,5);
        B.Pole(Flank(-.273,.663),Flank(-.129,.660),.014,.014,Carbon);
        B.Pole(Flank(.406,.677),V(.352,1.038*S,.847),.026,.018,Carbon);
        SportOval(B,V(.341,1.061*S,.865),V(.096,.114,.053),Paint);
        Block(.269,1.063*S,.869,.028,.158,.065,Col(0x6698af));
        // Winglets and the two swept running lights.
        B.Pole(V(1.71,.864*S,Wedge?.676:.743),V(2.19,.691*S,.479),.039,.022,Ice,8);
        B.Pole(V(1.72,.82*S,Wedge?.661:.735),V(2.175,.657*S,.481),.018,.019,Col(0x88bbdf),6);
        if(Wedge)B.Pole(V(1.932,.777*S,.588),V(1.908,.585*S,.522),.021,.015,Ice);
        Block(2.17,.634*S,.211,.242,.437,.154,Coal);
        Block(-2.247,.664*S,.275,.122,.484,.241,Shade);
        // Headrest fairings, side rails, a segmented windscreen and wind deflectors.
        B.Pole(V(-1.47,.46*S,.829),V(-.678,.444*S,.94),.045,.133,Paint,9);
        B.Pole(V(-.64,.514*S,.805),V(.538,.515*S,.708),.041,.033,Coal);
        B.Pole(V(.57,.509*S,.68),V(.097,.454*S,1.106),.027,.023,Carbon);
        B.Pole(V(.097,.454*S,1.106),V(.140,0.,1.123),.023,.021,Metal);
        V P(.553,.519*S,.693),Q(.096,.448*S,1.091),R(.14,0.,1.11),T(.623,0.,.708);
        Side(P,Q,R,T,Col(0x466576));Side(T,R,Q,P,Col(0x233947));
        B.Pole(Q+X*.008,R+X*.008,.009,.009,Col(0xa1c6d1));
    }
    // Vented deck and a recessed diffuser at the rear.
    Block(-1.404,0.,.845,1.277,.716,.073,Coal);
    for(int J=0;J<8;++J)Block(-1.985+J*.163,0.,.896,.114,.682,.024,Col(J%2?0x383e48:0x30353e));
    Block(2.26,0.,.263,.145,1.325,.291,Shade);
    Block(2.342,0.,.248,.016,.957,.149,Coal);
    Block(2.215,0.,.127,.367,1.746,.050,Carbon);
    const double Width=Wedge?1.884:1.635;
    Block(-2.263,0.,.465,.087,Width,.604,Paint);
    Block(-2.274,0.,.232,.203,1.472,.201,Coal);
    Block(-2.316,0.,.644,.056,Width,.212,Carbon);
    Block(-2.33,0.,.432,.072,.472,.131,Ice);
    Block(-2.369,-.210,.432,.012,.043,.130,Col(0x1446a2));
    for(int J=-3;J<=3;++J)Block(-2.38,.042*J,.43,.014,.023,.063,Carbon);
    for(int J=-4;J<=4;++J)Block(-2.259,.154*J,.182,.332,.026,.168,Carbon);
    for(double S:{-1.,1.}){
        if(Wedge){
            for(int J=0;J<3;++J){
                V C(-2.351,(.362+.187*J)*S,.641);
                B.Pole(C-Y*(S*.108),C,.017,.017,Lamp);
                for(double U:{-1.,1.})B.Pole(C,C+Y*(S*.079)+Z*(U*.062),.016,.016,Hot);
            }
            Block(-2.256,.664*S,.864,.141,.505,.065,Paint);
            B.Box(V(-2.098,.619*S,.955),X*.081,Y*.024,Z*.131,Coal);
            Block(-2.221,.972*S,1.106,.295,.031,.168,Carbon);
        }else{
            for(double Offset:{.439,.681}){
                const V C(-2.36,Offset*S,.645);
                auto RingPoint=[&](int K){return C+Y*(.084*std::cos(UE_TWO_PI*K/14.))+Z*(.084*std::sin(UE_TWO_PI*K/14.));};
                for(int J=0;J<14;++J)B.Pole(RingPoint(J),RingPoint(J+1),.017,.017,J<7?Hot:Lamp,5);
                B.Panel(C,Z*.044,Y*.044,Lamp);
            }
        }
        for(double D:{.463,.593}){
            V Cap(-2.441,D*S,.245);
            B.Pole(Cap,Cap+X*.196,.062,.057,Metal,12);
            B.Pole(Cap,Cap+X*.169,.049,.046,Coal,12);
            B.Panel(Cap+X*.034,Z*.046,Y*.046,Coal);
        }
    }
    if(Wedge)Block(-2.208,0.,1.077,.265,1.955,.048,Carbon);
    else Block(-2.277,0.,.796,.104,1.626,.054,Gleam);
    Block(-2.351,0.,.646,.019,.382,.024,Lamp);

    // Bucket seat, left hand on the steering wheel and a turned head.
    const Tint Shirt=Col(Wedge?0x263348:0xe9e9dd);
    Block(-.426,0.,.811,.161,.555,.436,Carbon);
    SportOval(B,V(-.454,0.,1.017),V(.11,.166,.149),Coal);
    SportOval(B,V(-.197,0.,.808),V(.181,.245,.277),Shirt);
    B.Pole(V(-.195,0.,.938),V(-.198,0.,1.125),.083,.069,Skin,9);
    const V Neck(-.183,0.,1.155);
    const V Nose(.726,.688,0.),Ear(-.688,.726,0.);
    SportOval(B,Neck,V(.132,.128,.158),Skin);
    SportOval(B,Neck-Nose*.033+Z*.073,V(.136,.139,.116),Col(Wedge?0x271d19:0x49302a));
    SportOval(B,Neck+Nose*.128,V(.032,.031,.029),Skin);
    for(double S:{-1.,1.}){
        SportOval(B,Neck+Ear*(S*.122),V(.025,.029,.045),Skin);
        const V Lens=Neck+Nose*.119+Ear*(.059*S)+Z*.027;
        B.Box(Lens,Nose*.018,Ear*.059,Z*.035,Coal);
        B.Box(Lens+Nose*.019,Nose*.004,Ear*.046,Z*.022,Col(0x2482a5));
        B.Pole(Lens+Ear*(S*.052),Neck+Ear*(S*.128)+Z*.021,.011,.012,Coal);
    }
    B.Pole(Neck+Nose*.117-Z*.049-Ear*.036,Neck+Nose*.117-Z*.043+Ear*.036,.009,.008,Col(0x792f24));
    const V Wheel(.238,0.,.853);
    auto Grip=[&](int K){const double A=UE_TWO_PI*K/18.;return Wheel+Y*(.179*std::cos(A))+(Z-X*.213)*(.165*std::sin(A));};
    for(int J=0;J<18;++J)B.Pole(Grip(J),Grip(J+1),.016,.016,Coal,6);
    B.Pole(Wheel-Y*.165,Wheel+Y*.165,.020,.020,Metal);
    for(double S:{-1.,1.}){
        const V Shoulder(-.207,.183*S,.953);
        const V Joint=S<0.?V(-.036,-.238,.807):SportPivot(Type);
        SportOval(B,Shoulder,V(.109,.105,.105),Shirt);
        B.Pole(Shoulder,Joint,.093,.064,Shirt,9);
        SportOval(B,Joint,V(.066,.064,.065),Skin);
        if(S<0.){
            B.Pole(Joint,Grip(8),.064,.042,Skin,9);
            SportOval(B,Grip(8),V(.058,.053,.048),Skin);
        }
    }
}
