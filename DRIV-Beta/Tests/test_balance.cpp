#include "../Source/DrivOslo/DrivBalance.h"
#include "../Source/DrivOslo/DrivMotion.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

constexpr double Pi=3.141592653589793;
using DrivBalance::SwayDegrees;
using DrivBalance::RollDegrees;
using DrivBalance::PoseBlend;

// Check actual mesh cross-sections in the banked rider's local frame.
// The two DRV2 resolutions have different ring strides and topology.
void check(const std::string& name, unsigned hip, unsigned shoulder, unsigned sectors)
{
    std::ifstream f("Content/DrivData/"+name+".drv",std::ios::binary|std::ios::ate);
    assert(f.good());
    std::vector<std::uint8_t> bytes(f.tellg());
    f.seekg(0);
    f.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
    FDrivMotion m;
    assert(f.good() && m.Open(bytes.data(),bytes.size()));
    const bool hero=name=="rider";
    assert(m.Indices==(hero ? 122874u : 31092u));
    std::vector<FDrivMotion::FPoint> p(m.Verts);
    auto offset=[&](unsigned section,double roll){
        double sum=0.;
        for (unsigned j=0;j<sectors;++j)
        {
            const auto& v=p[m.Index(section+6*j)];
            sum+=v.Y*std::cos(roll)+v.Z*std::sin(roll);
        }
        return sum/sectors;
    };

    const unsigned shoeStart=hero ? 86898 : 21798,shoeEnd=hero ? 93378 : 24102;
    double previousPress=0.,oldHip=0.,newHip=0.,oldPress=0.,minHeight=100.,extreme=100.,bound=100.;
    for (int r=0;r<=4;++r)
    {
        const double rise=r*.25;
        double press=0.;
        for (int k=0;k<128;++k)
        {
            const double cycle=k/128., angle=2.*Pi*cycle;
            const double roll=SwayDegrees(cycle,rise,1.)*Pi/180.;
            const double before=-(1.+3.47*rise)*std::sin(angle-.28)*Pi/180.;
            m.Evaluate(cycle,cycle*4.,float(PoseBlend(rise)),.14f,
                       [&](unsigned i,const auto& v){p[i]=v;});
            const double hips=std::abs(offset(hip,roll));
            assert(hips<.55+.9*rise);
            if (r==4)
            {
                oldHip=std::max(oldHip,std::abs(offset(hip,before)));
                newHip=std::max(newHip,hips);
            }
            // At horizontal crank on either downstroke, the upper body
            // loads the working side. The signal must grow as we stand.
            if (k==32 || k==96)
            {
                const double side=k==32 ? 1. : -1.;
                const double lateral=side*offset(shoulder,roll);
                assert(lateral>.9 && lateral<3.);
                press+=.5*lateral;
                if (r==4) oldPress+=.5*side*offset(shoulder,before);
            }
            // Both shoes on the local tangent plane. For any |roll|<=25
            // and positive Z, Z cos(25) - |Y| sin(25) is a lower bound.
            // Check this bound as well as both extreme bank inputs.
            for (unsigned j=shoeStart;j<shoeEnd;++j)
            {
                const auto& v=p[m.Index(j)];
                assert(v.Z>0.);
                bound=std::min(bound,v.Z*std::cos(25.*Pi/180.)-std::abs(v.Y)*std::sin(25.*Pi/180.));
            }
            for (double bank : {-30.,30.})
                for (double load : {0.,.25,.5,.75,1.})
                {
                    const double a=RollDegrees(bank,cycle,rise,load)*Pi/180.;
                    const double c=std::cos(a),s=std::sin(a);
                    const double b=bank*Pi/180.+load*before;
                    const double cb=std::cos(b),sb=std::sin(b);
                    for (unsigned j=shoeStart;j<shoeEnd;++j)
                    {
                        const auto& v=p[m.Index(j)];
                        minHeight=std::min(minHeight,c*v.Z-s*v.Y);
                        extreme=std::min(extreme,cb*v.Z-sb*v.Y);
                    }
                }
        }
        assert(press>previousPress+.1);
        previousPress=press;
    }
    assert(newHip<oldHip*.5 && previousPress>2.5);
    std::cout<<name<<" standing hip peak cm "<<oldHip<<" -> "<<newHip
             <<", shoulder at horizontal crank cm "<<oldPress<<" -> "<<previousPress<<'\n';
    std::cout<<"min shoe height cm at +/-30 deg bank input "<<extreme<<" -> "<<minHeight
             <<", bound for all roll angles "<<bound<<'\n';
    assert(minHeight>=bound-1.e-10 && bound>.8);
}

int main()
{
    for (double rise : {0.,.25,.5,.75,1.})
        for (int k=0;k<=128;++k)
        {
            const double phase=k/128.,roll=SwayDegrees(phase,rise,1.);
            assert(std::abs(roll)<3.67);
            assert(std::abs(roll+SwayDegrees(phase+.5,rise,1.))<1.e-12);
            assert(std::abs(roll-SwayDegrees(phase-1.,rise,1.))<1.e-12);
            assert(SwayDegrees(phase,rise,0.)==0.);
            assert(SwayDegrees(phase,rise,.5)==roll*.5);
            double previous=-25.;
            for (int kBank=-900;kBank<=900;++kBank)
            {
                const double bank=.1*kBank,total=bank+roll;
                const double limited=RollDegrees(bank,phase,rise,1.);
                assert(limited>=previous && limited<=25.);
                if (std::abs(total)<=22.) assert(limited==total);
                previous=limited;
            }
        }
    for (double join : {-22.,22.})
        for (double h : {-1.e-4,1.e-4})
            assert(std::abs((RollDegrees(join+h,.3,1.,0.)-join)/h-1.)<1.e-8);
    for (double end : {0.,1.})
        assert(std::abs(SwayDegrees(.25,end,1.)-SwayDegrees(.25,end+(end ? -1. : 1.)*1.e-5,1.))<1.e-9);
    check("rider",94914,121338,32);
    check("peloton",24438,30672,14);
}
