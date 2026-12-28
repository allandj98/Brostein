#include "../Source/DrivOslo/DrivShowcase.h"
#include <cmath>
#include <cassert>
#include <iostream>

int main()
{
    for (const int Hz : {24, 30, 60, 90, 144})
    {
        DrivShowcase::Timeline Clock;
        double Phase=0.,LastRpm=0.;
        int Cuts=0;
        double Time=0., CoastTime=0., SideTime=0., Speed=0.;
        bool Side=false;
        for (int i=0; i<109*Hz; ++i)
        {
            Clock.Advance(1./Hz,
                [&](const DrivShowcase::Shot& Shot)
                {
                    assert(&Shot==&DrivShowcase::Shots[Cuts%5]);
                    ++Cuts;
                    Speed=Shot.Speed;
                    Side=Shot.SideCamera;
                    Phase=.615;
                    LastRpm=Shot.Rpm;
                    assert(Shot.Watts>0.);
                },
                [&](double Dt, double Rpm, double Watts)
                {
                    assert(Dt>0. && Dt<=1./60.+1.e-10);
                    const double Before=Phase; Phase+=Rpm*Dt/60.; LastRpm=Rpm; assert(Speed>0. && ((Before==Phase)==(Rpm==0.)));
                    Time+=Dt;
                    if (Side) SideTime+=Dt;
                    if (Rpm==0.)
                    {
                        assert(Watts==0. && Cuts%5==0);
                        CoastTime+=Dt;
                    }
                });
        }
        assert(Clock.Index==0 && Clock.Starting && Cuts==25);
        assert(std::abs(Time-109.)<1.e-7 && std::abs(CoastTime-18.)<1.e-7);
        assert(std::abs(SideTime-14.)<1.e-7 && LastRpm==0.);
    }
    std::cout<<"Showcase timing OK at 24, 30, 60, 90 and 144 Hz\n";
}
