#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>

// One mixer per ride. Only the game thread writes to the queue; this DSP core
// retains no pointers to UE objects and never allocates in the sample loop.
struct FU3Mix
{
    static constexpr int Rate=44100, Block=1024;
    struct Feed {
        double Level=0., Pan=0., Pitch=1.;
    };
    struct Controls {
        double Speed=0., Rpm=0., Drive=0., Load=0., Standing=0., Brake=0., Near=1.;
        double Rain=0., Wet=0., High=0., Hall=0., Bore=0., Night=0., City=0., Stream=0., Shore=0., Farm=0.;
        double Pavement=0., Chime=0.;
        double Wind=0., Forest=0., Cafe=0., BikePan=0., Crowd=0., CrowdPan=0.;
        bool Spanish=false, Gravel=false, Track=false;
        int Bike=0;
        double Bus[9]{};
        Feed Car, Pack;
    } In;
    struct Wave {
        double P=0.;
        double Step(double Hz) {
            P+=Hz/Rate;
            if(P>=1.)P-=1.;
            // Bipolar, parabolic sine approximation, with fitted correction.
            const double U=P*2.-1., A=-4.*U*(1.-std::abs(U));
            return A+.225*(A*std::abs(A)-A);
        }
    };
    struct Filter {
        double State=0.;
        double Step(double X,double Cut){return State+=Cut*(X-State);}
    };
    struct Strike {
        double Phase=0., Gain=0.;
        double Tick(double Frequency,double Decay,double Accent) {
            Phase+=Frequency/Rate;
            if(Phase>=1.){Phase-=1.;Gain=Accent;}
            Gain=Gain<1.e-8?0.:Gain*Decay;
            return Gain;
        }
    } Hub,Link,Pedal,Wheel,Other;
    // Two different reflection spacings for a tunnel and a wide stadium.
    // Rounded prime delay lengths decorrelate repeated left/right arrivals.
    struct Room {
        std::array<double,8192> L{},R{};
        int Cursor=0;
        Filter DL,DR;
        void Add(double& Left,double& Right,double Hall,double Bore){
            auto Tap=[&](int N){return (Cursor+8192-N)&8191;};
            const double A=L[Tap(2447)]*Bore+L[Tap(4919)]*Hall;
            const double B=R[Tap(3511)]*Bore+R[Tap(6863)]*Hall;
            const double Air=Hall+Bore;
            const double L0=Left,R0=Right;
            L[Cursor]=L0*Air+DL.Step(.54*B+.11*A,.39);
            R[Cursor]=R0*Air+DR.Step(.49*A+.14*B,.42);
            Left+=.32*A+.12*B; Right+=.32*B+.12*A;
            Cursor=(Cursor+1)&8191;
        }
    } Reflections;
    uint32_t Seed=0x4557334Du;
    double Noise(){Seed=1664525u*Seed+1013904223u;return double(Seed>>8)/8388608.-1.;}
    static double Unit(double V){return std::clamp(V,0.,1.);}
    static int16_t Output(double X){
        // Transparent below -3.3 dBFS, continuous slope into a bounded knee.
        const double A=std::abs(X);
        if(A>.68)X=std::copysign(.68+.3*(A-.68)/(.3+A-.68),X);
        return int16_t(32767.*X);
    }
    Wave Axle,Ratchet,Cog,Hinge,Shift,Disc,Tread,Lay,Stones,AirBeat,Gust,Beach,Surf,
        Cricket,Cicada,GroupPulse,Bird,Chirp,Animal,Bell,CarMotor,CarExhaust,PackPin,
        CrowdChant,CrowdChant2,Call,Clap,Signal,DropTone;
    Filter Air1,Air2,Air3,Tire,Tire2,Sand,Terra,Trees,Hiss,Water,Engine,Roar,Murmur,Group,
        Wind,Van,Crowd,Voices,Near,Grains,Wet,Brake,Pedals,Coasting;
    Wave ChimeA,ChimeB,ChimeC;
    double GravelBurst=0.,Bump=0.,ShiftLevel=0.,Drop=0.,Applause=0.,BirdWait=.9,BirdAge=2.,
        BirdPan=0.,BirdRoot=2380.,CallWait=4.,CallAge=3.,SignalAge=1.,SignalPitch=0.,PackDir=0.,
        CarDir=0.,EngineRate=1.,TrainingGain=0.,CrowdDir=0.,WheelDir=0.,ForestGain=0.;
    double Gain[9]{};
    bool Audit=false,Started=false,Running=false,Finished=false;
    double LastTime=0.,LastSpeed=0.,LastDistance=0.,LastCarDistance=0.,LastCarTime=-1.;
    int LastGear=0,LastLap=1,Captured=0;
    uintptr_t CarKey=0;
    void Cue(bool End){SignalPitch=End?1230.:865.; SignalAge=0.;}

