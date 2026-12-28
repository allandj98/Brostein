#include "../Source/DrivOslo/DrivCountdown.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main()
{
    constexpr int Expected[]={5000,4000,3000,2000,1000,800,600,400,200};
    static_assert(FDrivCountdown::Count==sizeof(Expected)/sizeof(*Expected));
    // FDrivRoadFrame::RoadEdge is in metres. Keep this test independent of UE.
    constexpr double RoadEdge=3.35;
    double Previous=FDrivSegment::StartGate;
    for (int I=0; I<FDrivCountdown::Count; ++I)
    {
        const auto& M=FDrivCountdown::Markers[I];
        assert(M.Remaining==Expected[I]);
        assert(Previous<M.Station && M.Station<FDrivSegment::FinishGate);
        assert(std::isfinite(M.Side) && std::abs(M.Side)>RoadEdge);
        // GPS distance and station on the rendered centreline differ.
        assert(std::abs(FDrivSegment::Remaining(M.Station)-M.Remaining)<1.e-6);
        Previous=M.Station;

        const double Initial=FDrivCountdown::Sway(I,M.Station-5.,0.);
        bool Moving=false;
        for (int Frame=0; Frame<=180; ++Frame)
        {
            const double Time=Frame/60.;
            for (double Offset : {-110.,-60.,-25.,-5.,0.,5.,25.,60.,110.})
            {
                const double Angle=FDrivCountdown::Sway(I,M.Station+Offset,Time);
                assert(std::isfinite(Angle) && std::abs(Angle)<=6.);
                if (std::abs(Offset)>100.) assert(std::abs(Angle)<1.e-8);
                if (Offset==-5. && std::abs(Angle-Initial)>1.e-6) Moving=true;
            }
        }
        assert(Moving);
    }
    std::cout<<"Tryvann countdown: 9 signs, segment distances, roadside offsets and sway passed\n";
}
