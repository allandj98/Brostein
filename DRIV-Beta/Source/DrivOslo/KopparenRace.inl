// Fosenhallen. Positions use centimetres from the centre of the ice.
// Only the two competitors are rebuilt for a new animation sample.
namespace IceRace
{
constexpr double Straight=5590., Outer=2800., Inner=2400.;
struct FTrack
{
    FBatch& B;
    FVector O,T,R;
    FVector P(double X,double Y,double Z) const {return O+T*X+R*Y+Up*Z;}
    void Box(double X,double Y,double Z,double W,double D,double H,uint32 Hex) const
    {
        B.Box(P(X,Y,Z),FVector(W,D,H),Paint(Hex),T);
    }
    void Tube(const FVector& A,const FVector& C,double Radius,uint32 Hex) const
    {
        B.Pole(A,C,Radius,Radius,Paint(Hex),6);
    }
    void Ring(double X,double Y,double Radius,double Width,double Z,uint32 Hex) const
    {
        const auto Spot=[&](int32 J,double D)
        {
            const double A=Turn*J/32.;
            return P(X+D*std::cos(A),Y+D*std::sin(A),Z);
        };
        for(int32 J=0;J<32;++J)
            B.Quad(Spot(J,Radius),Spot(J,Radius+Width),Spot(J+1,Radius+Width),Spot(J+1,Radius),Paint(Hex));
    }

    void Infield() const
    {
        constexpr uint32 Frost=0xddeaf1, Blue=0x3770b6, Red=0xc83b49, White=0xfaf8e9;
        // Hockey surface with corner boards, blue lines and face-off circles.
        constexpr double Hockey=-3260., Pitch=3250.;
        Box(Hockey,0,-.8,6000.,3000.,5.,Frost);
        Box(Hockey,0,2.,19.,2998.,1.,Red);
        Ring(Hockey,0,450.,8.,3.,Blue);
        Box(Hockey,0,2.7,31.,31.,1.,Blue);
        for(double D:{-1.,1.})
        {
            Box(Hockey+D*780.,0,2.,26.,2998.,1.,Blue);
            Box(Hockey+D*2600.,0,2.,10.,2998.,1.,Red);
            for(double Side:{-1.,1.})
            {
                const double X=Hockey+D*1870., Y=Side*680.;
                Ring(X,Y,435.,8.,3.,Red);
                Box(X,Y,2.6,35.,35.,1.,Red);
                Tube(P(Hockey+D*2600.,Side*91.,3.),P(Hockey+D*2600.,Side*91.,124.),4.,Red);
                Tube(P(Hockey+D*2700.,Side*85.,4.),P(Hockey+D*2600.,Side*91.,124.),3.,White);
            }
            Tube(P(Hockey+D*2600.,91.,124.),P(Hockey+D*2600.,-91.,124.),4.,Red);
            for(double Side:{-1.,1.}) for(int32 I=0;I<10;++I)
            {
                const double A=Turn*I/40.;
                const double C=Turn*(I+1)/40.;
                const double X=Hockey+D*2280., Y=780.;
                const auto End=[&](double Angle)
                {
                    return P(X+D*720.*std::cos(Angle),Side*(Y+720.*std::sin(Angle)),0);
                };
                const FVector L=End(A),M=End(C);
                B.Quad(L,M,M+Up*104.,L+Up*104.,Paint(White));
                B.Quad(M,L,L+Up*104.,M+Up*104.,Paint(White));
                Tube(L+Up*104.,M+Up*104.,5.,Blue);
            }
            Box(Hockey,1500.*D,53.,4560.,12.,104.,White);
            Box(Hockey,1500.*D,107.,4560.,14.,7.,Blue);
            Box(Hockey+D*3000.,0,53.,12.,1560.,104.,White);
            Box(Hockey+D*3000.,0,107.,14.,1560.,7.,Blue);
        }
        // Alternating strips of artificial turf inside the long track.
        for(int32 I=0;I<12;++I)
            Box(Pitch+(I-5.5)*500.,0,-.8,500.,3920.,6.,I%2 ? 0x388654:0x40945c);
        Ring(Pitch,0,589.,11.,3.4,White);
        Box(Pitch,0,2.7,10.,3800.,.9,White);
        for(double D:{-1.,1.})
        {
            Box(Pitch,D*1900.,2.7,5800.,10.,.9,White);
            Box(Pitch+D*2900.,0,2.7,10.,3800.,.9,White);
            Box(Pitch+D*2050.,0,2.7,10.,1990.,.9,White);
            for(double Side:{-1.,1.})
            {
                Box(Pitch+D*2475.,Side*990.,2.7,850.,10.,.9,White);
                Tube(P(Pitch+D*2900.,Side*250.,2.),P(Pitch+D*2900.,Side*250.,202.),5.,White);
                Tube(P(Pitch+D*3000.,Side*250.,2.),P(Pitch+D*2900.,Side*250.,202.),3.,White);
            }
            Tube(P(Pitch+D*2900.,-250.,202.),P(Pitch+D*2900.,250.,202.),5.,White);
            for(int32 J=-5;J<=5;++J)
                Tube(P(Pitch+D*3000.,J*45.,2.),P(Pitch+D*2900.,J*45.,202.),.95,White);
        }
    }

