// Build with cl /std:c++20 /EHsc /W4 /WX test_u2_metrics.cpp.
#define DRIV_METRICS_TEST
#include "../Source/DrivOslo/U2Metrics.h"
#include <cassert>
#include <cstdio>
static void near(double x,double y){assert(std::abs(x-y)<1e-7);}
int main(){
    using U2::FTelemetry;
    FTelemetry a;a.Kg=90.;
    assert(a.Cfg.Valid());
    assert(a.Cfg.Zone(192)==0&&a.Cfg.Zone(193)==1&&a.Cfg.Zone(526)==6);
    assert(a.Cfg.Zone(136,true)==0&&a.Cfg.Zone(137,true)==1);
    a.Cfg.Power[0]=202;a.Cfg.OwnPower=true;a.Cfg.Ftp=340;a.Cfg.Defaults();
    assert(a.Cfg.Power[0]==202&&a.Cfg.Valid());
    a.Cfg.OwnPower=false;a.Cfg.Defaults();assert(a.Cfg.Power[0]==187);
    a.Step(0,500.,130.,90.);
    assert(a.NP()<0&&a.Mean(3)<0&&a.Power.Time==0);
    for(int i=0;i<3600*60;i++)a.Step(1./60.,340.,171.,95.);
    near(a.NP(),340.);near(a.IFactor(),1.);near(a.TSS(),100.);near(a.WattsZone[3],3600.);
    near(a.Value(15),1224.);near(a.Value(16),1224000./(4184*.24));near(a.Value(5),340./90.);
    near(a.Value(12),171.*100./190.);near(a.HeartZone[3],3600.);
    assert(a.Windows==3571);
    for(int i=0;i<20;i++)assert(a.Value(i)>=0.);
    a.Pause();assert(a.Mean(3)<0.&&a.Heart.Current<0.);
    a.Step(2.,0.,-1.,0.);assert(a.Mean(3)<0.);near(a.Heart.Avg(),171.);
    a.Step(1.,0.,0.,-1.);near(a.Mean(3),0.);near(a.Power.Avg(),340.*3600./3603.);
    near(a.Cadence.Avg(),95.*3600./3602.);near(a.NP(),340.);
    near(a.WattsZone[0],3.);
    a.Step(3.,-1.,150.,-1.);
    assert(a.Mean(3)<0.);near(a.Power.Time,3603.);near(a.Heart.Time,3603.);
    FTelemetry b;
    b.Step(29.25,300.,-1.,-1.);b.Step(.75,0.,-1.,-1.);
    near(b.NP(),292.5);near(b.Mean(3),225.);near(b.Mean(5),255.);near(b.Mean(10),277.5);near(b.Mean(30),292.5);
    b.Step(1.,0.,-1.,-1.);
    near(b.NP(),std::pow((std::pow(292.5,4)+std::pow(282.5,4))/2.,.25));
    b.Pause();b.Step(29.,650.,-1.,-1.);b.Pause();b.Step(1.,650.,-1.,-1.);
    assert(b.Windows==2&&b.Mean(3)<0.);
    for(int i=0;i<5;i++)b.NextView();
    assert(b.View==1);
    std::puts("PASS 1 h at FTP, all 20 live fields, rolling means, missing sensors, zeroes, weighted fractional windows, pauses, zone boundaries and five views");
}
