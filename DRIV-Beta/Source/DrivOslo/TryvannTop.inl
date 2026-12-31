#include "Try50Summit.h"
// Local XY in metres relative to the old end of Tryvannsveien. The two
// lanes are sampled in increasing station order. Only the western lane
// runs through the one-way parking circuit, so its physical length differs.
namespace ValleyArt
{
static double TopRise(double X)
{
    return 2.*FMath::SmoothStep(0.,93.,X)+10.3*FMath::SmoothStep(235.,372.,X);
}

#include "TryvannLifts.inl"
#include "Try50Facilities.inl"

static void ParkedCar(Batch& B,V Base,double Heading,int Id)
{
    const V X=Dir(Heading),Y=V::CrossProduct(Z,X);
    const uint32 Palette[]={0x3c5264,0xe5e4d8,0x9f392a,0x536561,0x949ca1,0x2c343b,0xa69980};
    const Tint Body=Col(Palette[Id%7]),Window=Col(0x263c49),Tyre=Col(0x202329),Chrome=Col(0xbac1c1);
    const double H=Id%3==1?1.67:1.47;
    auto P=[&](double A,double C,double D){return Base+X*A+Y*C+Z*D;};
    auto Block=[&](double A,double C,double D,double Length,double Width,double Height,Tint F){
        B.Box(P(A,C,D),X*(Length*.5),Y*(Width*.5),Z*(Height*.5),F);
    };
    Block(0.,0.,.29,4.24,1.78,.23,Tyre);
    Block(0.,0.,.62,4.47,1.83,.54,Body);
    Block(-.24,0.,H,2.08,1.48,.088,Body);
    Block(1.73,0.,.89,.96,1.79,.087,Body);
    for(double Side:{-1.,1.}){
        const double A=Side>0.?1.52:-2.15;
        const double Roof=Side>0.?.80:-1.28;
        V L=P(A,-Side*.89,.89),R=P(A,Side*.89,.89);
        V U=P(Roof,Side*.73,H),W=P(Roof,-Side*.73,H);
        B.Quad(L,R,U,W,Window);
        B.Pole(L,W,.055,.047,Body);
        B.Pole(R,U,.055,.047,Body);
        auto Glass=[&](double End,double High){
            return High>0.?P(End>0.?.80:-1.28,Side*.73,H):P(End>0.?1.52:-2.15,Side*.89,.89);
        };
        B.Quad(Glass(Side,-1.),Glass(-Side,-1.),Glass(-Side,1.),Glass(Side,1.),Window);
        B.Pole(P(-.22,Side*.895,.89),P(-.22,Side*.74,H),.055,.057,Tyre);
        Block(.96,Side*.965,.99,.18,.22,.11,Body);
        Block(-.33,Side*.918,.55,3.72,.026,.071,Tyre);
        Block(-.17,Side*.923,.83,.18,.029,.034,Chrome);
        Block(-1.32,Side*.923,.83,.18,.029,.034,Chrome);
        if(Id%5==0)
        {
            Block(-.23,Side*.62,H+.084,1.76,.065,.084,Tyre);
            if(Side>0.)for(double End:{-.91,.42}) Block(End,0.,H+.123,.084,1.53,.073,Chrome);
        }
        Block(2.24,Side*.61,.74,.03,.48,.12,Col(0xfff4cd));
        Block(-2.24,Side*.67,.76,.032,.38,.19,Col(0xc32921));
        Block(2.24*Side,0.,.54,.041,.53,.12,Col(0xe6e5de));
        for(double Axle:{-1.40,1.39}){
            V C=P(Axle,Side*.76,.336);
            B.Pole(C,C+Y*(.209*Side),.342,.342,Tyre,14);
            for(int J=0;J<14;J++){
                V Hub=C+Y*(.21*Side);
                auto Rim=[&](int I){double A=I*UE_TWO_PI/14.;return X*std::cos(A)+Z*std::sin(A);};
                B.Tri(Hub,Hub+Rim(J+1)*.342,Hub+Rim(J)*.342,Tyre);
                B.Tri(Hub,Hub+Rim(J)*.342,Hub+Rim(J+1)*.342,Tyre);
                Hub+=Y*(.005*Side);
                B.Tri(Hub,Hub+Rim(J)*.213,Hub+Rim(J+1)*.213,Chrome);
                B.Tri(Hub,Hub+Rim(J+1)*.213,Hub+Rim(J)*.213,Chrome);
            }
        }
    }
}

static void Crest(USceneComponent* Land,Batch& B,Batch& Paint,Batch* Foliage,const V& Origin,const TArray<V>& East,const TArray<V>& West)
{
    const V X(1.,0.,0.),Y(0.,1.,0.);
    const Tint Tar=Col(0x545454),White=Col(0xccc8b7),Navy=Col(0x112948),Sky=Col(0x52c9ec);
    auto P=[&](double A,double C,double Lift=0.){return Origin+V(A,C,TopRise(A)+Lift);};
    auto Road=[&](const TArray<V>& Lane,bool Back){
        const int N=Lane.Num()-1;
        auto Forward=[&](int I){return (Lane[FMath::Min(N,I+1)]-Lane[FMath::Max(0,I-1)]).GetSafeNormal();};
        auto Side=[&](int I){return V::CrossProduct(Z,Forward(I)).GetSafeNormal();};
        auto Edge=[&](int I,double Lateral,double Lift=0.){
            V T=Lane[I]+Side(I)*Lateral;
            T.Z=Origin.Z+TopRise(T.X-Origin.X)+Lift+(Back?.006:0.);
            return T;
        };
        auto Width=[&](int I){
            const double D=Lane[I].X-Origin.X;
            return 1.82+.91*FMath::SmoothStep(52.,72.,D)+.52*FMath::SmoothStep(330.,365.,D);
        };
        for(int I=0;I<N;I++){
            const double A=Width(I),C=Width(I+1);
            auto Stripe=[&](double L,double H,double M,double K,Tint F,double Lift){
                B.Quad(Edge(I,L,Lift),Edge(I+1,M,Lift),Edge(I+1,K,Lift),Edge(I,H,Lift),F);
            };
            // Join the parking lane to the ordinary left side of the road.
            // Stop suppressing the inside shoulder where the lanes actually
            // separate. West 21 and East 32 mark the start of the fork.
            const bool Joined=Back?I<21:I<32;
            const bool Rejoined=Back?(I>=164 && I<171):(I>=141 && I<152);
            const double Split=FMath::SmoothStep(43.,69.,Lane[I].X-Origin.X);
            const double L=Back?-A:-A-.27*(1.-Split),H=Back?A+.27*(1.-Split):A;
            const double M=Back?-C:-C-.27*(1.-Split),K=Back?C+.27*(1.-Split):C;
            const double Arrival=FMath::SmoothStep(.0,68.,Lane[I].X-Origin.X);
            Stripe(L,H,M,K,Col(0x505256,.76+.21*Arrival+.011*std::cos(I*.24)),0.);
            // The west aisle belongs to the parking area. Join the bays
            // directly to the guided lane with an apron and no inner kerb.
            const bool Bays=Back && I>=66 && I<113;
            if(Bays){
                auto Join=[&](int K){
                    V T=Edge(K,Width(K));
                    T.Y=Origin.Y-135.78;
                    T.Z=Origin.Z+2.-.078;
                    return T;
                };
                B.Quad(Edge(I,A),Edge(I+1,C),Join(I+1),Join(I),Tar);
            }
            for(int J:{-1,1}){
                if((Bays && J>0) || ((Joined || Rejoined) && J==(Back?1:-1)))continue;
                const double D=A*J,E=C*J;
                const double Fade=.88+.057*std::sin(I*.27+J*2.3)+.06*std::cos(.12*I);
                const bool InsideFork=J==(Back?1:-1) && (Back?I==21:I==32);
                if(!InsideFork)
                    Stripe(D-.19*J-.044,D-.19*J+.044,E-.19*J-.044,E-.19*J+.044,Col(0xe5e0d2,Fade),.018);
                const auto Lip=[&](int K,double U,double H){
                    const double WidthAt=Width(K)+U*(.89+.21*std::sin(K*.6+J)+.084*std::sin(K*1.53));
                    return Edge(K,J*WidthAt,H);
                };
                auto Bank=[&](double U,double H,double U1,double H1,Tint T){
                    const V L= Lip(I,U,H),R=Lip(I+1,U,H);
                    const V A0=Lip(I,U1,H1),A1=Lip(I+1,U1,H1);
                    if(J>0)B.Quad(L,R,A1,A0,T);else B.Quad(R,L,A0,A1,T);
                };
                Bank(.0,.0,.08,-.047,Col(0x454343));
                Bank(.08,-.047,.72,-.111,Col(0x897f71,1.+.038*std::cos(I*.76+J)));
                Bank(.72,-.111,1.16,-.254,Col(0x787253,.96+.052*std::sin(I*1.14)));
                // Individual pale and dark chips break the silhouette near the rider.
                for(int ChipIdx=0;ChipIdx<5;++ChipIdx)
                {
                    const double U=.16+.51*(.5+.5*std::cos(I*7.29+J*6.17+ChipIdx*1.39));
                    const V StartEdge=Lip(I,U,-.026-.105*U),R=Lip(I+1,U,-.026-.105*U);
                    const V Centre=StartEdge+(R-StartEdge)*((ChipIdx+.5)*.2);
                    const double Scale=.026+.024*(.5+.5*std::cos(I*2.89+ChipIdx*2.19));
                    const V T=Dir(I*.36+ChipIdx)*Scale,Q=V::CrossProduct(Z,T)*.77;
                    B.Tri(Centre-T,Centre+T,Centre+Q+Z*Scale*.47,Col(ChipIdx%2?0xada08b:0x5b544c,1.+.09*std::cos(I+ChipIdx*2.)));
                }
            }
            // Keep the painted guide arrows aligned to the physical lane, even
            // where the route leaves the parking area through the southern gate.
            if(I>2 && I<N-3 && (I%(Back?14:29)==1 || I==N-8)){
                const V F=Forward(I)*(Back?-1.:1.),S=Side(I)*(Back?-1.:1.);
                const V C0=Lane[I]+Z*.042;
                auto Point=[&](double A0,double B0){
                    V Q=C0+F*A0+S*B0;
                    Q.Z=Origin.Z+TopRise(Q.X-Origin.X)+.042;
                    return Q;
                };
                B.Quad(Point(-1.,-.135),Point(.18,-.135),Point(.18,.135),Point(-1.,.135),White);
                B.Tri(Point(-.14,-.60),Point(1.12,0.),Point(-.14,.60),White);
            }
        }
    };
    Road(East,false);Road(West,true);
    Try50LiftSlope(B,Foliage,Origin);
    SummerLifts(Paint,B,Origin);
    Try50Facilities(Paint,B,Origin);

    // Driving aisle, marked bays, lights and compact station wagons.
    // A worn edge to the paved parking surface at W4978271.
    B.Panel(P(171.,-103.,-.076),X*72.,Y*33.,Tar);
    for(int I=0;I<36;++I)
    {
        const double X0=99.+4.*I;
        const double Front=-74.+11.*FMath::SmoothStep(99.,224.,X0);
        const double End=-74.+11.*FMath::SmoothStep(99.,224.,X0+4.);
        if(End<=-70.)continue;
        B.Quad(P(X0,-70.,-.076),P(X0+4.,-70.,-.076),
               P(X0+4.,End,-.095),P(X0,FMath::Max(-70.,Front),-.095),Tar);
        B.Quad(P(X0,Front,-.095),P(X0+4.,End,-.095),
               P(X0+4.,End+1.6,-.26),P(X0,Front+1.6,-.26),Col(0x82796c));
    }
    // Low concrete wheel stops, strip drains and light pole collars.
    for(int I=0;I<50;++I)
    {
        if(I%10==0)continue;
        const V C=P(106.31+2.63*I,-134.49,.012);
        Paint.Box(C,X*.82,Y*.111,Z*.089,Col(0x8c857c,.95+.075*std::sin(I*2.3)));
        if(I%7==2)
        {
            const V G=C-Y*.91-Z*.069;
            B.Panel(G,X*.43,Y*.26,Col(0x403f3c));
            for(int J=-4;J<=4;++J)
                Paint.Panel(G+X*(J*.082)+Z*.013,X*.023,Y*.234,Col(0x777468));
        }
    }
    FRandomStream Rng(17423);
    for(int Row=0;Row<6;Row++){
        double E=-132.+Row*11.;
        for(int I=0;I<51;I++){
            double A=105.+I*2.63;
            B.Panel(P(A,E,-.054),X*.043,Y*2.49,Col(0xcdc8b4,.88+.07*std::sin(A*2.73+E)));
            if(I%10==0||I==50||Rng.FRand()>.185)continue;
            ParkedCar(Paint,P(A+1.32,E,-.073),.5*UE_PI*(Row%2?-1.:1.)+Rng.FRand()*.045,Rng.RandRange(0,76));
        }
    }
    // A Norwegian parking marker faces the riders entering the lot.
    {
        const V C=P(238.,-148.,2.21);
        Paint.Pole(C-Z*2.64,C,.052,.037,Col(0x818887));
        Paint.Box(C,X*.043,Y*.48,Z*.53,White);
        Paint.Panel(C+X*.051,Y*.442,Z*.49,Col(0x164a86));
        const V F=C+X*.057;
        Paint.Panel(F-Y*.151,Y*.053,Z*.325,White);
        Paint.Panel(F+Z*.274,Y*.19,Z*.051,White);
        Paint.Panel(F-Z*.009,Y*.19,Z*.051,White);
        Paint.Panel(F+Y*.151+Z*.137,Y*.054,Z*.148,White);
    }
    for(double A:{107.,148.,190.,231.})for(double E:{-135.,-72.}){
        V C=P(A,E,-.12);
        Paint.Box(C+Z*.086,X*.27,Y*.27,Z*.141,Col(0x827f76));
        Paint.Pole(C,C+Z*7.2,.104,.061,Col(0x68747e));
        Paint.Box(C+Z*7.2,X*.92,Y*.12,Z*.09,Col(0x434c50));
        for(double K:{-1.,1.}){
            Paint.Box(C+Z*7.08+X*(.73*K),X*.21,Y*.14,Z*.04,White);
            DrivStreet::Add(Land,(C+Z*7.04+X*(.73*K))*100.,X*K,DrivStreet::Type::Parking);
        }
    }
    // Tower plaza and the finish line cross the common tangent of both lanes.
    for(int J=0;J<72;J++){
        auto Rim=[&](int I){double A=I*UE_TWO_PI/72.;return P(389.24+20.7*std::cos(A),-35.+20.7*std::sin(A),-.078);};
        const V Lip0=Rim(J),Lip1=Rim(J+1);
        const V Hub=P(389.24,-35.,-.078);
        const V Inside0=Lip0+(Hub-Lip0)*.017,Inside1=Lip1+(Hub-Lip1)*.017;
        B.Tri(Hub,Inside0,Inside1,Col(0x858681));
        B.Quad(Inside0,Lip0,Lip1,Inside1,Col(0x9e9d94,1.+.035*std::sin(1.6*J)));
        B.Quad(Lip0-Z*.49,Lip1-Z*.49,Lip1,Lip0,Col(0x75756e));
    }
    for(int J=-8;J<8;J++)for(int K=0;K<3;K++)
        B.Panel(P(406.+(J+.5)*.38,-35.+(K-1)*.38,.032),X*.19,Y*.19,(J+K)%2?Navy:White);
    for(double A:{402.35,409.65}){
        V C=P(A,-35.);
        Paint.Box(C+Z*2.35,X*.23,Y*.22,Z*2.45,Navy);
        for(double D:{.75,1.12,3.87,4.24})
            Paint.Box(C+Z*D,X*.24,Y*.23,Z*.092,Sky);
    }
    Paint.Box(P(406.,-35.,4.68),X*3.94,Y*.26,Z*.51,Navy);
    Paint.Box(P(406.,-35.,4.19),X*3.94,Y*.27,Z*.044,Sky);
    // A raised sign uses the route alphabet without a pole across the lane.
    Sign(Paint,{25,P(406.,-34.66),-.5*UE_PI,0.,4.68,0.,TEXT("TRYVANNSTÅRNET")});
    Sign(Paint,{24,P(36.,-1.),-.38,0.,2.14,0.,TEXT("TRYVANNSTÅRNET")});
    Sign(Paint,{13,P(276.,-45.),UE_PI,0.,2.09,0.,TEXT("PARKERING")});
    Sign(Paint,{24,P(116.,-148.),UE_PI,0.,2.17,0.,TEXT("OSLO")});
    Sign(Paint,{13,P(58.,-13.),2.5,0.,2.13,0.,TEXT("TRYVANNSVEIEN")});
    for(int J=0;J<115;J++){
        const double A=31.+Rng.FRand()*376.;
        const double E=J%3==0?-164.-Rng.FRand()*16.:J%3==1?-56.-Rng.FRand()*8.:6.+Rng.FRand()*12.;
        if(E<0. && E>-100. && (A<85. || A>229.))continue;
        // Leave the chairlift exits and the service tracks clear. Keep the
        // trees behind the cable rather than between the road and the chairs.
        if(E>0. && A>72. && E<12.)continue;
        if(E>0. && ((A>131. && A<176.) || (A>194. && A<300.) || A>368.))continue;
        if(E< -160. && A>92. && A<310. && E> -174.)continue;
        OsloTree(Paint,Foliage,{1,P(A,E,-.94+Try50SummitRelief(A,E)),Rng.FRand()*6.,10.+9.*Rng.FRand(),1.9+Rng.FRand()*1.85,double(J*15+23),TEXT("")});
    }
    // Dense low firs and a timber rail trace the outer edge of the lot.
    for(int I=0;I<=32;I++){
        const double A=94.+I*4.7;
        const V C=P(A,-150.,-.25);
        Paint.Box(C+Z*.56,X*.079,Y*.081,Z*.58,Col(0x795938));
        if(I<32){
            V D=P(A+4.7,-150.,-.25);
            for(double H:{.58,.98})Paint.Pole(C+Z*H,D+Z*H,.078,.078,Col(0x967854),7);
        }
        OsloTree(Paint,Foliage,{1,P(A+Rng.FRand()*2.,-168.-Rng.FRand()*4.,-.88),Rng.FRand()*6.,
            4.+8.*Rng.FRand(),1.2+1.34*Rng.FRand(),double(I*41+71),TEXT("")});
    }
    // Clumps sit beyond the adjacent lift corridors and service pads.
    for(int I=0;I<48;++I)
    {
        const double A=352.+90.*Rng.FRand();
        const double E=I%2?-131.+Rng.FRand()*27.:28.+Rng.FRand()*16.;
        const V C=Origin+V(A,E,Try50SummitHeight(A,E)-1.61);
        OsloTree(Paint,Foliage,{1,C,Rng.FRand()*6.,6.+Rng.FRand()*9.,1.5+1.23*Rng.FRand(),double(I*81+4),TEXT("")});
    }
}
}

