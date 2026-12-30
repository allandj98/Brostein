// cl /std:c++20 /EHsc /W4 /WX test_live_draft.cpp
#include "../Source/DrivOslo/LiveDraft5A.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace LiveDraft5A;

static double settled(Peer p, double speed = 10., double age = .1)
{
    return Step(0., 20., speed, true, age, &p, 1);
}

int main()
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Peer wheel{2.4, 10., 0., true};
    const double reference = settled(wheel);
    assert(reference > .31 && reference <= .32);
    assert(Lateral(0,0.) == -.93 && Lateral(1,0.) == .93);
    assert(Lateral(0,2.4) == -Lateral(1,-2.4));
    assert(std::abs(Lateral(0,2.4)) < std::abs(Lateral(0,1.6)));
    assert(settled({2.4,10.,Lateral(0,2.4),true}) > .29);

    // No air cover while leading, passing, oncoming or beside another rider.
    const Peer noCover[] = {
        {-3.,10.,0.,true}, {1.,10.,0.,true}, {2.,10.,0.,false},
        {3.,10.,1.4,true}, {13.,10.,0.,true}, {2.,0.,0.,true},
        {nan,10.,0.,true}, {3.,nan,0.,true}, {3.,10.,nan,true}
    };
    for (const Peer& p : noCover)
        assert(Step(reference,.01,10.,true,.1,&p,1) == 0.);
    assert(Step(reference,.01,10.,false,.1,&wheel,1) == 0.);
    assert(Step(reference,.01,10.,true,.1,nullptr,0) == 0.);
    assert(Step(reference,.01,10.,true,.1,&wheel,MaxPeers+1) == 0.);
    assert(Step(reference,.01,10.,true,.65,&wheel,1) == 0.);
    assert(Step(reference,.01,10.,true,nan,&wheel,1) == 0.);
    assert(Step(reference,.01,0.,true,.1,&wheel,1) == 0.);
    assert(Step(reference,.01,nan,true,.1,&wheel,1) == 0.);
    assert(Step(reference,nan,10.,true,.1,&wheel,1) == 0.);
    assert(Step(nan,.01,10.,true,.1,&wheel,1) > 0.);

    assert(settled(wheel,4.) < reference);
    assert(settled(wheel,10.,.55) < reference);
    assert(settled({5.,10.,0.,true}) > settled({9.,10.,0.,true}));
    assert(settled({2.4,10.,.9,true}) < settled({2.4,10.,.2,true}));
    assert(settled({2.4,3.,0.,true}) < reference);

    // Stable under slot changes, bounded even with a full visible field.
    Peer field[MaxPeers], reverse[MaxPeers];
    for (int i=0; i<MaxPeers; ++i)
    {
        field[i] = Peer{2.4+2.2*(i/2),10.,Lateral(i,3.),true};
        reverse[MaxPeers-i-1] = field[i];
    }
    const double bunch = Step(0.,20.,10.,true,.1,field,MaxPeers);
    assert(bunch > reference && bunch < MaxRelief);
    assert(std::abs(bunch-Step(0.,20.,10.,true,.1,reverse,MaxPeers))<1e-12);

    // Frame-rate independent over a one-second tow with fixed inputs.
    double at30 = 0., at144 = 0.;
    for (int i=0; i<30; ++i) at30 = Step(at30,1./30.,10.,true,.1,&wheel,1);
    for (int i=0; i<144; ++i) at144 = Step(at144,1./144.,10.,true,.1,&wheel,1);
    assert(at30 > 0. && at30 < reference && std::abs(at30-at144)<1e-12);
    std::printf("LiveDraft5A PASS: wheel %.4f, field %.4f, 1s %.4f\n",reference,bunch,at30);
}
