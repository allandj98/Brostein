#pragma once

// Stations are horizontal metres from Fosenhallen, independent of travel direction.
// Reproduce from Route/Kopparen/generate.mjs.
namespace Kopparen
{
    inline constexpr int Stations = 4865;
    inline constexpr double Lead = 200.;
    inline constexpr double GravelStart = 4672.;
    inline constexpr double TurnOff = 4408.;
    inline constexpr bool IsGravel(double S) { return S >= GravelStart; }

    // Taper the width through the approach to each change of road class.
    inline double Transition(double S, double At, double Span)
    {
        const double T=(S-At)/Span+.5;
        return T<=0. ? 0. : T>=1. ? 1. : T*T*(3.-2.*T);
    }
    inline double HalfWidth(double S)
    {
        return 1.65+1.85*Transition(S,178.,36.)-.95*Transition(S,Lead+1320.,64.)-.34*Transition(S,TurnOff,36.)
            -.36*Transition(S,GravelStart,36.);
    }
    inline double Lane(double S) { return HalfWidth(S)*.435; }
    inline double CrownCm(double Y, double Width) { return -2.4*(Y/Width)*(Y/Width); }
}
