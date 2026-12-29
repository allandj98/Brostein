// Included in ValleyArt after OsloStores. Metres throughout.
namespace EnebakkTransit
{
struct RailPoint { double X,Y,H,S; int Bridge; };
struct RailRun { int First,Last; };
struct RailStop { int Run; double Begin,End; const TCHAR* Title; };
#include "EnebakkRails.inl"

static const Tint White=Col(0xf4f5ef),Ink=Col(0x18212a),Blue=Col(0x005baf),
    Zinc=Col(0x8d9ca2),Red=Col(0xdc293d),PanelGlass=Col(0x304651),
    Yellow=Col(0xffca40),Stone=Col(0x999995),Dark=Col(0x434c51);

static V Centre(int I){return V(Line[I].X,Line[I].Y,Line[I].H);}
struct Section
{
    V P,X,Y;
    V At(double Offset,double Height)const{return P+Y*Offset+Z*Height;}
};
static Section Sample(const RailRun& R,double D)
{
    int A=R.First,C=R.Last;
    while(C>A+1){
        const int K=(C+A)/2;
        if(Line[K].S<=D)A=K;else C=K;
    }
    const double U=FMath::Clamp((D-Line[A].S)/(Line[C].S-Line[A].S),0.,1.);
    auto Axis=[&](int I){return (Centre(FMath::Min(I+1,R.Last))-Centre(FMath::Max(I-1,R.First))).GetSafeNormal2D();};
    const V X=FMath::Lerp(Axis(A),Axis(C),U).GetSafeNormal2D();
    return {FMath::Lerp(Centre(A),Centre(C),U),X,V::CrossProduct(Z,X)};
}

static bool Room(const TArray<V>& Path,V P,double D)
{
    for(int I=0;I<Path.Num();++I){
        if(I>6600 && I<Path.Num()-365)I=Path.Num()-365;
        if(V::DistSquared2D(Path[I],P*100.)<D*D*10000.)return false;
    }
    return true;
}

// Continuous four-rail profile on sleepers. The outside yellow strip
// represents the covered conductor rail used in place of overhead wires.
static void Rails(Batch& B,const RailRun& R,int I,const TArray<V>& Path)
{
    const bool Span=Line[I].Bridge!=0;
    const double S=Line[I].S,T=Line[I+1].S;
    const Section A=Sample(R,S),C=Sample(R,T);
    auto Strip=[&](double L,double H,double U,double K,Tint Colour){
        B.Quad(A.At(L,H),C.At(L,H),C.At(U,K),A.At(U,K),Colour);
    };
    Strip(-4.54,-.23,4.54,-.23,Span?Dark:Col(0x685e57));
    for(int J=0;J<5;++J){
        const Section Tie=Sample(R,S+(T-S)*(.10+.2*J));
        for(double Sign:{-1.,1.})B.Panel(Tie.At(Sign*2.12,-.145),Tie.X*.128,Tie.Y*1.29,Stone);
    }
    for(double Sign:{-1.,1.}){
        for(double Gauge:{-.7175,.7175}){
            const double Y=Sign*2.12+Gauge;
            Strip(Y-.053,0.,Y+.053,0.,Col(0xc6c8c5));
            Strip(Y-.053,-.23,Y-.053,0.,Col(0x594335));
            Strip(Y+.053,0.,Y+.053,-.23,Col(0x604d43));
        }
        const double Side=Sign*4.54;
        Strip(Sign*3.52-.12,.126,Sign*3.52+.12,.126,Col(0xf0b648));
        Strip(Sign*3.52,.126,Sign*3.52,-.23,Dark);
        Strip(Sign*3.52,-.23,Sign*3.52,.126,Dark);
        if(!Span){
            const double H=Sign>0.?-.23:-14.,L=Sign>0.?-14.:-.23;
            const V Outside=A.Y*Sign;
            const V E=A.At(Side,-.19),F=C.At(Side,-.19);
            Strip(Side,H,Side,L,Col(0x77736a,.96+.026*std::sin(I*2.43)));
            // Retaining wall expansion joints, cap and trackside fence.
            B.Pole(E+Outside*.016,E+Outside*.016-Z*10.5,.034,.033,Col(0x464742),4);
            B.Pole(E,F,.124,.124,Stone,5);
            B.Pole(E,E+Z*1.14,.043,.043,Zinc,5);
            for(double J:{.38,.76,1.12})
                B.Pole(E+Z*J,F+Z*J,.024,.024,J>1.?Zinc:Dark,4);
            continue;
        }
        // Concrete edge beams, outer handrails and box girders.
        const V E=A.At(Side,0.),F=C.At(Side,0.);
        B.Pole(E-Z*.38,E+Z*1.28,.053,.047,Zinc,5);
        for(double H:{.41,.80,1.27})B.Pole(E+Z*H,F+Z*H,.037,.037,H>1.?Blue:Zinc,4);
        const double Outer=Sign*4.84;
        Strip(Outer,Sign>0.?.17:-1.12,Outer,Sign>0.?-1.12:.17,Stone);
        Strip(FMath::Min(Outer,Side),.17,FMath::Max(Outer,Side),.17,White);
        Strip(Side,Sign>0.?-.27:.17,Side,Sign>0.?.17:-.27,Dark);
        B.Pole(E-Z*1.12,F-Z*1.12,.124,.124,Dark,5);
    }
    if(Span){
        Strip(4.84,-1.12,-4.84,-1.12,Col(0x535b5b));
        if((I==R.First || !Line[I-1].Bridge || !Line[I+1].Bridge || I%5==0) && Room(Path,A.P,13.7)){
            B.Box(A.P-Z*1.43,A.X*.83,A.Y*4.62,Z*.36,Stone);
            for(double K:{-2.85,2.85}){
                const V Top=A.At(K,-1.76);
                B.Pole(Top-Z*15.,Top,.686,.823,Col(0x898984),10);
                B.Pole(Top-Z*.97,Top,.81,1.04,Stone,10);
            }
        }
    }
}

static void Roundel(Batch& B,V Foot,V N)
{
    const V P=Foot+Z*4.12;
    B.Pole(Foot,P,.071,.062,Zinc,7);
    B.Pole(P-N*.103,P+N*.103,.715,.715,Blue,20);
    for(double K:{-1.,1.}){
        const V X=N*K,Y=V::CrossProduct(Z,X),O=P+X*.104;
        for(int I=0;I<20;++I){
            auto Rim=[&](int J,double R){return O+(Y*std::cos(UE_TWO_PI*J/20.)+Z*std::sin(UE_TWO_PI*J/20.))*R;};
            B.Tri(O,Rim(I,.718),Rim(I+1,.718),Blue);
            B.Quad(Rim(I,.633),Rim(I,.673),Rim(I+1,.673),Rim(I+1,.633),White);
        }
        B.Panel(O+X*.015+Z*.334,Y*.411,Z*.095,White);
        B.Panel(O+X*.015-Z*.098,Y*.106,Z*.358,White);
    }
}

static void Station(Batch& B,const RailStop& Stop)
{
    const RailRun& R=Runs[Stop.Run];
    const double Mid=(Stop.Begin+Stop.End)*.5;
    const bool Covered=Stop.Run==2 && Stop.Begin>1500.;
    for(double K:{-1.,1.}){
        const double Wall=7.78*K;
        for(double S=Stop.Begin;S<Stop.End;S+=5.){
            const Section A=Sample(R,S),C=Sample(R,FMath::Min(S+5.,Stop.End));
            const double Inside=3.86*K;
            auto Surface=[&](double L,double D,double H,Tint Colour){
                const double U=FMath::Min(L,D),W=FMath::Max(L,D);
                B.Quad(A.At(U,H),C.At(U,H),C.At(W,H),A.At(W,H),Colour);
            };
            Surface(Inside,Wall,1.05,Stone);
            Surface(Inside,K*4.01,1.07,White);
            Surface(K*4.20,K*4.42,1.07,Yellow);
            for(double Edge:{Inside,Wall}){
                const double H=Edge==Wall?-10.:-.28;
                const V U=A.At(Edge,H),V0=C.At(Edge,H),W=C.At(Edge,1.05),D=A.At(Edge,1.05);
                B.Quad(U,V0,W,D,Dark);B.Quad(D,W,V0,U,Dark);
            }
            B.Pole(A.At(Wall,1.05),A.At(Wall,2.17),.039,.037,Zinc);
            for(double H:{1.46,2.15})B.Pole(A.At(Wall,H),C.At(Wall,H),.034,.034,Zinc,4);
        }
        for(double S:{Stop.Begin+7.,Mid,Stop.End-7.}){
            const Section F=Sample(R,S);
            const V P=F.At(6.97*K,3.05);
            B.Box(P,F.X*3.32,F.Y*.083,Z*.48,Ink);
            for(double J:{-1.,1.}){
                const V N=F.Y*J;
                OsloStoreArt::Line(B,P+N*.102,N,Stop.Title,6.04,.72,White,true);
                B.Pole(P+F.X*(2.95*J)-Z*2.04,P+F.X*(2.95*J),.043,.043,Zinc);
            }
        }
        const Section Sign=Sample(R,Stop.Begin+1.);
        Roundel(B,Sign.At(7.16*K,1.03),Sign.X);
        for(double S=Covered?Stop.Begin+3.:Mid+7.; S<(Covered?Stop.End:Mid+33.);S+=6.){
            const Section F=Sample(R,S);
            const V P=F.At(6.12*K,4.72);
            B.Box(P,F.X*3.055,F.Y*2.08,Z*.15,Col(0x58707c));
            B.Box(P+Z*.174,F.X*3.06,F.Y*2.12,Z*.061,Zinc);
            B.Box(P-Z*.167,F.X*2.568,F.Y*.102,Z*.036,White);
            B.Box(P+F.Y*(K*1.13)-Z*1.85,F.X*.092,F.Y*.082,Z*1.85,Blue);
            B.Box(F.At(6.69*K,1.52),F.X*1.51,F.Y*.28,Z*.076,Col(0xaf7149));
            for(double J:{-1.,1.})B.Box(F.At(6.69*K,1.25)+F.X*J,F.X*.072,F.Y*.24,Z*.213,Dark);
        }
        const Section Gate=Sample(R,Stop.End-13.);
        B.Box(Gate.At(K*6.9,2.),Gate.X*.43,Gate.Y*.31,Z*.96,Blue);
        B.Box(Gate.At(K*6.9,2.28),Gate.X*.36,Gate.Y*.333,Z*.31,Ink);
    }
}

// One rigid car per movable mesh, in local coordinates with +X forward.
static void CarBody(Batch& B,int I,const TCHAR* Display)
{
    const V P=V::ZeroVector,X(1.,0.,0.),Y(0.,1.,0.),U=Z;
    auto Box=[&](double S,double L,double H,double W,double Dp,double Hp,Tint Paint){
        B.Box(P+X*S+Y*L+U*H,X*(W*.5),Y*(Dp*.5),U*(Hp*.5),Paint);
    };
    for(double K:{-1.,1.}){
        Box(K*6.21,0.,.489,3.23,2.16,.64,Ink);
        for(double J:{-1.,1.}){
            const V Hub=P+X*(K*6.21+J*.97)+U*.373;
            B.Pole(Hub-Y*.82,Hub+Y*.82,.371,.371,Dark,8);
        }
    }
    Box(0.,0.,.772,16.62,2.73,.492,Dark);
    Box(0.,0.,1.484,17.44,3.01,1.118,White);
    Box(0.,0.,2.57,17.48,3.014,1.22,Ink);
    Box(0.,0.,3.283,17.41,2.995,.269,White);
    Box(0.,0.,3.501,17.17,2.67,.197,Zinc);
    for(double J:{-1.,1.})Box(J*4.48,0.,3.702,3.72,1.85,.237,Dark);
    if(I<1)Box(9.005,0.,2.16,.694,2.516,2.12,Dark);
    for(double K:{-1.,1.}){
        const V Side=Y*K;
        Box(0.,1.506*K,1.068,17.39,.052,.142,Zinc);
        for(double J:{-1.,1.}){
            const V Q=P+X*(4.652*J)+Side*1.532;
            for(int M=-1;M<=1;++M){
                const V Window=Q+X*(M*1.574)+U*2.484;
                B.Panel(Window,U*.47,X*(K*.723),PanelGlass);
                B.Panel(Window+U*.27+Side*.008,U*.123,X*(K*.723),Col(0x657e8a));
            }
        }
        for(double S:{-7.18,0.,7.18}){
            Box(S,1.535*K,2.132,1.65,.093,2.314,Red);
            const V Door=P+X*S+Side*1.593;
            for(double J:{-1.,1.}){
                const V CentrePane=Door+X*(J*.391)+U*2.47;
                B.Panel(CentrePane,U*.509,X*(K*.271),Ink);
                B.Panel(CentrePane+Side*.009+U*.093,U*.35,X*(K*.227),PanelGlass);
            }
            B.Panel(Door+U*2.15,U*1.106,X*(K*.029),Ink);
            B.Panel(Door+U*1.054,U*.037,X*(K*.746),Yellow);
        }
    }
    if(I==0)return;
    const V Nose=X*I,Facing=Y*I;
    const V Face=P+Nose*8.781;
    Box(I*8.752,0.,2.14,.23,2.876,2.455,White);
    B.Panel(Face+Nose*.111+U*2.398,Facing*1.347,U*.824,Ink);
    B.Panel(Face+Nose*.135+U*2.256,Facing*1.253,U*.517,PanelGlass);
    B.Panel(Face+Nose*.145+U*2.353,Facing*.031,U*.471,Ink);
    const V Head=Face+Nose*.161+U*2.989;
    OsloStoreArt::Line(B,Head,Nose,Display,2.23,.278,Col(0xffba31),true);
    for(double J:{-1.,1.}){
        const V Light=Face+Nose*.119+Facing*(J*1.014)+U*1.332;
        B.Panel(Light,Facing*.297,U*.13,Dark);
        B.Panel(Light+Nose*.026,Facing*.222,U*.074,I>0?Col(0xfff9c2):Red);
    }
    Box(I*8.808,0.,.906,.363,.435,.24,Ink);
}

// The visible line ends in a covered cut at either end. A car stays on
// the rail until its whole 18.7 m body has passed the dark inner baffle.
// On the short eastern span, put the cover over the last 22 m of track
// to leave the road beyond it clear.
static constexpr double CoverDepth=22.,HiddenCentre=12.;
static double Mouth(int Run)
{
    return Line[Runs[Run].Last].S-(Run==3?CoverDepth:0.);
}

static Section TrainRail(const RailRun& R,double D)
{
    // Only inside the cover, continue the terminal grade and tangent.
    const double End=Line[R.Last].S;
    Section F=Sample(R,D);
    if(D<0. || D>End){
        const int I=D<0.?R.First:R.Last-1;
        F.P+=(Centre(I+1)-Centre(I))*((D<0.?D:D-End)/(Line[I+1].S-Line[I].S));
    }
    return F;
}

static void Portal(Batch& B,int Run,double Side)
{
    const RailRun& R=Runs[Run];
    const double S=Side<0.?0.:Mouth(Run);
    const Section F=TrainRail(R,S);
    const V P=F.P,X=(TrainRail(R,S+Side*CoverDepth).P-P)/CoverDepth,Y=F.Y*Side;
    const V Middle=P+X*(CoverDepth*.5),Half=X*(CoverDepth*.5);
    B.Box(Middle-Z*.64,Half,Y*5.23,Z*.42,Dark);
    B.Box(Middle+Z*5.13,Half,Y*5.23,Z*.34,Stone);
    B.Box(Middle+Z*5.52,Half,Y*5.34,Z*.072,Zinc);
    B.Box(P+X*1.79+Z*2.25,X*.11,Y*4.73,Z*2.55,Col(0x10151a));
    B.Box(P+X*(CoverDepth-.12)+Z*2.25,X*.12,Y*4.73,Z*2.55,Stone);
    B.Box(P+Z*5.03,X*.29,Y*5.34,Z*.38,Col(0xb6b5ae));
    for(double K:{-1.,1.}){
        const V Out=Y*K;
        B.Box(Middle+Out*4.94+Z*2.33,Half,Y*.29,Z*2.59,Stone);
        B.Box(P+Out*4.94+Z*2.28,X*.31,Y*.39,Z*2.57,Col(0xb6b5ae));
        B.Box(P+Out*2.12+Z*4.64,X*.11,Y*.48,Z*.046,White);
        for(double J:{-.7175,.7175})
            B.Box(P+X*.94+Out*(2.12+J)-Z*.1,X*.94,Y*.054,Z*.1,Zinc);
    }
}

// Track metres as a function of the ride clock, including station dwell.
// A constant-acceleration ramp at each end matches cruise speed exactly.
// The same curve runs backwards on the other track. The wrap is wholly
// underground, even for a three-car train. No frame integration or resets.
struct RailClock
{
    static constexpr double Speed=17.,Acceleration=1.,Dwell=10.;
    double First=-1.,Second=-1.,Loop,Split=0.,Period;

