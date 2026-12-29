#pragma once
#include <algorithm>
#include <cmath>

// SI units. Route stations are separate from tyre travel and elapsed time.
// No random or frame-dependent state in these helpers.
namespace OsloBunchRules
{
    enum Role {Tourist,Birken,Junior,Pro,TimeTrial,Electric,Retired,WheelSitter};
    enum EventId {Casual,Dawn,Wednesday,GrandPrix,Sunday};
    struct Type { double Watts,Mass,CdA; int Kit; };
    inline constexpr Type Types[]={
        {162.,82.,.385,1},{230.,80.,.329,2},{221.,64.,.314,4},{320.,73.,.302,5},
        {270.,81.,.253,8},{156.,86.,.397,7},{153.,81.,.392,9},{198.,72.,.323,10}
    };
    inline double Limit(double A,double Lo,double Hi){return std::clamp(A,Lo,Hi);}
    inline double Fade(double A){const double X=Limit(A,0.,1.);return X*X*(3.-2.*X);}
    inline double Wrap(double S,double Length){return S-Length*std::floor(S/Length);}
    inline double Wind(double Gap,double Across)
    {
        if(Gap<1.4 || Gap>=13. || std::abs(Across)>1.32)return 0.;
        return .32*(1.-Fade((Gap-2.)/11.))*(1.-Fade((std::abs(Across)-.19)/1.13));
    }
    // Elliptic caps join two straight files. The faster line rolls forward
    // as the leader peels off into the recovering line. The period is in
    // travelled metres so a stopped bunch never rotates in place.
    struct Slot {double Ahead,Across;};
    inline Slot Rotation(int I,int N,double Distance)
    {
        constexpr double Pi=3.141592653589793, Gap=3.58, Side=.623;
        const double Half=.5*N*Gap, Run=Half-Gap;
        const double S=Wrap(I*Gap+Distance,Half*2.);
        if(S<Run)return {S-Run,-Side};
        if(S<Half){
            const double A=Pi*(S-Run)/Gap;
            return {1.21*std::sin(A),-Side*std::cos(A)};
        }
        if(S<Half+Run)return {Half-S,Side};
        const double A=Pi*(S-Half-Run)/Gap;
        return {-Run-1.21*std::sin(A),Side*std::cos(A)};
    }
    inline double Target(double Kmh,double Grade)
    {
        const double Base=Kmh/3.6;
        return Grade>0. ? std::max(1.65,Base/(1.+Grade*.184)) : std::min(16.,Base-Grade*1.32);
    }
    inline double PowerStep(double V,double Dt,double W,double M,double CdA,double Grade,double Shelter,double LimitV)
    {
        const double S=.01*Grade;
        const double Drag=.605*CdA*V*V*(1.-Shelter);
        const double Free=V-Dt*(M*9.80665*(S+.004)/std::sqrt(1.+S*S)+Drag)/(M+1.6);
        const double Gain=Dt*.972*W/(M+1.6);
        const double Next=.5*(Free+std::sqrt(Free*Free+4.*Gain));
        return Limit(V+Limit(std::min(Next,LimitV)-V,-4.8*Dt,2.9*Dt),0.,24.);
    }
}
