#include "../Source/DrivOslo/DrivGroupCycle.h"
#include <cassert>
#include <iostream>
#include <array>

int main()
{
    FDrivGroupCycle G;
    static_assert(G.Count==10);
    int Stops=0,Steps=0;
    for(double Rpm : {57.,68.,90.,125.})
    for(int I=0;I<100;++I)
    {
        std::array<double,11> Ref{};
        for (int Hz : {30,60,120})
        {
            G.Reset(.01*I,Rpm);
            auto Step=[&](double Cadence)
            {
                const auto Last=G;
                G.Step(1./Hz,Cadence,6.);
                for (int K=1;K<=G.Count;++K)
                {
                    double D=G.Phase[K]-Last.Phase[K];
                    if (D<-.5) D+=1.;
                    assert(D>=-1e-12 && D<=2.2/Hz);
                    assert(G.Phase[K]>=0 && G.Phase[K]<1.);
                    ++Steps;
                }
            };
            for(int J=0;J<2*Hz;++J) Step(0.);
            for(int K=1;K<=G.Count;++K)
            {
                assert(G.Drive[K].Rpm==0.);
                assert(std::abs(std::abs(G.Phase[K]-.5)-.25)<1.e-12);
                ++Stops;
            }
            for(int J=0;J<Hz;++J) Step(21.);
            for(int J=0;J<Hz;++J) Step(Rpm);
            for(int K=1;K<=G.Count;++K)
            {
                if(Hz==30) Ref[K]=G.Phase[K];
                assert(std::abs(Ref[K]-G.Phase[K])<1e-11);
            }
        }
    }
    G.Reset(.615,87.);
    for(int I=0;I<5400;++I) G.Step(1./60.,I%21<5?0.:87.,5.);
    G.Reset(.615,87.);
    for(int K=1;K<=G.Count;++K)
    {
        assert(G.Drive[K].Duration==0.);
        assert(std::abs(G.Phase[K]-std::fmod(.615+.277*K,1.))<1.e-12);
    }
    std::cout<<Stops<<" level coasts, "<<Steps<<" forward/idle steps, 30/60/120 Hz and clip reset OK\n";
}
