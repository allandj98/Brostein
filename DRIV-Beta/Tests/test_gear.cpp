#include "../Source/DrivOslo/DrivCadence.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>

// The DRV2 rolling radius and crank phases are independently checked against
// the actual packed wheel and cleat positions in test_motion_contact.cpp.
int main()
{
    std::ifstream File("Content/DrivData/tryvann.csv");
    std::vector<double> Height;
    double X,Y,Z;
    char Sep;
    while (File>>X>>Sep>>Y>>Sep>>Z) Height.push_back(Z);
    assert(Height.size()==2796);
    const double End=(Height.size()-1)*2.;
    const auto At=[&](double S)
    {
        const int I=std::min(int(S*.5),int(Height.size())-2);
        return Height[I]+(Height[I+1]-Height[I])*(S*.5-I);
    };
    const auto Cadence=FDrivCadence::DemoCadence;
    int Checks=0;
    for (double S=0.; S<=End; S+=2.)
    {
        // Match the 18 m sampling window, including the two timing gates.
        const double A=std::max(0.,S-9.), B=std::min(End,S+9.);
        for (double Dir : {-1.,1.})
        {
            const double Grade=Dir*100.*(At(B)-At(A))/(B-A);
            for (double Power : {10.,300.,1800.})
            {
                assert(Cadence(0.,Power,Grade)==0.);
                double Last=0.;
                for (double V : {.01,1.,2.5,5.,8.,12.,18.,24.})
                {
                    const double Rpm=Cadence(V,Power,Grade);
                    const double Gear=60.*V/(6.283185307179586*.340*Rpm);
                    assert(Gear>=1.-1.e-10 && Gear<=52./11.+1.e-10);
                    assert(Rpm>=Last && Cadence(V,0.,Grade)==0.);
                    Last=Rpm;
                    ++Checks;
                }
            }
        }
    }
    assert(std::abs(Cadence(5.,300.,8.)-83.04)<1.e-8);
    for (int Hz : {24,30,60,90,144})
    {
        FDrivCadence Drive;
        double P=0.;
        for (double V : {0.,1.,5.,12.,24.})
        {
            const double Target=Cadence(V,300.,8.);
            for (int I=0; I<2*Hz; ++I)
                P=Drive.AdvanceBy(1./Hz,Target,V,P);
            assert(std::abs(Drive.Rpm-Target)<1.e-6);
        }
        for (int I=0; I<2*Hz; ++I)
            P=Drive.AdvanceBy(1./Hz,Cadence(24.,0.,-8.),24.,P);
        assert(Drive.Rpm==0. && std::abs(std::remainder(P-.25,.5))<1.e-8);
    }
    std::cout<<Checks<<" gear checks, 5 cadence transitions to coasting. 300 W at 8%: "
             <<Cadence(0.,300.,8.)<<", "<<Cadence(1.,300.,8.)<<", "<<Cadence(5.,300.,8.)
             <<", "<<Cadence(24.,300.,8.)<<" rpm at 0, 1, 5, 24 m/s\n";
}
