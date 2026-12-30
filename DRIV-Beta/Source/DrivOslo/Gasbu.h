#pragma once

#include "DrivDock.h"
#include "DrivSegment.h"

namespace DrivGasbu
{
    // Centreline stations in metres. Decision and Repeat are the same
    // position and heading in the roundabout, on separate legs of the ride.
    inline constexpr double Foot=8972., Gate=14812., Decision=22486., Repeat=8956., Turn=15720.;
    static_assert(Repeat<=Foot && Foot<Gate && Gate<Decision);
    inline constexpr bool CanChoose(double Station)
    {
        return Station>=Gate-350. && Station<Decision;
    }

    inline constexpr FDrivDock::FKeyArea Button(float W,float H)
    {
        return {W*.5f-182.f,FDrivDock::Top(H)-74.f,364.f,64.f};
    }

    // Integrate just the portion of each physics step inside the gates.
    // Stops on the climb count as elapsed time, pauses and photo mode do not.
    inline void TimeClimb(FDrivSegment& Clock,double From,double To,double Dt,double Watts)
    {
        if(From<=Foot && To>Foot){
            Clock=FDrivSegment{};
            Clock.bRunning=true;
        }
        if(!Clock.bRunning)return;
        const double Start=From<Foot?Foot:From, End=To>Gate?Gate:To;
        const double Counted=To>From?Dt*(End-Start)/(To-From):Dt;
        Clock.Elapsed+=Counted;
        Clock.Joules+=Counted*Watts;
        if(To>=Gate){
            Clock.bRunning=false;
            Clock.bFinished=true;
        }
    }
}
