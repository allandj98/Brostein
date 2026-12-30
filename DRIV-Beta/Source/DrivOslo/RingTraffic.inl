// A circulating fleet on a fixed map, with a separate rigid transform for
// every semi-trailer. Positions are station-based, including at accelerated
// replay speeds. Pausing the game stops the traffic clock.
static UProceduralMeshComponent* MotorMesh(USceneComponent* Root,UMaterialInterface* Mat,int Style,int Kind)
{
    Batch B;
    const V X(1.,0.,0.),Y(0.,1.,0.);
    auto Block=[&](double L,double W,double H,double A,double D,double E,Tint T){
        B.Box(V(L,W,H),X*(A*.5),Y*(D*.5),Z*(E*.5),T);
    };
    const uint32 Enamel[]={0x2a405a,0xf5f4ed,0xb52423,0x697477,0x147573,0x824334,0x24272d,0x7297ac,0xe08a2f,0xf3f3f0};
    const Tint Paint=Col(Enamel[Style%10]),Glass=Col(0x263b4a),Black=Col(0x161b21),Rubber=Col(0x232529),
        Alloy=Col(0xb1b9bd),Brake=Col(0xf13024),Paper=Col(0xe1e6e6),Beam=Col(0xffffe9),Amber=Col(0xffa718);
    auto Axle=[&](double D,double W,double Radius){
        for(double Side:{-1.,1.}){
            V P=V(D,W*Side,Radius),N=Y*Side;
            B.Pole(P-N*.21,P+N*.043,Radius,Radius,Rubber,20);
            B.Pole(P+N*.043,P+N*.064,Radius,Radius*.92,Col(0x34373b),20);
            auto Cap=[&](double R,double Lift,Tint T){
                const V C=P+N*Lift;
                for(int J=0;J<16;J++){
                    auto At=[&](int K){return C+Z*(R*std::cos(UE_TWO_PI*K/16.))+X*(Side*R*std::sin(UE_TWO_PI*K/16.));};
                    B.Tri(C,At(J),At(J+1),T);
                }
            };
            Cap(Radius*.93,.065,Rubber);Cap(.707*Radius,.067,Col(0x11151a));
            Cap(.659*Radius,.069,Alloy);Cap(.597*Radius,.071,Col(0x343b42));
            Cap(.434*Radius,.073,Col(0x64696b));
            const int Spokes=Kind?8:Style%2?7:5;
            for(int K=0;K<Spokes;++K){
                const double A=K*UE_TWO_PI/Spokes;
                const V Axis=Z*std::cos(A)+X*(Side*std::sin(A));
                const V Tangent=V::CrossProduct(N,Axis);
                const V Centre=P+N*.077,Tip=Centre+Axis*(Radius*.63);
                const V L=Tangent*(Radius*(Kind?.114:.074)),R=L*1.39;
                B.Quad(Centre-L,Tip-R,Tip+R,Centre+L,Col(0xadb9c0,.93+.14*std::cos(A)));
                B.Quad(Centre-L+N*.002,Tip-R+N*.002,Tip+N*.002,Centre+N*.002,Col(0xdce3e6));
            }
            Cap(.212*Radius,.082,Alloy);Cap(.142*Radius,.084,Black);Cap(.081*Radius,.086,Alloy);
        }
    };
    if(Kind==7){
        // Narrow commuter motorcycle. The rider and both wheels share
        // the lane transform, including its lean at the corner apex.
        for(double D:{-.73,.73}){
            const V Centre=V(D,0.,.315);
            B.Pole(Centre-Y*.079,Centre+Y*.079,.315,.315,Rubber,20);
            for(double Side:{-1.,1.}){
                const V Hub=Centre+Y*(Side*.080);
                for(int J=0;J<20;++J){
                    const double A=Side*J*UE_TWO_PI/20.,Q=Side*(J+1)*UE_TWO_PI/20.;
                    const V R=Z*std::cos(A)+X*std::sin(A),E=Z*std::cos(Q)+X*std::sin(Q);
                    B.Quad(Hub+R*.223,Hub+R*.315,Hub+E*.315,Hub+E*.223,Rubber);
                    B.Quad(Hub+R*.201,Hub+R*.223,Hub+E*.223,Hub+E*.201,Alloy);
                    B.Tri(Hub,Hub+R*.114,Hub+E*.114,Alloy);
                    if(J%4==0)B.Pole(Hub,Hub+R*.216,.017,.012,Alloy,4);
                }
                B.Pole(Hub+Y*(Side*.025),V(D>0.?.47:-.08,.105*Side,D>0.?1.13:.47),.031,.034,Alloy);
            }
        }
        Block(-.19,0.,.503,.96,.35,.32,Black);
        Block(-.22,0.,.765,.91,.37,.16,Black);
        Block(.31,0.,.896,.47,.42,.31,Paint);
        Block(-.62,0.,.729,.36,.33,.09,Paint);
        Block(-.816,0.,.747,.05,.22,.07,Brake);
        Block(.612,0.,1.021,.18,.294,.194,Beam);
        B.Pole(V(.46,-.39,1.094),V(.46,.39,1.094),.021,.021,Black);
        const V Hip(-.154,0.,.91),Shoulder(.03,0.,1.343),Head(.111,0.,1.551);
        B.Pole(Hip,Shoulder,.159,.211,Col(0x293442),9);
        B.Pole(Shoulder,Head,.106,.085,Black);
        B.Pole(Head-Z*.14,Head+Z*.085,.136,.153,Paper,11);
        B.Pole(Head+Z*.085,Head+Z*.171,.153,.044,Paper,11);
        B.Pole(Head-Z*.046,Head+Z*.051,.159,.158,Glass,11);
        for(double Side:{-1.,1.}){
            const V Arm=Shoulder+Y*(.172*Side),Elbow=V(.192,.31*Side,1.12);
            const V Knee(.19,.205*Side,.603),Ankle(-.072,.221*Side,.301);
            B.Pole(Arm,Elbow,.086,.065,Black);
            B.Pole(Elbow,V(.46,Side*.317,1.094),.064,.056,Black);
            B.Pole(Hip+Y*(Side*.103),Knee,.116,.086,Col(0x323e57));
            B.Pole(Knee,Ankle,.083,.057,Col(0x263246));
            Block(-.044,Side*.224,.28,.241,.124,.112,Black);
            Block(.515,Side*.397,1.23,.063,.122,.089,Black);
            B.Pole(V(.443,Side*.311,1.095),V(.515,Side*.397,1.23),.011,.009,Alloy,4);
        }
    }else if(Kind==5 || Kind==6){
        // Short electric shuttle and panel van. The same compact wheelbase
        // keeps the envelope inside the mapped right-hand driving lane.
        const bool Bus=Kind==6;
        const double Rear=Bus?-3.01:-2.48,Front=Bus?2.87:2.48;
        const double Top=Bus?2.84:2.28,Half=Bus?1.079:.991;
        const double Mid=(Front+Rear)*.5,Length=Front-Rear;
        Block(Mid,0.,.41,Length,Half*1.85,.379,Black);
        Block(Mid,0.,.848,Length,Half*2.,.741,Paint);
        Block(Mid-.376,0.,(1.11+Top)*.5,Length-.76,Half*1.976,Top-1.11,Paint);
        Block(Mid-.217,0.,Top,Length-.6,Half*1.91,.134,Paper);
        if(Bus)Block(-.41,0.,Top+.162,2.19,1.51,.208,Col(0xc0c8cb));
        for(double Side:{-1.,1.}){
            const V SideAxis=Y*Side;
            const V Low=V(Front,Side*Half,1.139),High=V(Front-.71,Side*Half*.95,Top-.052);
            const V Sill=V(Front-1.54,Side*Half,1.139);
            B.Quad(Sill,Low,High,Sill+Z*(Top-1.191),Glass);
            B.Pole(Low,High,.049,.048,Paint,6);
            B.Pole(Sill,Sill+Z*(Top-1.191),.044,.044,Paint,6);
            B.Pole(Low-SideAxis*.244,Low+SideAxis*.14,.027,.031,Black,5);
            Block(Front-.22,Side*(Half+.103),1.35,.15,.13,.28,Black);
            Block(Front+.024,Side*Half*.758,.76,.069,.34,.184,Beam);
            Block(Rear-.025,Side*Half*.866,1.09,.058,.191,.68,Brake);
            Block(Rear-.054,Side*Half*.866,.962,.051,.19,.118,Amber);
            Block(Rear-.034,Side*Half*.423,Top-.652,.061,.718,.711,Glass);
            Block(Front-1.33,Side*(Half+.008),.947,.165,.043,.047,Black);
            Block(Mid,Side*(Half+.009),.63,Length*.98,.034,.067,Bus?Col(0xb4dd89):Alloy);
            if(Bus){
                for(int J=0;J<4;++J){
                    const double D=Rear+.597+1.021*J;
                    Block(D,Side*Half,1.928,.983,.055,1.179,Glass);
                    Block(D,Side*(Half+.03),2.236,.982,.023,.039,Alloy);
                }
            }else{
                Block(Rear+1.65,Side*Half,1.736,2.81,.013,.802,Col(0xe2e4e1));
                Block(Rear+1.65,Side*(Half+.01),1.311,2.91,.019,.034,Alloy);
            }
        }
        const V Glow=V(Front+.012,0.,1.151),High=V(Front-.705,0.,Top-.052);
        B.Quad(Glow-Y*Half,Glow+Y*Half,High+Y*(Half*.95),High-Y*(Half*.95),Glass);
        B.Pole(Glow,High,.021,.018,Black,5);
        Block(Front+.021,0.,.772,.072,.998,.298,Black);
        Block(Front+.07,0.,.633,.03,.483,.116,Paper);
        Block(Rear-.047,0.,.71,.038,.503,.119,Paper);
        Block(Rear-.028,0.,Top-.159,.039,.748,.083,Brake);
        if(Bus)Block(Front-.55,0.,Top-.121,.168,1.56,.249,Black);
        for(double D:{-1.59,1.66})Axle(D,Half-.069,.381);
    }else if(Kind==3 || Kind==4){
        SportBody(B,Kind-2);
        Axle(1.40,.916,.336);Axle(-1.39,.916,.336);
    }else if(Kind==2){
        // Local origin at the fifth wheel. The trailer rear is 10.9m behind it.
        Block(-4.72,0,2.59,12.38,2.49,2.95,Paper);
        Block(-4.72,0,1.11,12.4,2.50,.24,Black);
        Block(-4.72,0,4.05,12.42,2.52,.1,Alloy);
        Block(-4.72,0,.88,11.84,1.15,.34,Black);
        for(double S:{-1.,1.}){
            Block(-4.74,1.25*S,1.56,12.2,.04,.52,Paint);
            Block(-4.74,1.251*S,1.93,12.2,.041,.085,Paint);
            Block(-4.74,1.25*S,3.94,12.2,.04,.059,Paint);
            for(int K=0;K<10;K++){
                Block(-10.8+K*1.34,1.27*S,1.14,.105,.035,.065,Amber);
                Block(-10.8+K*1.34,1.251*S,2.88,.026,.024,1.86,Alloy);
            }
            Block(-4.27,1.11*S,.64,4.91,.10,.26,Alloy);
            Block(-10.945,.598*S,2.57,.086,1.17,2.72,Paint);
            Block(-11.,.598*S,2.57,.038,1.10,2.62,Paper);
            for(double D:{.28,.93})Block(-11.035,D*S,2.52,.06,.04,2.51,Alloy);
            Block(-11.,.92*S,.77,.15,.52,.21,Brake);
            Block(-11.09,1.10*S,.77,.035,.11,.19,Amber);
            Block(-11.,.93*S,1.2,.11,.57,.134,Amber);
            for(double H:{1.56,2.39,3.58})Block(-11.052,1.12*S,H,.035,.21,.065,Alloy);
            Block(-11.059,.41*S,1.77,.042,.296,.057,Black);
            Block(-11.085,.41*S,1.77,.017,.21,.026,Alloy);
        }
        Block(-11.,0,.48,.12,2.38,.145,Alloy);Block(-11.044,0,.77,.075,.52,.134,Paper);
        for(double D:{-9.67,-8.42,-7.17})Axle(D,1.135,.469);
    }else if(Kind==1){
        Block(-.18,0,.74,5.92,2.25,.46,Black);
        Block(1.42,0,2.22,2.61,2.39,3.30,Paint);
        Block(1.34,0,3.89,2.30,2.31,.34,Paint);
        Block(2.73,0,2.62,.08,2.27,1.02,Glass);
        Block(2.82,0,3.19,.28,2.40,.128,Black);
        Block(2.75,0,1.44,.11,1.87,1.04,Black);
        for(int J=0;J<5;J++)Block(2.824,0,1.02+.20*J,.042,1.84,.044,Alloy);
        Block(2.73,0,.68,.26,2.36,.364,Alloy);
        for(double S:{-1.,1.}){
            Block(1.58,1.20*S,2.60,1.9,.033,1.,Glass);
            Block(2.38,1.34*S,2.49,.19,.215,.48,Black);
            Block(-.80,1.04*S,.657,1.48,.34,.62,Alloy);
            Block(2.89,.868*S,.79,.07,.41,.18,Beam);
            Block(1.33,1.20*S,1.34,2.27,.04,.091,Paper);
            Block(.93,1.12*S,3.64,1.10,.15,.125,Amber);
        }
        for(double L:{1.62,-1.92})Axle(L,1.14,.49);
    }else{
        const bool Wagon=Style%3!=1;
        // Cross-sections give the paint a rounded shoulder, raked glass and a distinct tail.
        struct Section{double L,W,H,Roof;};
        const Section Sections[]={{-2.26,.80,.83,.91},{-2.08,.92,.92,Wagon?1.35:.96},{-1.54,.95,.96,Wagon?1.56:1.27},
            {-.96,.94,.94,Wagon?1.61:1.49},{.48,.93,.91,Wagon?1.55:1.47},{1.29,.93,.87,.95},{2.1,.86,.68,.76},{2.27,.73,.59,.65}};
        for(double S:{-1.,1.}){
            auto Shape=[&](const Section& Q,V* P){
                P[0]=V(Q.L,0.,.18);P[1]=V(Q.L,Q.W*.91*S,.18);P[2]=V(Q.L,Q.W*S,.36);
                P[3]=V(Q.L,Q.W*S,Q.H-.05);P[4]=V(Q.L,Q.W*.952*S,Q.H);
                P[5]=V(Q.L,Q.W*.773*S,Q.Roof-.025);P[6]=V(Q.L,0.,Q.Roof);
            };
            V P[7],Q[7];
            Shape(Sections[0],P);
            for(int J=1;J<8;J++){
                Shape(Sections[J],Q);
                for(int K=0;K<6;K++){
                    const bool Window=(K==4 && J>=2 && J<=5) || (K==5 && (J==5 || J==(Wagon?1:2)));
                    const int Start=B.P.Num();
                    Tint T=Window?Glass:K<=1?Black:Paint;
                    if(S>0.)B.Quad(P[K],P[K+1],Q[K+1],Q[K],T);
                    else B.Quad(P[K],Q[K],Q[K+1],P[K+1],T);
                    for(int I=Start;I<B.P.Num();++I){
                        const bool High=I==Start+2 || I==Start+(S>0.?1:3);
                        if(Window){
                            const double Light=(B.P[I].Z-.89)*1.57;
                            B.Colours[I]=Col(0x46647b,FMath::Clamp(.42+Light,.45,1.27));
                        }else if(K>=2){
                            const double Gain=K==2?(High?.985:.645):K==3?(High?1.20:1.08):High?1.06:.94;
                            B.Colours[I]=Col(Enamel[Style%10],Gain);
                        }
                    }
                    if(K==4 && J>=2 && J<=5){
                        const V Pad=Y*(S*.007);
                        B.Pole(P[4]+Pad,Q[4]+Pad,.014,.014,Alloy,5);
                        B.Pole(P[5]+Pad,Q[5]+Pad,.026,.026,Black,5);
                        if(J==2 || J==4 || J==5)
                            B.Pole(P[4]+Pad,P[5]+Pad,J==2?.063:.027,J==2?.085:.036,Black,6);
                    }
                }
                Shape(Sections[J],P);
            }
            B.Pole(V(-.35,.908*S,.933),V(-.35,.73*S,Wagon?1.57:1.46),.044,.048,Black);
            B.Pole(V(-.35,.945*S,.363),V(-.35,.941*S,.888),.006,.006,Black,4);
            B.Pole(V(-1.06,.947*S,.353),V(1.04,.941*S,.353),.017,.017,Col(0x474c52),5);
            B.Pole(V(.71,.84*S,.936),V(.74,1.02*S,.975),.034,.047,Black,5);
            Block(.78,1.00*S,.985,.184,.214,.091,Paint);
            Block(.683,1.01*S,.98,.017,.177,.073,Black);
            Block(.671,1.01*S,.981,.012,.148,.052,Col(0x7894a4));
            for(double D:{-1.44,1.43}){
                auto Rim=[&](int J){
                    const double A=J*UE_TWO_PI/24.;
                    return V(D+.373*std::cos(A),(.943-.019*std::cos(A)*(D>0.?1.:-1.))*S,.328+.373*std::sin(A));
                };
                for(int J=0;J<12;++J)B.Pole(Rim(J),Rim(J+1),.022,.022,Col(0x292c31),4);
            }
            for(double D:{-.92,.09})Block(D,.948*S,.775,.175,.026,.034,Alloy);
            Block(-2.255,.61*S,.739,.135,.397,.129,Brake);
            Block(-2.328,.61*S,.739,.022,.392,.082,Col(0x94131c));
            Block(-2.342,.61*S,.757,.011,.361,.024,Col(0xff7055));
            Block(-2.343,.498*S,.714,.012,.133,.026,Paper);
            Block(-2.314,.612*S,.272,.031,.162,.045,Brake);
            Block(2.201,.584*S,.54,.21,.416,.126,Beam);
        }
        Block(2.227,0,.41,.111,1.46,.443,Paint);
        Block(-2.228,0,.535,.122,1.60,.666,Paint);
        for(double S:{-1.,1.}){
            Block(2.298*S,0,.391,.068,1.39,.184,Black);
            Block(2.343*S,0,.408,.042,.509,.119,Paper);
        }
        Block(-2.277,0,.828,.096,.953,.047,Brake);
        Block(-2.298,0,.604,.031,.346,.035,Alloy);
        Block(-2.262,0,.221,.098,1.438,.057,Col(0x454a4d));
        if(Wagon){
            Block(-2.085,0,1.355,.109,1.47,.037,Paint);
            Block(-2.146,0,1.349,.023,.476,.029,Brake);
            B.Pole(V(-2.248,-.05,.949),V(-2.196,.52,1.069),.017,.012,Black,5);
        }
        Axle(1.43,.921,.327);Axle(-1.44,.921,.327);
    }
    auto* M=Part(Root,Mat,325.);
    M->SetMobility(EComponentMobility::Movable);
    M->CreateMeshSection(0,B.P,B.Id,B.N,B.UV,B.Colours,B.T,false);
    M->SetVisibility(false);
    M->RegisterComponent();
    return M;
}

