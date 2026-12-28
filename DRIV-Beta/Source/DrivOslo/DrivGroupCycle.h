#pragma once
#include "DrivCadence.h"
#include "DrivFormation.h"

// Independent cranks for the ten visual companions. A phase offset on the
// player's cranks would strand every other pedal at a different angle on
// freewheel. Alter angular velocity instead, then coast each bike separately.
struct FDrivGroupCycle
{
    static constexpr int Count=int(sizeof(DrivFormation::Pack)/sizeof(DrivFormation::Pack[0]))-1;
    FDrivCadence Drive[Count+1];
    double Phase[Count+1]={};
    static double Ratio(int K) { return 1.+(K%2?1.:-1.)*(.026+.004*K)/1.45; }
    FDrivGroupCycle() { Reset(0.,0.); }
    void Reset(double Start,double Rpm)
    {
        for (int K=1;K<=Count;++K)
        {
            const double Seed=Start+.277*K;
            Phase[K]=Seed-std::floor(Seed);
            Drive[K]=FDrivCadence{};
            Drive[K].Rpm=Ratio(K)*Rpm;
        }
    }
    void Step(double Dt,double Rpm,double Speed)
    {
        for (int K=1;K<=Count;++K)
            Phase[K]=Drive[K].AdvanceBy(Dt,Rpm*Ratio(K),Speed,Phase[K]);
    }
};
