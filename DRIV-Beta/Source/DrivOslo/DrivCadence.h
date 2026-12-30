#pragma once
#include <cmath>
#include <algorithm>

// Render state only. Never send the filtered angular speed to the trainer,
// ride metrics or segment timer. Cranks are vertical at phase zero.
struct FDrivCadence
{
    // Interactive demo only. Limit preferred cadence to the wheel speed
    // and a virtual 34/34 to 52/11 drivetrain. Match the 340 mm rolling
    // radius in FDrivMotion::Evaluate. The existing filter handles transitions.
    static double DemoCadence(double Speed,double Watts,double Grade)
    {
        if (Speed<=0. || Watts<=0.) return 0.;
        const double WheelRpm=60.*Speed/(6.283185307179586*.340);
        const double Preferred=std::clamp(74.+Watts*.044-Grade*.52,56.,110.);
        return std::clamp(Preferred,WheelRpm*11./52.,WheelRpm);
    }

    double Rpm=0., Start=0., Advance=0., Rate=0., Elapsed=0., Duration=0.;
    double AdvanceBy(double Dt, double Cadence, double Speed, double Phase,double Ahead=0.)
    {
        if (Cadence>0.)
        {
            Duration=0.;
            const double Decay=std::exp(-Dt/.082);
            const double T=Dt*Cadence+.082*(Rpm-Cadence)*(1.-Decay);
            Rpm=Cadence+(Rpm-Cadence)*Decay;
            Phase+=T/60.;
        }
        else if (Rpm>0.)
        {
            if (!Duration)
            {
                Rate=Rpm/60.;
                Start=Phase;
                Elapsed=0.;
                // In this rig the right pedal is level at 1/4 or 3/4 turn.
                // Settle forwards. At very low speeds simply take the load off.
                // Right-hand bends have positive signed curvature. Right pedal
                // is at the top at phase zero. Only choose a new resting point
                // once, as cadence drops to zero. Never turn a stopped crank.
                const bool Corner=Speed>=4. && Speed*Speed*std::abs(Ahead)>1.22;
                const double Rest=Corner ? (Ahead>0. ? 0. : .5) : .25;
                const double Period=Corner ? 1. : .5;
                Advance=Rest+Period*std::ceil((Phase-Rest+.04*Rate)/Period)-Phase;
                if (Speed<1. || Rate<.89) Advance=.09*Rate;
                Duration=2.*Advance/Rate;
            }
            Elapsed+=Dt;
            const double U=Elapsed<Duration ? Elapsed/Duration : 1.;
            Phase=Start+Advance*U*(2.-U);
            Rpm=60.*Rate*(1.-U);
        }
        return Phase-std::floor(Phase);
    }
};
