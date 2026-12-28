#pragma once
#include <cmath>
#include "DrivPath.h"

// Moving views. Station and lane lookup keys are metres, vectors are in
// Unreal centimetres. LaneAt extrapolates both ends of the timing segment.
namespace DrivCamera
{
template<class Point>
struct View
{
    Point Rig,Aim;
    double Fov;
};

inline double Smooth(double Lo,double Hi,double S)
{
    if (S<=Lo) return 0.;
    if (S>=Hi) return 1.;
    const double T=(S-Lo)/(Hi-Lo);
    return T*T*(3.-2.*T);
}

template<class Lane>
inline auto Evaluate(const Lane& At,double Station,bool Returning,int Mode,bool Tryvann=true)
{
    const double Dir=Returning ? -1. : 1.;
    const bool Eyes=Mode==1, Wide=Mode==2;
    const double Approach=Smooth(5180.,5350.,Station)*(1.-Smooth(5620.,5840.,Station));
    const double Jump=Smooth(2420.,2590.,Station)*(1.-Smooth(2960.,3150.,Station));
    const double Open=(!Tryvann || Returning || Eyes || Wide) ? 0. : (Approach>.7*Jump ? Approach : .7*Jump);

    // Measure curvature symmetrically across 18 m. Shortening a chase arm
    // at the apex makes it surge and pitches the horizon. Keep the arm
    // steady and adjust horizontal framing instead.
    const auto Base=DrivPath::Smooth(At,Station);
    const auto Back=(Base-DrivPath::Smooth(At,Station-Dir*9.))*.01;
    const auto Ahead=(DrivPath::Smooth(At,Station+Dir*9.)-Base)*.01;
    const auto Length=[](const auto& V) { return std::sqrt(V.X*V.X+V.Y*V.Y); };
    const double Cross=2.*(Back.X*Ahead.Y-Back.Y*Ahead.X);
    // Half response at curvature 0.028/m, smooth through inflections.
    const double Scale=.028*Length(Back)*Length(Ahead)*Length(Back+Ahead);
    const double Arc=Scale>1.e-8 ? Cross*Cross/(Cross*Cross+Scale*Scale) : 0.;
    const double Gap=Eyes ? -.31 : (Wide ? 7. : 5.65+.78*Open);
    const double Look=Eyes ? 13.-4.*Arc : (Wide ? 4. : 2.75);
    auto Rig=DrivPath::Smooth(At,Station-Dir*Gap);
    auto Aim=DrivPath::Smooth(At,Station+Dir*Look);
    if (!Eyes)
    {
        const auto Centre=Base+(Base-Rig)*(Look/Gap);
        Aim.X+=.8*Arc*(Centre.X-Aim.X);
        Aim.Y+=.8*Arc*(Centre.Y-Aim.Y);
    }
    // Keep a stable view along the lane, with the cyclist occupying the
    // lower half and both tyres visible even when the gradient changes.
    Rig.Z+=Eyes ? 156. : (Wide ? 295. : 198.);
    Aim.Z+=Eyes ? 156.-4.6*Look : (Wide ? 124. : 116.+39.*Open);
    return View<decltype(Rig)>{Rig,Aim,Eyes ? 83. : (Wide ? 73. : 64.+11.*Open)};
}
}