    void LongTrack() const
    {
        constexpr uint32 Mark=0xc02c36;
        // Station order follows the skaters. Normals of the strips face up.
        for(double Side:{-1.,1.})
        {
            const auto Sample=[&](int32 I,double Radius,double Height)
            {
                if(I<=40) return P(Side*Straight*(1.-I/20.),-Side*Radius,Height);
                const double A=Turn*(I-40)/80.;
                return P(-Side*(Straight+Radius*std::sin(A)),-Side*Radius*std::cos(A),Height);
            };
            for(int32 I=0;I<80;++I)
            {
                const auto Lane=[&](double Lo,double Hi,double Z,FColor Tint)
                {
                    B.Quad(Sample(I,Lo,Z),Sample(I+1,Lo,Z),Sample(I+1,Hi,Z),Sample(I,Hi,Z),Tint);
                };
                // A subtle streaked sheen, clean lane markers, snow and rubber.
                Lane(2080.,2215.,0.,Paint(0xbacfdc));
                Lane(2215.,2600.,0.,Paint(0xd4e8ee,1.-.004*(I%4)));
                Lane(2600.,2960.,0.,Paint(0xe2f0f6,1.-.004*(I%4)));
                Lane(2214.,2221.,.6,Paint(Mark));
                Lane(2596.,2604.,.6,Paint(Mark));
                Lane(2947.,2959.,.6,Paint(0xf2fbff));
                for(double Radius:{2290.,2465.,2705.,2853.})
                    Lane(Radius,Radius+2.,.3,Paint(0xf3fcff));
                if(I%2==0 && (Side>0. || I>=40))
                    B.Pole(Sample(I,2600.,1.),Sample(I,2600.,13.),9.,5.,Paint(0xff532a),7,true);
                const auto Pad=[&](double Radius,double Z,double Height,uint32 Hex)
                {
                    const FVector A=Sample(I,Radius,Z),C=Sample(I+1,Radius,Z);
                    B.Quad(A,C,C+Up*Height,A+Up*Height,Paint(Hex));
                    B.Quad(C,A,A+Up*Height,C+Up*Height,Paint(Hex));
                };
                const uint32 PadColour=(I/4)%4==0 ? 0xc9373b:0x235488;
                Pad(2960.,0.,67.,PadColour);
                Pad(3020.,-4.,71.,PadColour);
                Pad(3021.,49.,7.,0xf2f7f7);
                Lane(2960.,3020.,67.,Paint(0x6394bb));
                Tube(Sample(I,3022.,0.),Sample(I,3022.,66.),1.6,0x263758);
            }
            for(double X:{-5050.,0.,4750.}) Box(X,Side*2590.,1.1,9.,736.,.7,Mark);
        }
    }
};

struct FLane
{
    double X,Y,TangentX,TangentY,Lean;
};

// A full lane exchange happens on the back straight. Over two laps each
// competitor covers one inner and one outer bend at either end.
static FLane At(double Time,bool bLead)
{
    constexpr double Length=Straight*2.;
    const double Lap=Length*2.+Turn*.5*(Inner+Outer);
    const double Distance=std::fmod(Time*1090.+Straight-(bLead ? 4640.:4480.)+Lap*2.,Lap*2.);
    const double A=(bLead==(Distance<Lap)) ? Outer:Inner, B=Outer+Inner-A;
    double D=std::fmod(Distance,Lap);
    const auto EaseIn=[](double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);};
    if(D<Length)
        return {Straight-D,-A,-1.,0.,.42*EaseIn(1.-FMath::Min(D,Length-D)/640.)};
    D-=Length;
    if(D<Turn*.5*A)
    {
        const double Angle=D/A;
        return {-Straight-A*std::sin(Angle),-A*std::cos(Angle),-std::cos(Angle),std::sin(Angle),.42};
    }
    D-=Turn*.5*A;
    if(D<Length)
    {
        const double U=FMath::Clamp((D-2800.)/5500.,0.,1.);
        const double Pitch=(B-A)*6.*U*(1.-U)/5500.;
        const double TX=1./std::sqrt(1.+Pitch*Pitch);
        return {D-Straight,A+(B-A)*EaseIn(U),TX,TX*Pitch,.42*EaseIn(1.-FMath::Min(D,Length-D)/640.)};
    }
    const double Angle=(D-Length)/B;
    return {Straight+B*std::sin(Angle),B*std::cos(Angle),std::cos(Angle),-std::sin(Angle),.42};
}