static void MakeFleet(FDrivValley& World,USceneComponent* Root,UMaterialInterface* Mat)
{
    // Physical direction and lane are fixed per vehicle. The camera can
    // travel either way without reversing the traffic or swapping the median.
    for(int LaneIndex=0;LaneIndex<2;LaneIndex++)for(int J=0;J<16;J++){
        const bool Truck=J==1 || J==5 || J==10 || J==14;
        auto& Unit=World.Fleet.AddDefaulted_GetRef();
        Unit.TravelsWest=LaneIndex==1;
        Unit.Style=J;
        Unit.Sport=J==2?1:J==12?2:0;
        auto* Car=MotorMesh(Root,Mat,J,Truck?1:Unit.Sport?2+Unit.Sport:0);
        Unit.Body=Car;
        if(Truck)Unit.Trailer=MotorMesh(Root,Mat,J,2);
        if(Unit.Sport){
            Batch Hand;
            SportHand(Hand,Unit.Sport);
            auto* Arm=Part(Car,Mat,110.);
            Arm->SetMobility(EComponentMobility::Movable);
            Arm->CreateMeshSection(0,Hand.P,Hand.Id,Hand.N,Hand.UV,Hand.Colours,Hand.T,false);
            Arm->SetRelativeLocationAndRotation(SportPivot(Unit.Sport)*100.,FRotator(-87.,0.,-28.));
            Arm->SetVisibility(false);
            Arm->RegisterComponent();
            Unit.Arm=Arm;
        }
        Unit.Shift=J*60.+13.*std::sin(2.76*J)+LaneIndex*32.;
    }
    for(int J=0;J<12;J++){
        auto* Lamp=NewObject<UPointLightComponent>(Root->GetOwner());
        Lamp->SetupAttachment(Root);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetCastShadows(false);
        Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetIntensity(5800.f);
        Lamp->SetAttenuationRadius(1190.f);
        Lamp->SetLightColor((J%3)?FLinearColor(.91f,.96f,1.f):FLinearColor(1.f,.86f,.68f));
        Lamp->SetVisibility(false);
        Lamp->RegisterComponent();
        World.Lamps.Add(Lamp);
    }
}