bool FDrivValley::ExtendToTower(USceneComponent* Land,TArray<FVector>& Path,TArray<FVector>& Up,TArray<FVector>& Down)
{
    using namespace ValleyArt;
    FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/tryvann-tarn.csv");
    if(!FPaths::FileExists(File))File=FPaths::ProjectContentDir()/TEXT("DrivData/tryvann-tarn.csv");
    TArray<FString> Lines,Parts;
    constexpr int Count=int(SummitLength/2.)+1;
    if(!FFileHelper::LoadFileToStringArray(Lines,*File) || Lines.Num()!=2*Count)return false;
    const V Origin=Path.Last()*.01;
    TArray<V> East,West;
    for(int I=0;I<2*Count;I++){
        if(Lines[I].ParseIntoArray(Parts,TEXT(","),false)!=3)return false;
        for(const auto& S:Parts)if(!S.IsNumeric())return false;
        V Q(FCString::Atod(*Parts[0]),FCString::Atod(*Parts[1]),FCString::Atod(*Parts[2]));
        if(Q.ContainsNaN() || Q.Size()>500. || std::abs(Q.Z-TopRise(Q.X))>.01)return false;
        auto& Lane=I<Count?East:West;
        Q+=Origin;
        if(!Lane.Num() && V::Dist(Q,Origin)>1.54)return false;
        if(Lane.Num() && std::abs(V::Dist2D(Lane.Last(),Q)-(I<Count?2.:2.974))>.03)return false;
        Lane.Add(Q);
    }
    if(V::Dist(East.Last(),West.Last())>.001)return false;
    for(int I=1;I<Count;I++){
        Path.Add(East[I]*100.);
        Up.Add(East[I]*100.);
        Down.Add(West[I]*100.);
    }
    auto* Canopy=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivCanopy.M_DrivCanopy"),nullptr,LOAD_NoWarn);
    Batch Ground,Details,Grove;
    Crest(Land,Ground,Details,Canopy?&Grove:nullptr,Origin,East,West);
    // Use the outside of each lane. The way back crosses the car park
    // instead of tracing the uphill line in reverse.
    for(int Side:{-1,1}){
        const auto& Lane=Side>0?East:West;
        for(int I=Side>0?13:33;I<Lane.Num()-13;I+=(Side>0?19:13)){
            const V Along=(Lane[I+1]-Lane[I-1]).GetSafeNormal2D();
            const V Out=V::CrossProduct(Z,Along)*double(Side);
            V Foot=Lane[I]+Out*4.21;
            bool Clear=true;
            for(const V& Q:East)if(V::DistSquared2D(Q,Foot)<13.7){Clear=false;break;}
            for(const V& Q:West)if(V::DistSquared2D(Q,Foot)<13.7){Clear=false;break;}
            if(!Clear)continue;
            Foot.Z=Origin.Z+TopRise(Foot.X-Origin.X)-.06;
            DrivStreet::Add(Land,(Foot-Out*2.22+Z*7.44)*100.,-Out,DrivStreet::Type::Added);
        }
    }
    if(Canopy){
        // Avoid both lanes and their shared tower plaza. Root the taller
        // clumps on the outer verge and let the smaller flowers break up
        // the edge of the asphalt.
        FRandomStream Verge(86539);
        auto OnAsphalt=[&](const V& A){
            for(const V& P:West)if(V::DistSquared2D(A,P)<5.*5.)return true;
            for(const V& P:East)if(V::DistSquared2D(A,P)<4.24*4.24)return true;
            return false;
        };
        for(int I=12;I<181;I++){
            const V Travel=(East[I+1]-East[I]).GetSafeNormal2D();
            const V Across=V::CrossProduct(Z,Travel);
            for(int S:{-1,1}){
                if(S<0 && I<41)continue;
                const double Density=.58+.25*std::sin(I*.23+S)+.17*std::cos(.075*I);
                for(int J=0;J<8;J++){
                    if(Verge.FRand()>Density)continue;
                    const V A=East[I]+Travel*(2.*Verge.FRand())+Across*(S*(3.88+.76*J+Verge.FRand()*1.58));
                    if(OnAsphalt(A))continue;
                    const double U=A.X-Origin.X,T=A.Y-Origin.Y;
                    if((U>346. && T< -30.) || (U>213. && U<221.) ||
                       (U>274. && U<285. && T> -29.))continue;
                    const V Base(A.X,A.Y,Origin.Z+TopRise(A.X-Origin.X)-.17);
                    const double H=.36+Verge.FRand()*(J>5?.89:.33);
                    const V Lateral=Dir(Verge.FRand()*6.28)*(.29+.36*H);
                    const int Tile=J>5?7:(I/11%4==0?12+I/44%4:8+J%3);
                    for(V Side:{Lateral,V::CrossProduct(Z,Lateral)})
                        OsloTuft(Grove,Base,Side,Z*H,Tile,J>5?0x778f47:0xc8ce98,1.,.26);
                }
            }
        }
        FRandomStream Scatter(145707);
        for(int I=0;I<530;I++){
            const double X=Scatter.FRand()*422.;
            const double Y=I%3?28.+Scatter.FRand()*130.:-162.-Scatter.FRand()*25.;
            if(Y<0. && X>88. && X<312. && Y> -178.)continue;
            if(Y>0. && ((X>125. && X<179. && Y<69.) || (X>180. && X<307. && Y<104.)))continue;
            const V P=Origin+V(X,Y,Try50SummitHeight(X,Y)-2.62);
            const V Width=Dir(I*2.395)*(3.+Scatter.FRand()*3.);
            const V Peak=Z*(11.+Scatter.FRand()*13.);
            const uint32 Hue=I%5?0x345540:0x788448;
            for(V Edge:{Width,V::CrossProduct(Z,Width)})
                OsloTuft(Grove,P,Edge,Peak,I%5?1:5,Hue,.93+.31*Scatter.FRand(),.23);
        }
        Grove.Submit(Land,Canopy,2200.);
    }
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    auto* Soil=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"));
    Ground.Submit(Land,Soil?Soil:Mat,2400.);
    Details.Submit(Land,Mat,2400.);
    return true;
}
