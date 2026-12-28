#pragma once

#include "CoreMinimal.h"
#include <cmath>

// Both scenery batches use the same split, weathered gneiss. The lower ring
// is below the soil. Strata and lichen follow the orientation of the stone.
// Alpha=8 selects a fine projection of T_DrivHeath in the terrain material.
template<class TBatch>
static void DrivStone(TBatch& Mesh,const FVector& Base,double Radius,double Height,
                      double Angle,int32 Sides,FColor Stone)
{
    const FVector X(std::cos(Angle),std::sin(Angle),0.);
    const FVector Y(-X.Y,X.X,0.);
    const FVector Z=FVector::UpVector;
    const double Seed=Base.X*.013+Base.Y*.0069;
    const double Depth=.705+.144*std::sin(Seed);
    const double H=FMath::Min(Height,Radius*.78);
    constexpr double Pi=3.141592653589793;
    constexpr int32 Rings=6;
    const auto Byte=[](double V){return static_cast<uint8>(FMath::Clamp(V+.5,0.,255.));};
    const auto Tint=[&](double Gain,double Moss)
    {
        return FColor(Byte(Gain*(Stone.R+(88.-Stone.R)*Moss)),
                      Byte(Gain*(Stone.G+(119.-Stone.G)*Moss)),
                      Byte(Gain*(Stone.B+(57.-Stone.B)*Moss)),8);
    };
    // Stratified side faces meet a broad tilted cap along a narrow bevel.
    // Polar intersection with a superellipse preserves the footprint while
    // adding flat cleaved faces instead of cylindrical or spherical slopes.
    constexpr double Silhouette[Rings]={.91,.99,.91,.88,.78,.50};
    constexpr double Step[Rings]={-.65,-.07,.27,.58,.71,.79};
    constexpr double Wall[Rings]={-.37,.01,.21,.28,.83,.97};
    constexpr double Shade[Rings]={.42,.65,.90,.76,1.09,1.02};
    const double Strike=.096+.078*std::sin(Seed);
    const double Dip=.095*std::sin(Seed*1.87);
    const FVector Cap=(Z-X*(Strike*H/Radius)-Y*(Dip*H/(Radius*Depth))).GetSafeNormal();
    const int32 Start=Mesh.Vertex(Base+Z*(H*.815)+X*(Radius*.067),Cap,Tint(1.05,.36));
    for (int32 Row=0;Row<Rings;++Row)
    {
        const double S=Step[Row];
        for (int32 J=0;J<Sides;++J)
        {
            const double T=(2.*Pi*J)/Sides+.077*std::sin(Seed+S*1.64);
            const double DX=std::cos(T), DY=std::sin(T);
            const double Shear=1./std::sqrt(std::sqrt(DX*DX*DX*DX+DY*DY*DY*DY));
            const double Break=std::sin(Seed+3.*T+.38*S)+.56*std::cos(5.*T-1.13*S+Seed);
            const double Width=Radius*Silhouette[Row]*Shear*(.829+.064*Break);
            const double V=Width/Radius;
            const double Bias=V*(Strike*DX+Dip*DY+.036*std::sin(Seed+T*4.+S));
            const double Elevation=S+Bias;
            const FVector P=Base+X*(DX*Width+Radius*.079*S)+Y*(DY*Width*Depth)+Z*(H*Elevation);
            const FVector Flank=(X*(DX*DX*DX+.055*Break)+Y*(DY*DY*DY/Depth)).GetSafeNormal();
            const double Blend=Wall[Row];
            const FVector N=(Flank*(1.-std::abs(Blend))+Cap*Blend).GetSafeNormal();
            const double Seam=std::cos(Seed+37.*Elevation+3.1*DX+1.4*DY);
            const double Lichen=FMath::Clamp(1.63*Elevation-.82+.41*std::sin(3.*T+Seed),0.,.74);
            Mesh.Vertex(P,N,Tint(Shade[Row]+.063*Seam+.049*Break,Lichen));
        }
    }
    for (int32 Row=0; Row<Rings; ++Row)
    {
        const int32 This=Start+1+Row*Sides;
        for (int32 J=0; J<Sides; ++J)
        {
            const int32 A=This+J,B=This+(J+1)%Sides;
            if (Row==Rings-1) Mesh.Face(A,B,Start);
            else
            {
                Mesh.Face(A,B,B+Sides);
                Mesh.Face(A,B+Sides,A+Sides);
            }
        }
    }
}

static FVector2D DrivLandscapeUV(const FVector& P,FColor C)
{
    const double Scale=C.A==8?63.:512.;
    return FVector2D((P.X+P.Z*.41)/Scale,(P.Y+P.Z*.68)/Scale);
}
