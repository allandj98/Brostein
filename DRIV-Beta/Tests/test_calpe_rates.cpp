#include "../Source/DrivOslo/CalpeRates.h"

// All measurements here exercise an in-memory clock. Never connect hardware,
// touch any profile or write an Unreal session marker in these tests.
int main()
{
    static_assert(FCalpeRates::Start==29726 && FCalpeRates::Finish==36226);
    auto ride=[](int mode){
        FCalpeRates a;
        double from=a.Start-.05, time=3650.;
        if(mode==5)a.Reset(true);
        for(int i=0;i<65001;++i){
            if(mode==4 && i==100)a.Stop();
            if(mode==6 && i==1200)from+=100.;
            double to=from+.1;
            if(a.Advance(from,to,.02,mode==7?0.:242.,time,mode!=1 && (mode!=2 || i!=3500)))
                a.Confirm(mode==3?705.:1300.,6500.);
            from=to;time+=.02;
        }
        return a;
    };
    FCalpeRates valid=ride(0);
    if(!valid.Done || !valid.Qualified || valid.BestMs!=1300000)return 1;
    if(valid.BestStart<3650.009999 || valid.BestStart>3650.010001)return 2;
    if(valid.Joules<314599.99 || valid.Joules>314600.01)return 3;
    for(int mode=1;mode<=7;++mode)if(ride(mode).BestMs)return 10+mode;
    FCalpeRates skip;
    if(skip.Advance(skip.Start-1,skip.Finish,.01,240.,0.,true) || skip.BestMs || !skip.Interrupted)return 21;
    FCalpeRates stop;
    stop.Advance(stop.Start,stop.Start+.1,.02,240.,0.,true);
    stop.Advance(stop.Start+.1,stop.Start+.1,.05,0.,.02,true);
    if(stop.Elapsed<.06999 || stop.Elapsed>.07001)return 22;
    valid.Reset(false);
    if(valid.BestMs!=1300000 || valid.Done || valid.Running)return 23;
    return 0;
}