struct FSkater
{
    FBatch& B;
    FVector F,L;
    void Limb(const FVector& A,const FVector& C,double Base,double Tip,uint32 Colour) const
    {
        B.Pole(A,C,Base,Tip,Paint(Colour),7);
    }
    // Low-poly, smooth-shaded ellipsoids for the suit, hood, visor and joints.
    void Oval(const FVector& Centre,const FVector& Axis,const FVector& Across,
              double X,double Y,double Z,uint32 Hex) const
    {
        const FVector Normal=FVector::CrossProduct(Axis,Across);
        const FColor Tint=Paint(Hex);
        constexpr int32 N=10;
        if(!B.Fits(N*8)) return;
        const int32 Bottom=B.Vertex(Centre-Normal*Z,-Normal,Tint);
        for(int32 I=1;I<5;++I)
        {
            const double Elev=Turn*(I*.1-.25);
            for(int32 J=0;J<N;++J)
            {
                const double T=Turn*J/N;
                const double U=std::cos(T)*std::cos(Elev), V=std::sin(T)*std::cos(Elev), W=std::sin(Elev);
                B.Vertex(Centre+Axis*(U*X)+Across*(V*Y)+Normal*(W*Z),
                         (Axis*(U/X)+Across*(V/Y)+Normal*(W/Z)).GetSafeNormal(),Tint);
            }
            const int32 Start=Bottom+1+(I-1)*N;
            for(int32 J=0;J<N;++J)
            {
                const int32 A=Start+J,C=Start+(J+1)%N;
                if(I==1) B.Face(Bottom,C,A);
                else {B.Face(A-N,C-N,C);B.Face(A-N,C,A);}
            }
        }
        const int32 Peak=B.Vertex(Centre+Normal*Z,Normal,Tint);
        for(int32 J=0;J<N;++J) B.Face(Peak-N+J,Peak-N+(J+1)%N,Peak);
    }

