#pragma once
#include "CoreMinimal.h"
#include "Try50DTM.inl"

// Metres relative to the old end of Tryvannsveien. The service road and
// timing lanes keep their existing profile. Blend in the relief of the
// nursery slopes, the cafeteria bank and the far side of Tryvann's ridge.
inline double Try50SummitRelief(double X,double Y)
{
    if(X<104.)return 0.;
    const double East=FMath::SmoothStep(-3.,42.,Y)*FMath::SmoothStep(104.,166.,X);
    const double West=FMath::SmoothStep(71.,119.,-Y)*FMath::SmoothStep(282.,323.,X);
    if(East+West<1.e-6)return 0.;
    const double Source=Try50DTM(3624.1129+X,-285.1976+Y);
    if(Source< -9000.)return 0.;
    const double Crest=Try50DTM(3624.1129+X,-305.1976);
    if(Crest< -9000.)return 0.;
    const double Weight=East*(1.-FMath::SmoothStep(103.,141.,Y))+West*(1.-FMath::SmoothStep(166.,198.,-Y));
    return FMath::Clamp(Source-Crest,-15.,2.)*Weight;
}

inline double Try50SummitHeight(double X,double Y)
{
    const double Side=std::abs(Y+20.17);
    const double Grade=2.*FMath::SmoothStep(0.,93.,X)+10.3*FMath::SmoothStep(235.,372.,X);
    const double Ridge=Grade-.23+Try50SummitRelief(X,Y)-26.*FMath::SmoothStep(165.,286.,Side);
    if(X<447.8)return Ridge;
    const double H=Try50DTM(3624.1129+X,-285.1976+Y);
    if(H< -9000.)return Ridge;
    const double Blend=FMath::SmoothStep(447.8,472.,X);
    return Ridge+(H-378.1973-Ridge)*Blend;
}


// Interpolate the rendered cross-section for the three belt lifts and
// the lower platter wheels. A point in the middle of a 36 m spacing can
// differ materially from the original 10 m height sample.
inline double Try50AnchorHeight(double X,double Y)
{
    if(X<110. || X>442. || std::abs(Y)>149.)return Try50SummitHeight(X,Y);
    double Along=X;
    double Lateral=0.,AcrossX=0.,AcrossY=1.;
    for(int32 I=0;I<3;++I)
    {
        const double T=FMath::Clamp((Along-24.)/366.,0.,1.);
        const double DY=-19.3*(6.*T*(1.-T))/366.-.04355*std::exp(-Along/20.);
        const double East=-19.3*T*T*(3.-2.*T)-.871*(1.-std::exp(-Along/20.));
        AcrossY=1./std::sqrt(1.+DY*DY);
        AcrossX=-DY*AcrossY;
        Lateral=(Y-East)/AcrossY;
        Along=X-Lateral*AcrossX+.019;
    }
    const double A=std::abs(Lateral),Side=Lateral>0.?1.:-1.;
    double Previous=0.;
    for(double Current:{8.6,12.,17.,24.,36.,58.,94.,156.,292.})
    {
        if(Current>A)
        {
            auto At=[&](double D){
                const double Delta=D*Side-Lateral;
                return Try50SummitHeight(X+AcrossX*Delta,Y+AcrossY*Delta);
            };
            const double Lo=At(Previous);
            return Lo+(At(Current)-Lo)*(A-Previous)/(Current-Previous);
        }
        Previous=Current;
    }
    return Try50SummitHeight(X,Y);
}
