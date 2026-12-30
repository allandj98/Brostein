// Standalone C++20 test. No Unreal installation or trainer needed.
#include "../Source/DrivOslo/UpcomingGrades.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using RideAhead::Sample;
    const auto Flat=Sample(5000.,[](double){return 20.;});
    assert(Flat.Span==2000. && Flat.Gain==0. && Flat.Low==20. && Flat.Steepest==0.);
    const auto Rise=Sample(2000.,[](double X){return X<420.?0.:X>640.?22.:(X-420.)*.1;});
    assert(std::abs(Rise.Steepest-10.)<1.e-6 && Rise.At==420. && Rise.Gain==22.);
    const auto Short=Sample(12.5,[](double X){return X*.08;});
    assert(Short.Span==12.5 && Short.Window==100 && std::abs(Short.Steepest-8.)<1.e-6);
    const auto Back=Sample(1200.,[](double X){return (1200.-X)*.08;});
    assert(Back.Gain==0. && Back.Steepest==0. && std::abs(Back.Grade(99)+8.)<1.e-6);
    const auto Finish=Sample(0.,[](double){assert(false);return 0.;});
    assert(Finish.Span==0. && Finish.Grade(0)==0.);
    std::puts("PASS flat, upcoming 10% climb at 420 m, last 12.5 m, return, finish");
}
