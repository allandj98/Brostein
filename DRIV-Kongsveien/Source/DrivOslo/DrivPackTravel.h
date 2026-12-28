#pragma once
#include "DrivFormation.h"
#include <cmath>

// Wheel travel only, in metres. A rider on the inside of a hairpin covers
// less ground than one on the outside. Reuse their actual world positions
// (centimetres), including grade, line changes and the access road.
struct FDrivPackTravel
{
    static constexpr int Count=int(sizeof(DrivFormation::Pack)/sizeof(DrivFormation::Pack[0]))-1;

    void Reset()
    {
        for (auto& T : Tracks) T=Track{};
    }

    template<class Point>
    double Update(int K,double Station,double Distance,double Support,const Point& Base)
    {
        if (K<=0 || K>Count) return Distance;
        auto& T=Tracks[K];
        const double NextStation=Station-T.Station;
        if (!T.Ready || NextStation<0. || NextStation>2. || Distance<T.Distance ||
            Distance-T.Distance>2. || Support<T.Support || Support-T.Support>2.)
        {
            // Re-anchor after a cut, teleport or long period hidden. Never
            // treat the chord across a hairpin as a wheel displacement.
            T.Travel=Distance+DrivFormation::Gap(K,Support);
            T.Last=0.;
            T.Ready=true;
        }
        else
        {
            const double X=.01*(Base.X-T.X),Y=.01*(Base.Y-T.Y),Z=.01*(Base.Z-T.Z);
            const double D=std::sqrt(X*X+Y*Y+Z*Z);
            if (D>0.)
            {
                T.Travel+=D;
                if (T.Last>0.)
                {
                    // For consecutive chords of lengths a,b and unit vectors
                    // u,v, k^2 ~ 8*(1-dot(u,v))/(a+b)^2. Arc = b+k^2*b^3/24.
                    // Bound the estimate for sudden starts and line changes.
                    const double Sum=T.Last+D;
                    const double Dot=(X*T.DX+Y*T.DY+Z*T.DZ)/(D*T.Last);
                    const double K2=8.*(1.-Dot)/(Sum*Sum);
                    if (K2>0.) T.Travel+=D*D*D*(K2<.04 ? K2 : .04)/24.;
                }
                T.DX=X; T.DY=Y; T.DZ=Z; T.Last=D;
            }
        }
        T.X=Base.X; T.Y=Base.Y; T.Z=Base.Z;
        T.Station=Station; T.Distance=Distance; T.Support=Support;
        return T.Travel;
    }

private:
    struct Track
    {
        double Station=0.,Distance=0.,Support=0.,Travel=0.;
        double X=0.,Y=0.,Z=0.,DX=0.,DY=0.,DZ=0.,Last=0.;
        bool Ready=false;
    };
    Track Tracks[Count+1];
};
