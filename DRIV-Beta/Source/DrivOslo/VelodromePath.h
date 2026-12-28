#pragma once

#include "CoreMinimal.h"
#include <cmath>

// The black measurement line is the simulation path. Distances below are
// metres along that line; as elsewhere in DRIV, positions are UE centimetres.
namespace Velodrome
{
    constexpr double LapLength=250.;
    constexpr double Quarter=LapLength*.25;
    constexpr double Datum=9000.;
    constexpr double StraightHalf=18.5;
    constexpr double Transition=16.;
    constexpr double HalfPi=1.57079632679489661923;
    constexpr double Radius=(Quarter-StraightHalf-.5*Transition)/HalfPi;

    inline double Wrap(double S)
    {
        return S-LapLength*std::floor(S/LapLength);
    }

    // Integrate a raised-cosine curvature ramp into the circular bend. The
    // heading, curvature and its first derivative all match at both joins.
    inline FVector Direction(double Q)
    {
        const double X=Q-StraightHalf;
        if(X<=0.)return FVector(1.,0.,0.);
        const double Angle=(X<Transition ?
            .5*(X-Transition*std::sin(2.*HalfPi*X/Transition)/(2.*HalfPi)) :
            X-.5*Transition)/Radius;
        return FVector(std::cos(Angle),-std::sin(Angle),0.);
    }

    struct FArc
    {
        static constexpr int32 Count=500;
        static constexpr double Step=Quarter/Count;
        FVector P[Count+1],T[Count+1];
        FArc()
        {
            P[0]=FVector(0.,0.,Datum);
            T[0]=Direction(0.);
            for(int32 I=1;I<=Count;++I)
            {
                T[I]=Direction(I*Step);
                P[I]=P[I-1]+(T[I-1]+Direction((I-.5)*Step)*4.+T[I])*(100.*Step/6.);
            }
            const double OriginY=P[Count].Y;
            for(auto& Point:P)Point.Y-=OriginY;
        }
        FVector Sample(double Q) const
        {
            const int32 I=FMath::Clamp(int32(Q/Step),0,Count-1);
            const double U=Q/Step-I,V=1.-U;
            return P[I]+(P[I+1]-P[I])*(U*U*(3.-2.*U))
                +(T[I]*V-T[I+1]*U)*(U*V*100.*Step);
        }
    };

    // Reflect a single quarter. A chase camera, either tyre and the rider
    // can straddle a lap boundary independently and see identical geometry.
    inline FVector At(double Station)
    {
        static const FArc Curve;
        const double S=Wrap(Station);
        const double H=FMath::Min(S,LapLength-S);
        FVector P=Curve.Sample(FMath::Min(H,2.*Quarter-H));
        if(H>Quarter)P.Y=-P.Y;
        if(S>2.*Quarter)P.X=-P.X;
        return P;
    }

    // Crossfall starts before the steering transition. Never feed banking
    // into the trainer as an uphill grade.
    inline double Bank(double Station)
    {
        const double S=Wrap(Station);
        const double H=FMath::Min(S,LapLength-S);
        const double Q=FMath::Min(H,2.*Quarter-H);
        const double U=FMath::Clamp((Q-8.)/35.,0.,1.);
        return 12.+31.*U*U*U*(10.+U*(6.*U-15.));
    }

    inline FVector Outside(double Station)
    {
        const FVector Along=At(Station+.04)-At(Station-.04);
        return FVector(-Along.Y,Along.X,0.).GetSafeNormal();
    }
}
