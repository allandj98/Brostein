#include "../Source/DrivOslo/DrivEffort.h"
#include <cassert>
#include <iostream>

int main()
{
    for(int Hz:{24,30,60,90,120,144})
    {
        FDrivEffort E;
        const double Dt=1./Hz;
        double Hard=0.,Soft=0.;
        for(int I=0;I<Hz;++I)
        {
            E.Step(Dt,true,0,I%2==0);
            assert(E.Stance(0)==0.);
            Soft=FDrivEffort::Load(Soft,Dt,95.,45.);
            Hard=FDrivEffort::Load(Hard,Dt,95.,510.);
        }
        assert(Soft>.13 && Soft<.15 && Hard>.999);
        for(int I=1;I<=2*Hz;++I)
        {
            E.Step(Dt,true,0,true);
            auto Check=[&](int K,double Delay,double Rate)
            {
                const double Expected=std::clamp((I*Dt-Delay)*Rate,0.,1.);
                assert(std::abs(E.Stance(K)-Expected)<1e-12);
            };
            Check(0,.14,1.37);
            Check(2,.29,1.51);
            Check(5,.46,1.24);
            Check(8,.65,1.42);
            for(int K:{1,3,4,6,7,9,10}) assert(E.Stance(K)==0.);
        }
        for(int I=0;I<Hz;++I)
        {
            E.Step(Dt,false,2,false);
            Hard=FDrivEffort::Load(Hard,Dt,95.,0.);
        }
        for(int K=0;K<=10;++K) assert(E.Stance(K)==0.);
        assert(Hard<.001);
        E.Step(Dt,true,2,false);
        assert(E.Stance(0)>0.);
        E.Step(Dt,true,1,true);
        assert(E.Stance(0)==0.);
        for(int I=0;I<Hz/2;++I) E.Step(Dt,true,0,true);
        double Last=E.Stance(0);
        assert(Last>0. && Last<1.);
        for(int I=0;I<Hz;++I)
        {
            E.Step(Dt,true,0,I%2==1);
            assert(E.Stance(0)>=Last);
            Last=E.Stance(0);
        }
        assert(Last==1.);
        E=FDrivEffort{};
        assert(E.Stance(0)==0.);
    }
    std::cout<<"24/30/60/90/120/144 Hz: stagger, threshold noise, interrupted transitions, manual style, zero-load and coast passed\n";
}
