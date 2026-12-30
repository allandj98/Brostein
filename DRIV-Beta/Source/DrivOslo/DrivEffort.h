#pragma once
#include <algorithm>
#include <cmath>

// Separate breathing and handling from power data. This clock advances with
// ride time, including freewheeling. A suspended ride cannot drift on screen.
struct FDrivBodyDrive
{
    double Phase=0., Strain=0., Press=0., Tuck=0., Look=0., Bank=0.;
    double RidingWatts=0., Glance=0., ReachBottle=0.;
    // Visual controls only. The measured values passed to Step remain intact.
    double Kg=90., Slope=0., Climb=0., Descent=0., Aero=0., Gravel=0.;
    int Model=0;
    void FitRide(double RiderKg,double Grade,int Bike)
    {
        Kg=std::clamp(RiderKg,35.,200.);
        Slope=std::clamp(Grade,-35.,35.);
        Model=Bike;
    }
    double RelativeLoad() const { return RidingWatts/Kg; }
    void Step(double Dt,double Speed,double Rpm,double Watts,double Curve,double Ahead)
    {
        constexpr double Tau=6.283185307179586;
        auto Ramp=[](double X){ X=std::clamp(X,0.,1.); return X*X*(3.-2.*X); };
        const double Active=Ramp(Rpm/45.);
        const double Wkg=Watts/Kg;
        const double Demand=Active*(.62*Ramp(Wkg/5.8)+.38*Ramp(Watts/510.));
        const double Shape=1.-std::exp(-Dt*2.8);
        Climb+=(Ramp((Slope-2.)/7.)*Active-Climb)*Shape;
        Descent+=(Ramp((-Slope-1.)/6.)*Ramp((Speed-7.)/8.)*(1.-Active*.74)-Descent)*Shape;
        Aero+=((Model==2 ? Ramp((Speed-2.)/7.) : 0.)-Aero)*Shape;
        Gravel+=((Model==1 ? Ramp(Speed/6.) : 0.)-Gravel)*Shape;
        RidingWatts+=(Watts*Active-RidingWatts)*(1.-std::exp(-Dt*3.));
        const double Grip=Active*Ramp(Watts/(5.1*std::max(50.,Rpm)));
        const double Lag=Demand>Strain ? .38 : .16;
        const double Decay=std::exp(-Lag*Dt);
        const double Integral=Demand*Dt+(Strain-Demand)*(1.-Decay)/Lag;
        Strain=Demand+(Strain-Demand)*Decay;
        Phase=std::fmod(Phase+Tau*(.26*Dt+.48*Integral),Tau);
        Press+=(Grip-Press)*(1.-std::exp(-Dt*6.));
        Tuck+=(Ramp((Speed-6.)/8.)-Tuck)*(1.-std::exp(-Dt*2.1));
        const double Response=1.-std::exp(-Dt*7.);
        Look+=(std::clamp((3.+Speed*.7)*Ahead,-.28,.28)*Ramp(Speed/3.)-Look)*Response;
        Bank+=(std::clamp(std::atan(Speed*Speed*Curve/9.80665),-.43,.43)-Bank)*Response;
    }
};

// Posture is a visual response, independent of cadence integration and ride data.
// Each clock measures uninterrupted intent. Consume only time past the delay,
// including the partial physics step which crosses it.
struct FDrivEffort
{
    FDrivBodyDrive Body;
    struct FPosture
    {
        double Clock=0., Rise=0.;
        bool Standing=false;

        void Step(double Dt,bool Stand,double Delay,double Up,double Down)
        {
            // Keep moving to the last confirmed pose during a short
            // dropout. Do not strand a rider halfway off the saddle.
            const double Hold=Stand==Standing ? Dt : std::clamp(Delay-Clock,0.,Dt);
            Rise=std::clamp(Rise+Hold*(Standing ? Up : -Down),0.,1.);
            Clock=Stand==Standing ? 0. : Clock+Dt;
            if (Stand!=Standing && Clock>=Delay)
            {
                Standing=Stand;
                Clock=0.;
                Rise=std::clamp(Rise+(Dt-Hold)*(Standing ? Up : -Down),0.,1.);
            }
        }
    };
    FPosture Player, Near, Middle, Far;

    double Stance(int K) const
    {
        switch(K)
        {
        case 0: return Player.Rise;
        case 2: return Near.Rise;
        case 5: return Middle.Rise;
        case 8: return Far.Rise;
        default: return 0.;
        }
    }

    void Step(double Dt,bool Active,int Style,bool WantsStand)
    {
        const bool Stand=Active && (Style==2 || (Style==0 && WantsStand));
        const bool Auto=Style==0 && Active;
        Player.Step(Dt,Stand,Auto ? (Stand ? .14 : .20) : 0.,1.37,1.72);
        Near.Step(Dt,Stand,Stand ? .29 : (Active ? .26 : .07),1.51,1.84);
        Middle.Step(Dt,Stand,Stand ? .46 : (Active ? .38 : .16),1.24,1.55);
        Far.Step(Dt,Stand,Stand ? .65 : (Active ? .49 : .23),1.42,1.68);
    }

    // Feet can keep turning under little or no pressure. Relax the sway
    // without stopping the cranks or changing actual cadence or watts.
    static double Load(double Last,double Dt,double Rpm,double Watts)
    {
        const double Torque=std::max(0.,Watts)*60./(6.283185307179586*std::max(40.,Rpm));
        const double Target=std::clamp(Rpm/66.,0.,1.)*std::clamp(Torque/32.,0.,1.);
        return Last+(Target-Last)*(1.-std::exp(-Dt*7.));
    }
};
