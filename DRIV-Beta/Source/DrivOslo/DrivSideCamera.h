#pragma once
#include "DrivCamera.h"

// Side tracking shot. Use a horizontal chord of the rider's lane instead
// of the axle pitch and a clock-driven orbit. The centre rides up and down
// with the terrain while pedal motion and bicycle lean remain in the shot.
namespace DrivSideCamera
{
    // Station in route metres. World distances in cm. Horizontal FOV in degrees.
    inline constexpr double Span=5., Across=351., Behind=116., Ahead=22.;
    inline constexpr double Height=109., Focus=81., Fov=57.;

    template<class Lane>
    inline auto Evaluate(const Lane& At,double Station,bool Returning)
    {
        const double D=Returning ? -Span : Span;
        const auto Centre=DrivPath::Smooth(At,Station);
        auto Axis=DrivPath::Smooth(At,Station+D)-DrivPath::Smooth(At,Station-D);
        Axis.Z=0.;
        const double Length=std::hypot(Axis.X,Axis.Y);
        if (Length>1.e-8) Axis=Axis*(1./Length);
        else Axis.X=1.;
        auto Left=Axis;
        Left.X=Axis.Y;
        Left.Y=-Axis.X;
        auto Rig=Centre+Left*Across-Axis*Behind;
        auto Aim=Centre+Axis*Ahead;
        Rig.Z+=Height;
        Aim.Z+=Focus;
        return DrivCamera::View<decltype(Rig)>{Rig,Aim,Fov};
    }
}
