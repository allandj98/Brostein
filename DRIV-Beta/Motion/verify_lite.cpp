// Run from the project root with C++17. No Unreal headers required.
// c++ -O2 -std=c++17 Motion/verify_lite.cpp -o verify_lite && ./verify_lite
#include "../Source/DrivOslo/DrivMotion.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>

using Point = FDrivMotion::FPoint;
struct Center { double X=0., Y=0., Z=0.; };

int main()
{
    std::ifstream File("Content/DrivData/peloton.drv",std::ios::binary|std::ios::ate);
    assert(File.good());
    std::vector<std::uint8_t> Bytes(File.tellg());
    File.seekg(0);
    File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size());
    FDrivMotion Clip;
    if (!File.good() || !Clip.Open(Bytes.data(),Bytes.size())) return 1;
    assert(Clip.Frames==24 && Clip.Verts==6164 && Clip.Indices==31092);
    assert(Clip.Rear==700 && Clip.Front==1400 && Clip.Shirt==5954 && Clip.Split==30000);
    unsigned Accents=0;
    for (unsigned I=Clip.Shirt;I<Clip.Verts;++I)
    {
        const auto* C=Clip.RGB+3*I;
        if (C[0]>125 && C[0]>2*C[1] && C[1]<120 && C[2]<92) ++Accents;
    }
    assert(Accents>30 && Accents<Clip.Verts-Clip.Shirt);

    std::vector<Point> Pose(Clip.Verts);
    auto Mean=[&](unsigned Start,unsigned Count)
    {
        Center Sum;
        for (unsigned I=Start;I<Start+Count;++I)
        {
            const auto& V=Pose[Clip.Index(I)];
            Sum.X+=V.X; Sum.Y+=V.Y; Sum.Z+=V.Z;
        }
        return Center{Sum.X/Count,Sum.Y/Count,Sum.Z/Count};
    };
    constexpr double Tau=6.283185307179586;
    double MaxDrift=0., MaxWheelGap=0., ShoeClearance=1.e6;
    for (int Mode=0;Mode<5;++Mode)
    {
        for (int J=0;J<96;++J)
        {
            const double Phase=J/96.;
            Clip.Evaluate(Phase,8.5*Phase,.25f*Mode,float(.12*std::sin(Tau*Phase)),
                [&](unsigned I,const Point& V)
                {
                    const double Len2=V.NX*V.NX+V.NY*V.NY+V.NZ*V.NZ;
                    assert(std::isfinite(V.X+V.Y+V.Z) && std::abs(Len2-1.)<1.e-5);
                    Pose[I]=V;
                });
            for (unsigned S=0;S<2;++S)
            {
                const unsigned Start=S?Clip.Rear:0, End=S?Clip.Front:Clip.Rear;
                double Contact=1.e6;
                for (unsigned I=Start;I<End;++I) Contact=std::min(Contact,double(Pose[I].Z));
                MaxWheelGap=std::max(MaxWheelGap,std::abs(Contact));
                // Low-detail crank pin and cleat are centered on the same XZ axis.
                const auto Pin=Mean(13632+S*318,42);
                const auto Shoe=Mean(21798+S*1152,144);
                MaxDrift=std::max(MaxDrift,std::hypot(Shoe.X-Pin.X,Shoe.Z-Pin.Z));
                const double Sign=S?1.:-1.;
                assert(std::abs(Shoe.Y-11.3*Sign)<.01);
                assert(std::abs(Shoe.X+10.5-Sign*17.3*std::sin(Tau*Phase))<.02);
                assert(std::abs(Shoe.Z-27.2-Sign*17.3*std::cos(Tau*Phase))<.02);
            }
            for (unsigned I=21798;I<24102;++I)
                ShoeClearance=std::min(ShoeClearance,double(Pose[Clip.Index(I)].Z));
        }
    }
    std::cout<<"480 poses, max pedal drift "<<10.*MaxDrift<<" mm, max wheel gap "
             <<10.*MaxWheelGap<<" mm, min shoe clearance "<<10.*ShoeClearance<<" mm\n";
    assert(MaxDrift<.012 && MaxWheelGap<.14 && ShoeClearance>7.);
}