    static double Duration(double Distance)
    {
        const double Peak=FMath::Min(Speed,std::sqrt(Acceleration*Distance));
        return Dwell+Distance/Peak+Peak/Acceleration;
    }
    static double Travel(double T,double Distance,double Total)
    {
        if(T<=Dwell)return 0.;
        const double Start=T-Dwell,End=Total-T;
        const double Ramp=FMath::Min(Speed/Acceleration,(Total-Dwell)*.5);
        if(Start<Ramp)return .5*Acceleration*Start*Start;
        if(End<Ramp)return Distance-.5*Acceleration*End*End;
        return Acceleration*Ramp*(Start-.5*Ramp);
    }

    explicit RailClock(int Run)
    {
        const double Length=Mouth(Run);
        Loop=Length+196.;
        for(const RailStop& Stop:Stops)if(Stop.Run==Run){
            if(First<0.)First=(Stop.Begin+Stop.End)*.5;
            else Second=(Stop.Begin+Stop.End)*.5;
        }
        if(First<0.){
            Period=82.;
            Loop=Speed*Period;
        }else{
            if(Second<0.)Second=First;
            else Split=Duration(Second-First);
            Period=Split+Duration(First+Loop-Second);
        }
    }

    double Position(double Elapsed,double Side,double Length)const
    {
        // At elapsed zero the leading service arrives at its first stop.
        // On the stationless section it passes the midpoint instead.
        double T=std::fmod(Side*Elapsed+(Side<0. && First>=0.?Dwell:0.),Period);
        if(T<0.)T+=Period;
        double S=0.;
        if(First<0.)S=Length*.5+Speed*T;
        else if(T<Split)S=First+Travel(T,Second-First,Split);
        else S=Second+Travel(T-Split,First+Loop-Second,Period-Split);
        return S>(Length+Loop)*.5?S-Loop:S;
    }
};

static const RailClock Clocks[]={RailClock(0),RailClock(1),RailClock(2),RailClock(3)};

static void MoveMetro(FDrivValley& World,double Time,const V& Rider)
{
    for(auto& Unit:World.Metro){
        const RailRun& R=Runs[Unit.Run];
        const double Length=Mouth(Unit.Run),Side=Unit.Side;
        const double Mid=Clocks[Unit.Run].Position(Time-Unit.Arrival,Side,Length);
        const bool Near=V::DistSquared2D(Rider,Sample(R,Mid).P*100.)<FMath::Square(75000.);
        for(int I=-1;I<=1;++I)if(auto* Car=Unit.Cars[I+1].Get()){
            const double D=Mid+Side*I*18.04;
            const bool Visible=Near && D>=-HiddenCentre && D<=Length+HiddenCentre;
            if(Visible){
                // Locate each bogie independently, including the measured
                // elevation. The chord gives a rigid car its yaw and pitch.
                const V A=TrainRail(R,D-Side*6.21).At(Side*2.12,0.);
                const V C=TrainRail(R,D+Side*6.21).At(Side*2.12,0.);
                Car->SetRelativeLocationAndRotation((A+C)*50.,(C-A).Rotation());
            }
            if(Car->IsVisible()!=Visible)Car->SetVisibility(Visible);
        }
    }
}
}