    // Samples and ambience are interleaved signed 16-bit stereo. The caller
    // splits blocks at the existing forest loop's crossfade point.
    void Render(int16_t* Out,int Frames,const int16_t* Ambience)
    {
        const Controls& C=In;
        const double V=Unit(C.Speed/15.), Moving=Unit(C.Speed/2.), Driven=Unit(C.Drive/32.);
        const double WheelHz=C.Speed/(6.283185307179586*.340);
        const double Teeth=WheelHz*(C.Bike==2?54.:C.Bike==1?24.:36.);
        const double ChainHz=C.Drive*(C.Bike==1?40.:C.Bike==2?54.:50.)/60.;
        const double PedalHz=C.Drive/30.;
        const double Air=Unit((C.Speed+C.Wind)*.046);
        const double Outdoors=Unit(1.-C.Hall-C.Bore);
        const double Day=1.-.76*C.Night;
        const double Drag=C.Track?.20:1.;
        const double Light=Moving*(C.Bike==1?1.14:C.Bike==2?.87:1.);
        const double BirdLevel=Day*Outdoors*(1.-.67*C.Rain)*(1.-.65*C.City);
        for(int I=0;I<Frames;++I){
            constexpr double Dt=1./Rate;
            for(int B=0;B<8;++B)Gain[B]+=.0018*(C.Bus[B]-Gain[B]);
            const double X=Noise(),Y=Noise(),Z=Noise(),Q=Noise();
            const double Close=Near.Step(C.Near,.00058);
            const double Rough=Grains.Step(C.Pavement>0.?C.Pavement:C.Gravel?1.:0.,.00084);
            const double WaterFilm=Wet.Step(C.Wet,.00034);
            const double StoppedPedals=Coasting.Step(C.Rpm<1. && !C.Track?Moving:0.,.0011);
            const double Tractive=Pedals.Step(Driven,.0015);
            const double Roll=Axle.Step(WheelHz);
            // Contact patch and irregular road joints. Different tread bandwidth
            // for the wooden track, the gravel bike and the time trial bike.
            const double Low=Tire.Step(X,.033+.12*V);
            const double Mid=Tire2.Step(X,.28+.20*V)-Low;
            const double Grit=Sand.Step(Y,.71)-Terra.Step(Y,.19);
            if(Z>1.-Moving*(.000055+.017*Rough))GravelBurst=.48+.46*Q;
            if(Q>1.-Moving*(C.Track?.000008:.000034))Bump=.65+.32*Z;
            GravelBurst=GravelBurst<1.e-8?0.:GravelBurst*.973; Bump=Bump<1.e-8?0.:Bump*.9962;
            const double Texture=Low*(.12+.043*V)+Mid*(.028+.024*WaterFilm+.034*Rough)*Drag;
            const double Tires=Light*((.36+.64*V)*Texture*(1.+.055*Roll)
                +GravelBurst*(.079*Grit+.027*Stones.Step(1810.+490.*X))
                +Bump*.052*Tread.Step(95.+62.*Bump)
                +Wheel.Tick(WheelHz*2.,.986,.71)*.016*Y*(C.Track?1.:.25));
            // Three pawl counts, stochastic tooth strength and two metallic
            // resonances. Cadence zero is distinct from low chassis load.
            const double Rat=Hub.Tick(Teeth,.978,.87+.13*Y);
            const double Freewheel=StoppedPedals*Rat*(.078*X+.062*Ratchet.Step(3500.+190.*C.Bike)
                +.029*Cog.Step(6120.+130.*Q));
            const double Press=Pedal.Tick(PedalHz,.9978,.85+.15*Q);
            const double Clack=Link.Tick(ChainHz,.957,.78+.22*Z);
            const double Chain=Tractive*(.52+.48*C.Load)*(Clack*(.031*Z+.028*Hinge.Step(2350.))
                +Press*(.017*Y+.011*Lay.Step(340.))*(1.+1.1*C.Standing));
            const double Click=ShiftLevel*(.091*X+.073*Shift.Step(910.+2680.*ShiftLevel));
            ShiftLevel=ShiftLevel<1.e-8?0.:ShiftLevel*.9965;
            const double Slow=Brake.Step(C.Brake,.00085);
            const double Braking=Slow*(.046*Mid+.007*Disc.Step(1760.+65.*Roll));
            const double Bike=Gain[1]*Close*(Tires+Freewheel+Chain+Click+Braking);
            // Open air, clothing and out-of-saddle rhythm stay on the wind bus.
            const double Swell=.86+.1*Gust.Step(.19)+.04*AirBeat.Step(.93);
            const double WindBed=(.12+.32*Air+.13*C.High)*(Air1.Step(Y,.037)-Air2.Step(Y,.003));
            const double WindLevel=Wind.Step(Air*Air*Drag+.18*C.High,.00051);
            const double Airflow=Gain[2]*WindLevel*Swell*(WindBed+.063*Air3.Step(Q,.11))
                *(.64+.36*Close)*(1.-.65*C.Bore)*(1.+.18*C.Standing*Press);
            // Broad stereo environment. Bird events and applause intervals
            // do not restart at the forest-bed loop boundary.
            const double Leaves=Trees.Step(Q,.098)-Hiss.Step(Q,.008);
            const double Spray=Water.Step(Z,.24);
            if(X>1.-C.Rain*.0027)Drop=.8+.2*Z;
            Drop=Drop<1.e-8?0.:Drop*.982;
            const double Rain=C.Rain*(.014*Y+.022*Spray+.044*Drop*DropTone.Step(1670.+1860.*Drop));
            const double Tide=.62+.27*Surf.Step(.146)+.11*Beach.Step(.314);
            const double Stream=Spray*(C.Stream*.069+C.Shore*Tide*.061)+X*.008*C.Stream;
            const double Insects=C.Spanish?(.58+.42*Cricket.Step(51.))*(.58+.42*Cicada.Step(.46))
                *(.008*GroupPulse.Step(4770.+365.*Y)+.008*Y)*(1.-C.Rain):0.;
            BirdAge+=Dt;
            if((BirdWait-=Dt)<=0.){BirdWait=3.7+2.15*X;BirdAge=0.;BirdPan=.8*Y;BirdRoot=(C.Spanish?2780.:2280.)+410.*Z;}
            double Song=0.;
            if(BirdAge<.52){
                const double Age=BirdAge<.205?BirdAge:BirdAge-.205;
                const double Gate=Unit(Age*72.)*Unit((.15-Age)*26.);
                Song=.015*BirdLevel*Gate*Bird.Step(BirdRoot+(BirdAge<.205?0.:510.)+1030.*Gate+165.*Chirp.Step(19.));
            }
            CallAge+=Dt;
            if((CallWait-=Dt)<=0.){CallWait=9.+4.*Q;CallAge=0.;}
            const double Pasture=CallAge<.48?C.Farm*.009*Unit(CallAge*60.)*(1.-CallAge/.48)
                *(.71*Bell.Step(1137.)+.42*Animal.Step(1674.)):0.;
            const double Chimes=C.Chime>0.?C.Chime*.061*(.68*ChimeA.Step(921.)+.31*ChimeB.Step(1189.)+.25*ChimeC.Step(2742.)):0.;
            const double Wild=Gain[3]*Outdoors*(Chimes+Leaves*(.026+.013*Swell)+Insects+Rain+Stream+Pasture);
            ForestGain+=.00064*(C.Forest*Outdoors*Day-ForestGain);
            const double Bed=ForestGain*Gain[3]*.158/32768.;
            const double L=Ambience?Bed*Ambience[2*I]:0.,R=Ambience?Bed*Ambience[2*I+1]:0.;
            // Smooth gains and pan on the audio clock, including while a
            // vehicle crosses the camera between visual frames.
            const double Distant=Engine.Step(Z,.013)*C.City*.136*Outdoors;
            const double Vehicle=Van.Step(C.Car.Level,.0012);
            CarDir+=.0012*(C.Car.Pan-CarDir);
            EngineRate+=.0013*(C.Car.Pitch-EngineRate);
            const double Pass=Gain[4]*Vehicle*(.023*CarMotor.Step(93.*EngineRate)
                +.011*CarExhaust.Step(186.*EngineRate)+.095*Roar.Step(Y,.13)+.024*Mid);
            const double PackGain=Group.Step(C.Pack.Level,.0012);
            PackDir+=.0012*(C.Pack.Pan-PackDir);
            const double Riders=Gain[5]*PackGain*(.047*Mid+.024*Other.Tick(71.*C.Pack.Pitch,.963,.86+.14*Q)
                *(.74*Y+.42*PackPin.Step(3270.)));
            const double CrowdLevel=Crowd.Step(C.Crowd,.00045);
            CrowdDir+=.00055*(C.CrowdPan-CrowdDir);
            if(Y>.99972)Applause=.64+.35*Q;
            Applause*=.993;
            const double Cheering=Gain[6]*CrowdLevel*(.067*Murmur.Step(X,.078)
                +.081*Applause*(X+.35*Clap.Step(1050.))
                +.005*Call.Step(562.+62.*CrowdChant.Step(2.4)+83.*CrowdChant2.Step(.69)));
            const double Cafe=Gain[6]*Voices.Step(Q,.095)*.072*C.Cafe;
            SignalAge+=Dt;
            TrainingGain=SignalAge<.18?Unit(SignalAge*110.)*Unit((.18-SignalAge)*9.):0.;
            const double CueTone=Gain[7]*.062*TrainingGain*Signal.Step(SignalPitch);
            WheelDir+=.0012*(C.BikePan-WheelDir);
            const double Centre=Airflow+Wild+Cafe+Gain[4]*Distant+Bike+Pass+Riders+Cheering+Gain[3]*Song;
            const double Side=Bike*WheelDir+Pass*CarDir+Riders*PackDir+Cheering*CrowdDir+
                Gain[3]*Song*BirdPan+.21*Gain[2]*WindLevel*Air3.State*.08;
            double A=Centre-Side+L,B=Centre+Side+R;
            Reflections.Add(A,B,C.Hall,C.Bore);
            Out[2*I]=Output(Gain[0]*(A+CueTone));
            Out[2*I+1]=Output(Gain[0]*(B+CueTone));
        }
    }
};