static void MoveFleet(FDrivValley& World,const TArray<V>& Path,double S,double Time)
{
    const int Cell=FMath::FloorToInt32(S/8.);
    auto Tunnel=[&](double L){return (L>=4798. && L<=4840.) || (L>=6478. && L<=6972.) || (L>=10320. && L<=(World.Through?11670.:11642.)) || (World.Through && L>=13092. && L<=13228.);};
    const bool Continuous=World.FleetTime>=0. && Time>=World.FleetTime && Time-World.FleetTime<.8 &&
        FMath::Abs(World.FleetStation-S)<28. && World.Westbound==World.FleetWest;
    if(!Continuous){
        World.SprayVehicle=-1;World.SprayTime=-1000.;
    }
    if(Cell!=World.LampCell || World.Westbound!=World.FleetWest){
        World.LampCell=Cell;
        for(int J=0;J<World.Lamps.Num();J++)if(auto* Light=World.Lamps[J].Get()){
            const int Index=(Cell+(World.Westbound?2-J:J-2))*4;
            const bool On=Tunnel(Index*2.);
            Light->SetVisibility(On);
            if(On){
                const double Centre=(World.Westbound && Index>3000)?-10.27:0.;
                Light->SetWorldLocation(FOsloFrame(Path,Index).Pt(Centre+((Index%8)?1.39:-1.39),4.69)*100.);
            }
        }
    }
    auto Lane=[&](double L,double Offset){
        const double U=L*.5;
        const int K=FMath::FloorToInt32(U);
        FOsloFrame F(Path,K),G(Path,K+1);
        return FMath::Lerp(F.Pt(Offset,-.0095),G.Pt(Offset,-.0095),U-K)*100.;
    };
    for(int N=0;N<World.Fleet.Num();N++){
        auto& Unit=World.Fleet[N];
        auto* Body=Unit.Body.Get(); if(!Body)continue;
        auto* Trailer=Unit.Trailer.Get();
        auto* Arm=Unit.Arm.Get();
        const bool West=Unit.TravelsWest;
        const double D=West?-1.:1.;
        // Constant separation within each stream prevents a smaller vehicle
        // catching the tail of a truck. Recycle only beyond draw distance.
        const double Advance=Time*(West?-18.45:19.2);
        const double Station=S-480.+FMath::Fmod(960.*2000000.+Unit.Shift+Advance-S+480.,960.);
        const double Gap=(Station-S)*D;
        const bool Visible=(Unit.Style%4)<World.RenderCars &&
                           Station>World.Foot+138. && Station<World.Top-(World.Through?138.:21.) &&
                           FMath::Abs(Gap)<376.;
        if(Body->IsVisible()!=Visible)Body->SetVisibility(Visible);
        if(Trailer && Trailer->IsVisible()!=Visible)Trailer->SetVisibility(Visible);
        const bool SameWay=West==World.Westbound;
        if(Arm)Arm->SetVisibility(Visible && FMath::Abs(Gap)<76.);
        if(!Visible){Unit.PreviousGap=1.e6;continue;}
        const double Offset=West?-8.32:-1.95;
        const V P=Lane(Station,Offset);
        const V Axis=(Lane(Station+2.*D,Offset)-Lane(Station-2.*D,Offset)).GetSafeNormal();
        Body->SetWorldLocationAndRotation(P,Axis.Rotation());
        if(Trailer){
            const V Pin=P-Axis*158.;
            const V Bogie=Lane(Station-10.1*D,Offset);
            Trailer->SetWorldLocationAndRotation(Pin,(Pin-Bogie).Rotation());
        }
        if(Arm && Arm->IsVisible()){
            // Most convertible drivers react, but some passes are uneventful.
            const int Cycle=FMath::RoundToInt32((Station-Unit.Shift-Advance)/960.);
            const bool React=SameWay && (FMath::Abs(Cycle+Unit.Style)%4!=0);
            const double Up=React?FMath::SmoothStep(-12.,-4.,Gap)*(1.-FMath::SmoothStep(10.,18.,Gap)):0.;
            Arm->SetRelativeRotation(FRotator(-87.*(1.-Up),0.,-28.*(1.-Up)));
        }
        // Trigger once when the windscreen passes the bicycle. A time jump,
        // oncoming car or the rider overtaking a car must never cause spray.
        if(Continuous && SameWay && Unit.Style==6 && Unit.PreviousGap<1. && Gap>=1. &&
           Gap-Unit.PreviousGap<12. && Time-World.SprayTime>46.){
            World.SprayTime=Time;World.SprayVehicle=N;
            World.SpraySeed=FMath::RoundToInt32(Station*17.)+N;
        }
        if(World.SprayVehicle==N && Time-World.SprayTime<.4)
            World.SprayOrigin=P+Axis*112.+V::CrossProduct(Z,Axis)*37.+Z*105.;
        Unit.PreviousGap=Gap;
    }
    World.FleetStation=S;World.FleetTime=Time;World.FleetWest=World.Westbound;
}
