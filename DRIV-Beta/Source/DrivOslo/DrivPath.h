#pragma once
#include <cmath>

// Cubic Hermite interpolation with centred slopes at 2 m road knots.
// Camera and visuals use the same continuously varying tangent, even on
// the boundary between two knots. Physics still uses the surveyed segments.
namespace DrivPath
{
template<class Read>
inline auto Smooth(const Read& Point, double Station)
{
    const double S=2.*std::floor(.5*Station);
    const double U=.5*(Station-S), V=1.-U;
    const auto A=Point(S-2.), B=Point(S), C=Point(S+2.), D=Point(S+4.);
    const auto M=(C-A)*.5, N=(D-B)*.5;
    return B+(C-B)*(U*U*(3.-2.*U))+M*(U*V*V)-N*(U*U*V);
}
}