// The generated railway is loaded only for this race. Avoid putting a
// generic tree or building through a train, abutment or station platform.
static bool EnebakkRailClear(const V& Point,double Radius)
{
    using namespace EnebakkTransit;
    if(Point.Y<9080. || Point.Y>12010. || Point.X< -10120. || Point.X> -1750.)return false;
    for(const RailRun& R:Runs){
        if(Point.X<Line[R.First].X-60. || Point.X>Line[R.Last].X+60.)continue;
        for(int I=R.First;I<=R.Last;++I){
            const double DX=Point.X-Line[I].X,DY=Point.Y-Line[I].Y;
            if(DX*DX+DY*DY<FMath::Square(8.62+Radius))return true;
        }
        for(double D:{-20.,-10.,Line[R.Last].S+10.,Line[R.Last].S+20.}){
            if(R.First==Runs[3].First && D>0.)continue;
            if(V::DistSquared2D(Point,TrainRail(R,D).P)<FMath::Square(8.62+Radius))return true;
        }
    }
    return false;
}

static void EnebakkMetro(FDrivValley& World,USceneComponent* Root,UMaterialInterface* Mat,const TArray<V>& Path)
{
    using namespace EnebakkTransit;
    if(!Root || !Mat || Path.Num()<40000)return;
    for(const RailRun& R:Runs){
        for(int Start=R.First;Start<R.Last;Start+=36){
            Batch B;
            for(int I=Start;I<FMath::Min(R.Last,Start+36);++I)Rails(B,R,I,Path);
            B.Submit(Root,Mat,495.);
        }
    }
    for(int Run=0;Run<int(UE_ARRAY_COUNT(Runs));++Run)for(double Side:{-1.,1.}){
        Batch B;
        Portal(B,Run,Side);
        B.Submit(Root,Mat,580.);
    }
    for(const RailStop& Stop:Stops){
        Batch B;
        Station(B,Stop);
        B.Submit(Root,Mat,492.);
    }
    World.Metro.Reset();
    auto Service=[&](int Run,double Side,double Arrival,const TCHAR* Label){
        // The longer open-air runs have two departures per direction.
        const int Count=(Run==1 || Run==2)?2:1;
        const double Interval=Clocks[Run].Period/Count;
        for(int J=0;J<Count;++J){
            auto& Unit=World.Metro.AddDefaulted_GetRef();
            Unit.Run=Run;
            Unit.Side=Side;
            Unit.Arrival=Arrival+Interval*(J+(Side<0.?.5:0.));
            for(int I=-1;I<=1;++I){
                Batch B;
                CarBody(B,I,Label);
                auto* Car=Part(Root,Mat,490.);
                Car->SetMobility(EComponentMobility::Movable);
                Car->CreateMeshSection(0,B.P,B.Id,B.N,B.UV,B.Colours,B.T,false);
                Car->SetVisibility(false);
                Car->RegisterComponent();
                Unit.Cars[I+1]=Car;
            }
        }
    };
    for(int Run:{0,1}){
        const double Arrival=Run==0?36.4:17.;
        Service(Run,1.,Arrival,TEXT("3 KOLS\u00C5S"));
        Service(Run,-1.,Arrival,TEXT("3 MORTENSRUD"));
    }
    for(int Run:{2,3}){
        const double Arrival=Run==2?9.:23.;
        Service(Run,1.,Arrival,TEXT("2 ELLINGSRUD\u00C5SEN"));
        Service(Run,-1.,Arrival,TEXT("2 \u00D8STER\u00C5S"));
    }
}