    void Pose(const FVector& Ice,double Cycle,double Lean,bool bLead,bool bSecond) const
    {
        constexpr uint32 Ink=0x172238, Frost=0xf7fafc, Metal=0x919fad;
        const uint32 Suit=bSecond?(bLead?0x007977:0x57268e):(bLead?0xdd252f:0x1172c1);
        const uint32 Band=bSecond?0xf5f5ec:(bLead?0xffc126:0xf04428);
        const double Phase=Turn*Cycle, Sway=std::sin(Phase), Rise=std::cos(Phase*2.);
        // Tilt toward the centre of the turn from skates through shoulders.
        const FVector TorsoUp=Up*std::cos(Lean)-L*std::sin(Lean);
        const FVector Side=L*std::cos(Lean)+Up*std::sin(Lean);
        const FVector Hip=Ice+TorsoUp*(63.+2.2*Rise)+L*(11.*Sway);
        const FVector Back=(F+TorsoUp*(.37+.036*Rise)).GetSafeNormal();
        const FVector Neck=Hip+Back*54.;
        const FVector Head=Neck+F*13.+TorsoUp*10.;
        Oval(Hip,Back,Side,17.,19.,12.,Ink);
        Oval(Hip+Back*27.,Back,Side,36.,19.,12.,Suit);
        Oval(Neck-Back*5.,Back,Side,15.,23.,12.,Suit);
        Limb(Neck,Head,8.,7.,Frost);
        Oval(Head,F,Side,12.,10.,12.7,Suit);
        Oval(Head+F*8.-TorsoUp*3.,F,Side,6.,8.,8.,0xe09f79);
        Oval(Head+F*10.+TorsoUp*1.5,F,Side,5.,9.5,4.6,Ink);
        Oval(Head+F*13.+TorsoUp*2.7,F,Side,2.3,8.3,2.3,0x4cc8e4);
        const FVector N=FVector::CrossProduct(Back,Side);
        for(double D:{-1.,1.})
        {
            Limb(Hip+Back*20.+N*10.+Side*(D*7.),Hip+Back*49.+N*10.+Side*(D*7.),1.8,1.4,Frost);
            const double T=std::fmod(Cycle+(D>0.?0.:.5),1.);
            // Boot path through glide, lateral push, toe release and recovery.
            // Periodic Catmull-Rom tangents avoid a snap as the stride wraps.
            const FVector Keys[]={{29.,8.,0.},{26.,5.,0.},{15.,9.,0.},{-5.,32.,0.},
                                  {-30.,57.,0.},{-42.,44.,18.},{-27.,17.,27.},{7.,9.,13.}};
            const int32 I=int32(T*8.);
            const double U=T*8.-I;
            const FVector A=Keys[(I+7)%8], C=Keys[I], E=Keys[(I+1)%8], G=Keys[(I+2)%8];
            const FVector Step=C+((E-A)+(A*2.-C*5.+E*4.-G)*U+(-A+C*3.-E*3.+G)*(U*U))*(U*.5);
            const double Lift=FMath::Max(0.,Step.Z);
            // The outside leg crosses over the inside skate in recovery. In
            // the bend its ice contact also follows the inclined pelvis inwards.
            const double Crossover=D>0. ? 2.4*Lift:0.;
            const double Lateral=D*Step.Y+11.*Sway-Lean*(30.+Crossover);
            const FVector Blade=Ice+F*Step.X+L*Lateral+Up*(Lift+2.);
            const FVector Glide=(F-L*(D*Step.Y*.0045)).GetSafeNormal();
            const FVector Across=FVector::CrossProduct(Up,Glide);
            const FVector Ankle=Blade-Glide*5.+Up*15.;
            // Bent-knee two-link solve. The hip, ankle and knee remain joined
            // as the loaded leg reaches out and the other skate comes through.
            const FVector Pelvis=Hip+Side*(D*9.);
            const FVector Dir=(Ankle-Pelvis).GetSafeNormal();
            const double Half=(Ankle-Pelvis).Size()*.5;
            const FVector KneeLine=(F-Dir*FVector::DotProduct(F,Dir)).GetSafeNormal();
            const FVector Knee=(Ankle+Pelvis)*.5+KneeLine*std::sqrt(FMath::Max(0.,44.*44.-Half*Half));
            Limb(Pelvis,Knee,10.7,7.1,Ink);
            Limb(Pelvis*.49+Knee*.51,Pelvis*.35+Knee*.65,9.2,8.7,Suit);
            Oval(Knee,F,Side,7.5,7.6,7.8,Ink);
            Limb(Knee,Ankle,7.1,4.8,Suit);
            Limb(Knee*.82+Ankle*.18,Knee*.70+Ankle*.3,7.1,6.7,Frost);
            Oval(Blade+Up*12.,Glide,Across,15.,5.7,6.,Ink);
            B.Box(Blade,FVector(44.,1.1,3.8),Paint(Metal),Glide);
            for(double K:{-8.,9.})
                Limb(Blade+Glide*K,Blade+Glide*K+Up*9.,1.3,1.3,Band);

            const double Swing=std::cos(Phase)*D;
            const FVector Shoulder=Neck-Back*6.+Side*(D*18.);
            const double Tuck=D<0.?FMath::Clamp(1.-Lean/.14,0.,1.):0.;
            const FVector Reach=Shoulder+F*(47.*Swing-5.)+Side*(D*10.)-
                                TorsoUp*(48.-44.*Swing*Swing+4.*Swing);
            const FVector Palm=Reach*(1.-Tuck)+(Hip+N*14.+Back*3.)*Tuck;
            const FVector Arm=(Palm-Shoulder).GetSafeNormal();
            const FVector Outward=Side*(D*.8)-F-TorsoUp*(.65-1.1*Tuck);
            const FVector Bend=(Outward-Arm*FVector::DotProduct(Outward,Arm)).GetSafeNormal();
            const double ReachHalf=(Palm-Shoulder).Size()*.5;
            const FVector Joint=(Shoulder+Palm)*.5+Bend*std::sqrt(FMath::Max(0.,29.*29.-ReachHalf*ReachHalf));
            Limb(Shoulder,Joint,7.,5.8,Suit);
            Limb(Shoulder*.42+Joint*.58,Shoulder*.25+Joint*.75,6.7,6.45,Frost);
            Oval(Joint,F,Side,6.,5.8,6.,Suit);
            Limb(Joint,Palm,5.9,3.5,Suit);
            Oval(Palm,F,Side,7.4,4.2,4.6,Ink);
        }
    }
};
}

static void BuildIce(const FScene& W)
{
    const FVector T=W.ForwardAt(0.).GetSafeNormal2D(), R=FVector::CrossProduct(Up,T);
    FVector O=W.Centre(0.)+T*1000.+R*6900.;
    O.Z=850.;
    const IceRace::FTrack Track{W.Batch,O,T,R};
    Track.Infield();
    Track.LongTrack();
}

static void AnimateRace(FBatch& Batch,const FVector& O,const FVector& T,const FVector& R,double Seconds)
{
    const double Time=FMath::Max(0.,Seconds);
    // Two staggered pairs. The second enters the straight as the bike sets off.
    for(bool bSecond:{false,true})for(bool bLead:{true,false})
    {
        const IceRace::FLane At=IceRace::At(Time-(bSecond?2.15:0.),bLead);
        const FVector Forward=T*At.TangentX+R*At.TangentY;
        const IceRace::FSkater Athlete{Batch,Forward,FVector::CrossProduct(Up,Forward)};
        Athlete.Pose(O+T*At.X+R*At.Y,std::fmod(Time*(bLead?.91:.95)+(bLead?.22:.67)+(bSecond?.38:0.),1.),At.Lean,bLead,bSecond);
    }
}
