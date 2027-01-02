#pragma once
#include "CoreMinimal.h"

// One road-space surface for paved routes. Each world retains its own
// geometry, normals, markings and non-asphalt materials.
namespace DrivAsphalt {
struct Surface { FColor Colour; FVector2D UV; double Param; };
inline Surface Sample(double Station,double D,double Width,double TileBase,bool Red=false,bool Kerb=false)
{
    const double A=std::abs(D);
    const double Warm=.49+.29*std::sin(.164*Station+D*.64)+.22*std::cos(.054*Station-D*.92);
    const double Patch=.5+.30*std::sin(.073*Station+D*.38)+.20*std::cos(.019*Station-D*.16);
    const double Drift=.085*std::sin(.171*Station+D)+.055*std::cos(.056*Station);
    const double Gap=Red?std::abs(D-1.52-Drift):std::abs(std::abs(A-.493*Width-Drift)-.75);
    const double Wear=(1.-FMath::SmoothStep(0.,.48,Gap))*(.65+.35*Warm);
    const double Edge=FMath::SmoothStep(-.53,.33,A-Width+.10*std::sin(.73*Station+D));
    const double Overlay=FMath::SmoothStep(.70,.81,std::sin(.034*Station+.09*D)+.26*std::cos(.129*Station-.25*D));
    const double Tone=(1.+.024*std::sin(.86*Station+4.39*D))*(1.-.151*Wear);
    const double Blend=FMath::Clamp(.52*Patch+.31*Warm-.28*Overlay,0.,1.);
    const double Dust=(Kerb?.29:.88)*Edge;
    auto Channel=[&](double Lo,double Hi,double Grit){
        return uint8(FMath::Clamp(Tone*FMath::Lerp(FMath::Lerp(Lo,Hi,Blend),Grit,Dust),0.,255.));
    };
    const FColor Colour=Red ? FColor(Channel(131.,197.,142.),Channel(48.,93.,119.),Channel(40.,74.,93.)) :
                            FColor(Channel(47.,103.,147.),Channel(53.,103.,132.),Channel(65.,104.,106.));
    // Both sides of a chunk seam get the same displacement before UV wrapping.
    const double LongWave=.127*std::sin(Station*.167+D*.33)+.052*std::cos(Station*.037);
    return {Colour,FVector2D(Station/5.12-TileBase+LongWave,D/5.12+.14*std::cos(.1201*Station-.17*D)),
            -.017-.040*Patch+.142*Wear-.069*Edge};
}
}
