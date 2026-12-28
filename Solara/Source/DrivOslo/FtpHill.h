#pragma once
#include "FtpCourse.h"

namespace FtpHill
{
    inline constexpr int Id=10;
    inline constexpr double WarmSeconds=600., TestSeconds=1200.;
    inline constexpr double Gain=(RiseEnd-WarmEnd)*.05+(Summit-HillStart)*.06;
    inline constexpr double Stops[]={WarmEnd,RiseEnd,HillStart,Summit,Coast,Finish};
    inline constexpr double DemoStops[]={WarmEnd,RiseEnd,HillStart,HillStart+4800.,Summit,Coast};
    inline double NextGate(double S)
    {
        for(double Gate:Stops) if(S<Gate) return Gate;
        return Finish;
    }
    inline double DemoPower(double S)
    {
        return S<WarmEnd?200.:S<RiseEnd?400.:S<HillStart?200.:S<Summit?350.:200.;
    }
    inline double GradeAt(double S,double RoadGrade)
    {
        if(S<WarmEnd || S>=Coast) return 0.;
        if(S<RiseEnd) return 5.;
        if(S<HillStart) return 0.;
        return S<Summit?6.:RoadGrade;
    }
}

struct FFtpEffort
{
    double Elapsed=0., Joules=0.;
    bool bComplete=false, bValid=true, bFromTrainer=false;
    double Average() const { return Elapsed>0.?Joules/Elapsed:0.; }
    double Estimate() const { return Average()*.95; }
    void Reset(double S)
    {
        *this=FFtpEffort{};
        if(S>FtpHill::HillStart)
        {
            bValid=false;
            Elapsed=S>=FtpHill::Summit?FtpHill::TestSeconds:(S-FtpHill::HillStart)/5.;
        }
    }
    void Accumulate(double Dt,double Watts)
    {
        if(bComplete) return;
        Joules+=Dt*Watts;
        Elapsed+=Dt;
        if(Elapsed>=FtpHill::TestSeconds-1.e-8)
        {
            Elapsed=FtpHill::TestSeconds;
            bComplete=true;
        }
    }
};
