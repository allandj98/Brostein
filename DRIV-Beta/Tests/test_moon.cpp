#include "../Source/DrivOslo/U3Moon.h"
#include <cassert>
#include <cstdio>

int main(){
    // USNO, primary phases in January 2027, UTC. The ecliptic latitude
    // generally prevents the phase fraction from reaching exactly 0 or 1.
    constexpr double Jan1=1798761600.;
    auto Oslo=[](double Seconds){return U3Moon::Observe(Seconds,59.92,10.73);};
    auto Phase=[&](int Day,int Hour,int Minute){
        return Oslo(Jan1+86400.*(Day-1)+3600.*Hour+60.*Minute).Fraction;
    };
    assert(Phase(7,20,24)<.005);
    assert(std::abs(Phase(15,20,34)-.5)<.01);
    assert(Phase(22,12,17)>.995);
    assert(std::abs(Phase(29,10,55)-.5)<.01);
    assert(Phase(14,20,34)<Phase(16,20,34));
    assert(Phase(28,10,55)>Phase(30,10,55));
    // Independent PyEphem observations at sea level without refraction.
    assert(std::abs(Oslo(Jan1+18*3600).Altitude+47.788)<.15);
    const double Evening=Jan1+21*86400+18*3600;
    const auto Full=Oslo(Evening);
    assert(std::abs(Full.Altitude-18.332)<.15 && std::abs(Full.Bearing-82.980)<.15);
    assert(Full.Radius>.004 && Full.Radius<.0051);
    const auto Calpe=U3Moon::Observe(Evening,38.66,.02);
    assert(std::abs(Calpe.Altitude-Full.Altitude)>1.);
    assert(std::abs(Calpe.Fraction-Full.Fraction)<1.e-8);
    std::puts("PASS lunar quarters, horizon, local bearing, angular size and phase");
}
