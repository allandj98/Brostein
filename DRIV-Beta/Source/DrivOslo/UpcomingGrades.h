#pragma once

// Independent of the renderer. The caller resolves each forward distance to
// an actual course station, including return legs, loops and the Gåsbu fork.
namespace RideAhead
{
    constexpr int Sections=100;
    struct Profile
    {
        double Z[Sections+1]{};
        double Span=0., Low=0., High=0., Gain=0., Steepest=0., At=0.;
        int Window=1;
        double Grade(int I) const
        {
            const int Start=I+Window>Sections ? Sections-Window : I;
            return Span>0. ? (Z[Start+Window]-Z[Start])*(100.*Sections)/(Window*Span) : 0.;
        }
    };

    // A rolling 100 m grade is less noisy than the slope between two road
    // vertices. When less remains, use only the remaining course.
    template<class Elevation>
    Profile Sample(double Remaining,const Elevation& Height)
    {
        Profile P;
        if(Remaining<=0.)return P;
        P.Span=Remaining>2000.?2000.:Remaining;
        P.Window=P.Span<=100.?Sections:int(100.*Sections/P.Span+.5);
        P.Low=P.High=P.Z[0]=Height(0.);
        for(int I=1;I<=Sections;++I)
        {
            const double H=Height(P.Span*I/Sections);
            P.Z[I]=H;
            if(H>P.High)P.High=H;
            if(H<P.Low)P.Low=H;
            if(H>P.Z[I-1])P.Gain+=H-P.Z[I-1];
        }
        for(int I=0;I+P.Window<=Sections;++I)
        {
            const double Grade=P.Grade(I);
            if(Grade>P.Steepest+.001){P.Steepest=Grade;P.At=P.Span*I/Sections;}
        }
        return P;
    }
}
