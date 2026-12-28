#pragma once
#include <cmath>

// Metres along / across the uphill lane, parameterised by active riding
// seconds. Stateless so mesh animation and placement see the exact same gap.
namespace DrivFormation
{
    struct Pacer
    {
        double Ahead, Across, Tempo, Phase;
    };

    // Stagger varies along the group. The middle and front pairs can trade
    // the lead without crossing tracks. Keep each file >=3.8 m apart at rest.
    inline constexpr Pacer Pack[]={
        { 0.00,1.52,1.00,0.00},
        { 3.88,0.83,0.91,0.76}, { 5.38,2.29,1.13,4.39},
        { 8.54,0.90,1.07,2.32}, { 9.20,2.39,0.84,1.78},
        {12.86,0.78,1.17,5.51}, {13.07,2.25,0.98,3.11},
        {16.81,0.85,0.80,1.06}, {17.62,2.33,1.04,5.97},
        {21.11,0.89,1.10,3.74}, {21.63,2.37,0.94,2.06}
    };

    inline double Gap(int K,double T)
    {
        if (K<=0 || K>=int(sizeof(Pack)/sizeof(Pack[0]))) return 0.;
        const auto& P=Pack[K];
        // Bounded surges, +/-44 cm and less than 12 cm/s relative speed.
        return P.Ahead+.29*std::sin(.171*P.Tempo*T+P.Phase)
            +.15*std::sin((.342-.037*P.Tempo)*T+2.31*P.Phase);
    }

    inline double Offset(int K,double T)
    {
        if (K<=0 || K>=int(sizeof(Pack)/sizeof(Pack[0]))) return 0.;
        const auto& P=Pack[K];
        // Slow independent line choices with tiny quicker corrections.
        // Track centres span [0.606,2.564] m from the road centreline.
        return P.Across-Pack[0].Across+.114*std::sin(.217*P.Tempo*T+2.17*P.Phase)
            +.044*std::sin((.54-.13*P.Tempo)*T-P.Phase)
            +.016*std::cos(.782*P.Tempo*T+4.13*P.Phase);
    }
}
