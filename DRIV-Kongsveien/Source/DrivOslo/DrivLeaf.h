#pragma once

#include <cmath>
#include <cstdint>

namespace DrivLeaf
{
    // Slots wrap well outside the visible patch. Every property comes from a
    // fixed patch of ground and ride time, independent of speed or frame rate.
    constexpr int Count=28;
    constexpr double Step=3.;
    constexpr double Pi=3.141592653589793;
    struct Sample
    {
        double Station, Side, Height, Length, Yaw, Tilt;
    };

    inline double Ease(double T)
    {
        return T<=0. ? 0. : T>=1. ? 1. : T*T*(3.-2.*T);
    }

    inline Sample At(int Slot,double RiderStation,double RideSeconds,double End)
    {
        const int First=int(std::floor(RiderStation/Step))-Count/2;
        const int Cell=First+((Slot-First)%Count+Count)%Count;
        std::uint32_t Seed=std::uint32_t(Cell)*2654435761u+326891u;
        const auto Next=[&Seed]() {
            Seed=1664525u*Seed+1013904223u;
            return (Seed>>8)*(1./16777216.);
        };
        const double Root=(Cell+Next())*Step;
        const double Sign=Next()<.5 ? -1. : 1.;
        const double Phase=Next();
        const double Period=5.2+3.4*Next();
        const double Time=Phase+RideSeconds/Period;
        const double Life=Time-std::floor(Time);
        const double Pulse=Ease(Life/.12)*Ease((1.-Life)/.16);
        const double Curl=Life*Pi*(3.+2.*Next())+Root;
        const double Station=Root+1.5*Life+.25*std::cos(Curl);
        const double Side=Sign*(2.60+.21*std::sin(Curl)+.25*Next());
        const double Above=1.6+1.7*Next();
        const double Height=.06+Above*(1.-Life)+.14*std::sin(Curl)*Pulse;
        const double Envelope=Ease((36.-std::abs(Station-RiderStation))/11.)*
            Ease((Station-1.)/3.)*Ease((End-1.-Station)/3.);
        const double Size=(.075+.052*Next())*Pulse*Envelope;
        return {Station,Side,Height,Size,Curl+.6*std::sin(2.*Curl),1.12*std::cos(Curl*1.3)};
    }
}
