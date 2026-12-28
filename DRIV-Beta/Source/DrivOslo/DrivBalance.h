#pragma once
#include <algorithm>
#include <cmath>

namespace DrivBalance
{
    // The roll and DRV2 pose must enter and leave the saddle together.
    inline double PoseBlend(double Rise)
    {
        const double T=std::clamp(Rise,0.,1.);
        return T*T*(3.-2.*T);
    }

    // Add to turn bank. DRV2 already moves hips and shoulders toward the
    // loaded pedal (phase delays .44 and .40 rad). Let the bike tip away
    // just enough to keep the hips central without cancelling the shoulders.
    // Use the same cycle as the mesh, including when the crank stops.
    inline double SwayDegrees(double Cycle,double Rise,double LoadBlend)
    {
        constexpr double Pi=3.141592653589793;
        const double Amplitude=.014+.050*PoseBlend(Rise); // radians
        return -(180./Pi)*Amplitude*std::sin(2.*Pi*Cycle-.415)*std::clamp(LoadBlend,0.,1.);
    }

    inline double RollDegrees(double BankDegrees,double Cycle,double Rise,double LoadBlend)
    {
        // Only soften the combined angle near a pedal strike. Unit slope
        // at 22 degrees, approaching 25 degrees on either side. This also
        // protects a stationary inside pedal during a fast descent.
        const double Roll=BankDegrees+SwayDegrees(Cycle,Rise,LoadBlend);
        const double Excess=std::abs(Roll)-22.;
        if (Excess<=0.) return Roll;
        return std::copysign(22.+3.*std::tanh(Excess/3.),Roll);
    }
}
