#pragma once

#include "DrivSegment.h"
#include <cmath>

// Use the stopwatch's calibrated distance, not the turnaround or lane length.
// Invert it once per marker so artwork stays aligned after profile adjustments.
struct FDrivCountdown
{
    struct FMarker
    {
        int Remaining;
        double Station,Side;
        FMarker(int Metres,double Offset) : Remaining(Metres),Side(Offset)
        {
            double A=FDrivSegment::StartGate, B=FDrivSegment::FinishGate;
            for(int I=0;I<36;++I)
            {
                const double S=.5*(A+B);
                if(FDrivSegment::Remaining(S)>Remaining) A=S;
                else B=S;
            }
            Station=.5*(A+B);
        }
    };

    // Signed distance from road centre, positive on the uphill rider's right.
    // Stand opposite the Krags vei junction and outside the bend by the lake.
    inline static const FMarker Markers[]={
        {5000,-4.21},{4000,4.26},{3000,4.23},{2000,4.19},{1000,4.18},
        {800,4.19},{600,4.17},{400,-4.20},{200,4.19}
    };
    static constexpr int Count=sizeof(Markers)/sizeof(Markers[0]);

    // Pivot above the hips. A fan cheers a little harder as the rider passes.
    static double Sway(int I,double Station,double Seconds)
    {
        const double Gap=std::abs(Markers[I].Station-Station);
        if(Gap>=55.) return 0.;
        const double T=Gap<=10.?1.:(55.-Gap)/45.;
        const double Phase=Seconds*(2.78+.17*(I%4))+I*2.39;
        return T*T*(3.-2.*T)*(2.65*std::sin(Phase)+.67*std::sin(1.67*Phase));
    }
};
