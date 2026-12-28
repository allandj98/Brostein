#pragma once
#include "SolaraMesh.h"
#include "FtpHill.h"

namespace SolaraRoad
{
inline FVector RightAt(const TArray<FVector>& Path,int32 I)
{
    return FVector::CrossProduct(FVector::UpVector, Path[FMath::Min(I+1,Path.Num()-1)]-Path[FMath::Max(0,I-1)]).GetSafeNormal();
}

inline void Build(FSolaraMesh& M,int32 Route,const TArray<FVector>& Path,int32 Begin,int32 End,bool bGravel)
{
    const FVector Z=FVector::UpVector;
    const FColor Chalk(238,234,210),Ink(26,39,55),Amber(250,183,54);
    const FColor Identity=Route<=3?FColor(16,171,172):Route<=6?FColor(242,151,41):FColor(228,65,43);
    constexpr double X[]={-4.5,-4.12,-3.61,-3.35,-3.16,-3.04,-2.55,-2.03,-1.52,-1.09,-.64,-.06,.06,.64,1.09,1.52,2.03,2.55,3.04,3.16,3.35,3.61,4.12,4.5};
    auto Height=[](double W)
    {
        W=FMath::Abs(W);
        return W<=3.35 ? -.028*FMath::Square(W/3.35) : -.028-.067*(W-3.35)/1.15;
    };
    for(int32 I=Begin;I<End;++I)
    {
        const FVector P=Path[I]*.01,Q=Path[I+1]*.01;
        const FVector R=RightAt(Path,I),T=RightAt(Path,I+1);
        const FVector F=FVector::CrossProduct(R,Z);
        const double Yaw=FMath::Atan2(F.Y,F.X);
        auto A=[&](double W,double H=0.){return P+R*W+Z*(Height(W)+H);};
        auto B=[&](double W,double H=0.){return Q+T*W+Z*(Height(W)+H);};
        const int32 S=I*2-128,Left=(Path.Num()-1-I)*2-128;
        const int32 Range=(I/128+Route*7)%12;
        const int32 Tone=int32(1.3*FMath::Cos(I*.031)+1.2*FMath::Sin(I*.087));
        // Markings are part of the crowned surface to avoid depth fighting.
        for(int32 J=1;J<int32(UE_ARRAY_COUNT(X));++J)
        {
            const double L=X[J-1],U=X[J],W=FMath::Abs(.5*(L+U));
            const int32 V=Tone+int32(W*1.25)+(W>1.09 && W<2.03 ? -3:0);
            FColor C(82+V,86+V,94+V);
            if(W>3.35) C= W<3.61 ? FColor(135,130,124):W<4.12?FColor(167,156,137):FColor(193,176,140);
            if(W>3.04 && W<3.16) C=Chalk;
            if(W<.01 && (I%6<2 || (Route>=7 && FMath::Abs(FVector::DotProduct(F,T))>.016))) C=Chalk;
            if(P.Z>2190. && W>3.61) C=FColor(209,215,221);
            if(Route==FtpHill::Id)
            {
                if(W>3.35)
                {
                    const double Frost=FMath::SmoothStep(302.,385.,P.Z+12.*FMath::Sin(I*.18)+16.*(W-3.8));
                    C=FColor(uint8(C.R+(220.-C.R)*Frost),uint8(C.G+(231.-C.G)*Frost),uint8(C.B+(239.-C.B)*Frost));
                }
                if(W>3.04 && W<3.16 && S>=FtpHill::HillStart && S<FtpHill::Summit && (I%8)<3)
                    C=FColor(255,153,55);
            }
            if(bGravel && W<=3.35)
            {
                const int32 G=Tone+((I*41+J*17)%9)-(W>1.09 && W<2.03?15:0);
                C=FColor(171+G,144+G,110+G);
            }
            M.Quad(A(L),B(L),B(U),A(U),C);
        }
        if(Route==FtpHill::Id) continue;
        for(int32 Side:{-1,1})
        {
            const bool bOutside=Route>=7 && Side*R.Y>0.;
            const bool bStone=(Route<4 && Side==1 && Range%4!=0) || (Route>=7 && bOutside && Range%3==1);
            const bool bRail=bOutside && !bStone && Range%3!=2;
            const double K=Side*3.89;
            if(bStone)
            {
                const double H=Route<=3?.53:.62;
                const int32 Shade=(I*41)%21;
                const FColor C(171+Shade,153+Shade,129+Shade);
                const double E=Side*.205;
                M.Quad(A(K-E),B(K-E),B(K-E,H),A(K-E,H),C);
                M.Quad(B(K+E),A(K+E),A(K+E,H),B(K+E,H),C);
                M.Quad(A(K-.21,H),B(K-.21,H),B(K+.21,H),A(K+.21,H),FColor(215,201,178));
                M.Quad(A(K-E),A(K+E),A(K+E,H),A(K-E,H),C);
                M.Quad(B(K-E),B(K+E),B(K+E,H),B(K-E,H),C);
                for(int32 Row=0;Row<2;++Row)
                {
                    const double Level=.12+Row*.25;
                    M.Tube(A(K-E,Level+.121),B(K-E,Level+.121),.012,.012,FColor(120,107,94),4);
                    const double U=(Row?.63:.26)+.065*FMath::Sin(I*574.);
                    const FVector Seam=A(K-E,Level)*(1.-U)+B(K-E,Level)*U;
                    M.Tube(Seam-Z*.12,Seam+Z*.12,.009,.009,FColor(123,110,99),4);
                }
            }
            else if(bRail)
            {
                M.Tube(A(K,.55),B(K,.55),.082,.082,FColor(166,176,182));
                M.Tube(A(K,.70),B(K,.70),.055,.055,FColor(194,200,203));
                if(I%2==0) M.Box(A(K+.09*Side,.33),FVector(.055,.06,.40),FColor(87,97,106),Yaw);
            }
            else if(I%(Route>=7?12:25)==0 && S>10 && Left>10)
            {
                const double H=P.Z>1850.?1.36:.90;
                M.Box(A(K,H*.5),FVector(.055,.072,H*.5+.02),Chalk,Yaw);
                M.Box(A(K,H-.16),FVector(.057,.073,.105),Ink,Yaw);
                M.Box(A(K,H-.15)-F*.058,FVector(.008,.047,.038),Side>0?Amber:Chalk,Yaw);
                if(H>1.) M.Box(A(K,H-.51),FVector(.058,.074,.10),Identity,Yaw);
            }
        }
        // Directional chevrons are anchored to the outside of sweeping bends.
        const double Turn=FVector::DotProduct(F,T);
        if(Route>=4 && FMath::Abs(Turn)>.018 && (I%9)==0)
        {
            const double Side=Turn>0. ? 1. : -1.;
            const FVector C=A(4.18*Side,1.41);
            M.Tube(C-Z*1.47,C,.04,.041,Ink);
            M.Box(C,FVector(.045,.37,.32),Ink,Yaw);
            const FVector Face=C-F*.05;
            for(double Half:{-1.,1.})
            {
                const FVector Mid=Face-R*Side*.105;
                const FVector Tip=Face+R*Side*.15+Z*Half*.255;
                M.Quad(Mid-R*.112,Mid+R*.112,Tip+R*.112,Tip-R*.112,Chalk);
            }
        }
        if(Left==0 || (Left>0 && Left%10000==0))
        {
            const double H=Left==0?4.3:3.85;
            for(double Side:{-1.,1.})
            {
                const FVector Foot=A(Side*3.52);
                M.Tube(Foot,Foot+Z*H,.152,.122,Ink,10);
                M.Tube(Foot+Z*.44,Foot+Z*1.3,.157,.154,Identity,10);
                M.Tube(Foot+Z*(H-.8),P+R*(Side*2.65)+Z*H,.13,.13,Identity,10);
            }
            M.Box(P+Z*H,FVector(.21,3.78,.34),Identity,Yaw);
            for(int32 J=0;J<24;++J)
            {
                const double V=(J-11.5)*.28;
                const FColor C=J%2 ? Chalk : Ink;
                M.Box(P+Z*(H+.12)+R*V-F*.22,FVector(.016,.14,.13),C,Yaw);
                M.Box(P+Z*(H-.14)+R*V-F*.22,FVector(.016,.14,.13),J%2?Ink:Chalk,Yaw);
            }
        }
    }
}
}

