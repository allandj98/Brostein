#include "../Source/DrivOslo/DrivLots.h"
#include <cassert>
#include <iostream>

int main()
{
    FDrivLots Lots;
    assert(!Lots.Occupied(570.,7.) && Lots.Kerb(570.)==11.);
    Lots.Add(560.,18.,6.,4.,false);
    Lots.Add(570.,15.,2.45,3.05,true);
    Lots.Add(585.,-15.,2.45,3.05,true);
    assert(Lots.Occupied(560.,6.) && Lots.Occupied(565.,18.));
    assert(!Lots.Occupied(563.,8.) && !Lots.Occupied(560.,-6.));
    assert(Lots.Occupied(561.,13.) && !Lots.Occupied(561.,6.));
    assert(Lots.Occupied(561.,6.,.5));
    assert(Lots.Kerb(585.)==11. && Lots.Kerb(560.)==11.);
    for(int I=-20;I<=20;++I)
    for(int J=4;J<=15;++J)
    {
        const double X=I*.1;
        assert(Lots.Occupied(570.+X,J));
        assert(Lots.Occupied(585.+X,-J));
        assert(!Lots.Occupied(570.+X,-J));
        assert(Lots.Kerb(570.+X)==2.);
    }
    for(int K=-60;K<=60;++K)
    {
        const double S=570.+K*.1, Rise=Lots.Kerb(S);
        assert(Rise>=2. && Rise<=11. && std::abs(Rise-Lots.Kerb(S+.1))<.451);
    }
    std::cout<<"Access lanes, gardens, opposite verge and kerb ramps passed\n";
}
