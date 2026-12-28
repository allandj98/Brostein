#include "../Source/DrivOslo/DrivFormation.h"
#include "../Source/DrivOslo/DrivPath.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

// Frozen reference: previous DrivSpin formulas, including integer K/2.
namespace Before
{
    double Gap(int K,double T)
    {
        if (!K) return 0.;
        constexpr double D[]={0.,3.47,4.67,7.37,8.43,11.01,12.52,15.33,16.25,19.2,20.17};
        return 1.10*D[K]+.3294*std::sin(.294*T+.31*K+.93*std::sin(.067*T+K))+
            .45*std::sin(.193*T+K*.32)+.23*std::cos(.41*T+.83*K);
    }
    double Offset(int K,double T)
    {
        constexpr double L[]={1.52,.79,2.25,1.02,2.49,.67,2.04,1.12,2.37,.97,2.12};
        return !K?0.:L[K]-1.52+.1525*std::sin(.294*T+.31*K+.93*std::sin(.067*T+K))+
            .13*std::sin(.33*T+K/2)+.032*std::cos(.80*T+2.29*K);
    }
}

struct V
{
    double x,y;
    V operator+(V b) const {return {x+b.x,y+b.y};}
    V operator-(V b) const {return {x-b.x,y-b.y};}
    V operator*(double t) const {return {x*t,y*t};}
    double dot(V b) const {return x*b.x+y*b.y;}
    double cross(V b) const {return x*b.y-y*b.x;}
    double length() const {return std::sqrt(dot(*this));}
    V unit() const {return *this*(1./length());}
    V right() const {return {-y,x};}
};

struct Segment
{
    V a,b;
    double to(V p) const
    {
        const V d=b-a;
        return ((p-a)-d*std::clamp(d.dot(p-a)/d.dot(d),0.,1.)).length();
    }
    double to(const Segment& s) const
    {
        const V d=b-a,e=s.b-s.a;
        if (d.cross(s.a-a)*d.cross(s.b-a)<0. && e.cross(a-s.a)*e.cross(b-s.a)<0.) return 0.;
        return std::min({to(s.a),to(s.b),s.to(a),s.to(b)});
    }
};

int main()
{
    std::ifstream csv("Content/DrivData/tryvann.csv");
    V p{};
    char comma;
    double z;
    std::vector<V> path,lane,inner,outer;
    while (csv>>p.x>>comma>>p.y>>comma>>z) path.push_back(p);
    if (path.size()!=2796) throw std::runtime_error("run from game folder with Tryvann route");
    constexpr int last=2795;
    for (int i=0;i<=last;++i)
    {
        const V right=(path[std::min(i+1,last)]-path[std::max(i-1,0)]).unit().right();
        lane.push_back(path[i]+right*1.52);
        inner.push_back(path[i]+right*.058); // allow for yellow paint even in unmarked gaps
        outer.push_back(path[i]+right*3.09);
    }
    const auto at=[&](double s)
    {
        const int i=std::clamp(int(std::floor(.5*s)),0,last-1);
        return lane[i]+(lane[i+1]-lane[i])*(.5*s-i);
    };
    const auto trace=[&](double s){return DrivPath::Smooth(at,s);};
    for (bool old:{true,false})
    {
        const auto gap=old ? Before::Gap : DrivFormation::Gap;
        const auto offset=old ? Before::Offset : DrivFormation::Offset;
        double corr=0.,maxSide=0.,maxSurge=0.;
        for (int k=1;k<11;k+=2)
        {
            double x=0.,y=0.,xx=0.,yy=0.,xy=0.;
            constexpr int samples=18000;
            for (int i=0;i<samples;++i)
            {
                const double t=i*.05,a=offset(k,t),b=offset(k+1,t);
                x+=a; y+=b; xx+=a*a; yy+=b*b; xy+=a*b;
                for (int j=k;j<=k+1;++j)
                {
                    maxSide=std::max(maxSide,std::abs(offset(j,t+.05)-offset(j,t))*20.);
                    maxSurge=std::max(maxSurge,std::abs(gap(j,t+.05)-gap(j,t))*20.);
                }
            }
            corr+=std::abs(xy-x*y/samples)/std::sqrt((xx-x*x/samples)*(yy-y*y/samples))/5.;
        }

        // World XY capsule proxies 1.84 x .68 m, not animated mesh collisions.
        // Use the pack tangent for every capsule, including the hero.
        // Sweep the course at different station rates and elapsed times.
        constexpr double radius=.34,half=.58;
        double clearance=100.,edge=100.,bendClear=100.;
        int frames=0,bends=0;
        for (double rate:{2.,3.8,5.5,7.2})
        for (int i=0;i<=27950;++i)
        {
            const double base=.2*i,t=base/rate;
            if (gap(0,t)!=0. || offset(0,t)!=0.) throw std::runtime_error("hero moved");
            ++frames;
            std::array<Segment,11> bikes{};
            std::array<bool,11> visible{};
            for (int k=0;k<=10;++k)
            {
                const double s=base+gap(k,t);
                // Same visibility window on both sides of the comparison.
                // check_finish.cpp covers the continuation onto the access road.
                visible[k]=!k || s<5586.;
                if (!visible[k]) continue;
                const V d=(trace(s+1.25)-trace(s-1.25)).unit();
                const V centre=trace(s)+d.right()*offset(k,t);
                bikes[k]={centre-d*half,centre+d*half};
                const int row=int(std::floor(.5*s));
                for (int r=std::max(0,row-1);r<=std::min(last-1,row+1);++r)
                {
                    edge=std::min(edge,bikes[k].to(Segment{inner[r],inner[r+1]})-radius);
                    edge=std::min(edge,bikes[k].to(Segment{outer[r],outer[r+1]})-radius);
                }
                const V a=at(s)-at(s-5.),b=at(s+5.)-at(s);
                const bool tight=std::abs(2.*a.cross(b)/(a.length()*b.length()*(a+b).length()))>.045;
                if (tight) ++bends;
                for (int j=0;j<k;++j)
                {
                    if (!visible[j]) continue;
                    const double margin=bikes[k].to(bikes[j])-2.*radius;
                    clearance=std::min(clearance,margin);
                    if (tight) bendClear=std::min(bendClear,margin);
                }
            }
        }
        std::cout<<(old?"Before":"After")<<" frames="<<frames<<" tight rider samples="<<bends
                 <<" min bike clearance="<<clearance<<" m, tight="<<bendClear<<" m, paint="<<edge
                 <<" m, mean absolute pair correlation="<<corr<<", peak lateral="<<maxSide
                 <<" m/s, peak longitudinal drift="<<maxSurge<<" m/s\n";
        if (!old && !(bends>100 && clearance>.25 && bendClear>.25 && edge>.08 &&
                      corr<.1 && maxSide<.07 && maxSurge<.12))
            throw std::runtime_error("formation outside limits");
    }
}
