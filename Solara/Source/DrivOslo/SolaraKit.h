#pragma once
#include "SolaraMesh.h"

namespace SolaraKit
{
inline FColor Tint(FColor Base,double Intensity)
{
    auto V=[&](uint8 Channel){return uint8(FMath::Clamp(Intensity*Channel,0.,255.));};
    return FColor(V(Base.R),V(Base.G),V(Base.B));
}

// DRV1 uses a constant triangle order in all 32 frames. Classify once on
// the rest pose, never by the moving limb's height in an animated frame.
inline void Dress(TArray<FColor>& Colours,const TArray<FVector>& Frame,int32 Kit,int32 Helmet,int32 BikePaint,int32 Complexion)
{
    if(Colours.Num()!=59064 || Frame.Num()!=59064) return;
    const FColor Black(17,20,29),White(242,243,237),Red(238,16,45),Yellow(255,206,15),Blue(21,60,182),Navy(12,31,76);
    const FColor Tops[]={White,Black,FColor(233,68,41),FColor(14,148,145),FColor(33,74,177),FColor(220,184,125)};
    const FColor Ends[]={Black,White,FColor(255,221,182),Navy,Yellow,FColor(85,53,46)};
    const FColor Shell[]={White,FColor(37,41,50),FColor(42,76,188),FColor(242,74,35)};
    const FColor Skin[]={FColor(223,154,116),FColor(250,201,169),FColor(189,115,80),FColor(141,82,57),FColor(94,56,44)};
    for(int32 I=0;I<Colours.Num();++I)
    {
        FColor& C=Colours[I];
        const FVector& P=Frame[I];
        if(I<14304)
        {
            if(C.R==189 && C.G==142 && BikePaint==0) C=FColor(53,49,47);
            else if(C.R==254) C=BikePaint==0 ? Yellow:White;
            continue;
        }
        if(I<24114)
        {
            if(BikePaint==2) continue;
            const bool Team=BikePaint==0;
            if(I<14604) C=Team && P.Z>74.?Red:Black;
            else if(I<15024) C=Team ? (P.X>26.?Blue:Navy):Black;
            else if(I<15132) C=Team ? (P.X<0.?Navy:Blue):Black;
            else if(I<15240) C=Team ? Blue:Black;
            else if(I<16440 && C.R==254) C=Team && P.X<0.?Red:Black;
            else if((I>=16524 && I<16644)||(I>=17856 && I<17976))
                C=Team && P.Z>54. ? (P.Z>62.?Red:Yellow):Black;
            else if((I>=16644 && I<16788)||(I>=17976 && I<18120))
                C=Team ? (P.Z>58.?Blue:P.Z>46.?FColor(4,149,233):Black):Black;
            else if(I>=20346 && I<20982) C=Team ? (P.X>7.?Red:FColor(12,51,129)):FColor(63,70,85);
            else if(I>=22710 && I<22908) C=P.Z>27.?FColor(148,157,167):Black;
            else if(I>=23106 && I<23682) C=FColor(46,49,54);
            else if((I>=23946 && I<23994)||(I>=24030 && I<24078)) C=FColor(38,39,43);
            continue;
        }
        const int32 J=I>=47916 ? I-11148 : I;
        if(I>=25422 && I<28110) C=Tint(Tops[Kit],.12+.89*C.R/254.);
        else if(I>=28434 && I<30462 && C.R>C.G*1.32) C=Tint(Tops[Kit],.16+.82*C.R/254.);
        else if(I>=30462 && I<30900) C=Ends[Kit];
        else if(I>=33780 && I<36768)
        {
            if(C.R>128 && C.G>105) C=Tint(Shell[Helmet],.20+.80*C.R/253.);
            else if(C.R>180 && C.G<110) C=Ends[Kit];
        }
        else if(J>=36768 && J<37956) C=Tint(Tops[Kit],.16+.84*C.R/254.);
        else if(J>=37956 && J<38280) C=Tint(Ends[Kit],.18+.82*C.R/254.);
        else if((I>=31044 && I<33780) || (J>=38280 && J<39684) ||
                (J>=40530 && J<40854) || (J>=42294 && J<44592))
        {
            if(C.R>C.G*1.16 && C.R>60) C=Tint(Skin[Complexion],C.R/219.);
        }
        else if(J>=47268 && J<47376) C=Ends[Kit];
    }
}

inline void Details(FSolaraMesh& M,int32 BikePaint)
{
    if(BikePaint!=0) return;
    const FColor Blue(15,55,164),Cyan(8,150,222),Navy(12,28,67),Ink(19,21,28),Red(227,15,47),Gold(254,205,15),Decal(246,244,233);
    const FVector Z=FVector::UpVector,Y=FVector::RightVector;
    const FVector Tail(-.246,0.,.777),Head(.348,0.,.805);
    auto Bar=[&](double A,double B,FColor C)
    {
        M.Tube(Tail+(Head-Tail)*A,Tail+(Head-Tail)*B,.023,.023,C,12);
    };
    Bar(0.,.15,Red); Bar(.15,.52,Ink); Bar(.52,.84,Gold); Bar(.84,1.,Blue);
    M.Tube(FVector(-.253,0.,.778),FVector(-.318,0.,.97),.021,.016,Red,12);
    M.Tube(FVector(-.252,0.,.775),FVector(-.184,0.,.692),.021,.012,Red,10);
    // Aerodynamic blade graphics and drive-side lettering are independent
    // geometry so highlights and paint remain legible in profile.
    for(double Side:{-1.,1.})
    {
        auto Point=[&](double X,double H,double W){return FVector(X,Side*W,H);};
        auto Band=[&](FVector A,FVector B,double W,FColor C)
        {
            const FVector D=FVector::CrossProduct((B-A).GetSafeNormal(),Y)*W;
            M.Quad(A-D,B-D,B+D,A+D,C);
        };
        const FVector Mid=Point(.446,.562,.059);
        Band(Point(.405,.654,.046),Mid,.018,Blue);
        Band(Mid,Point(.473,.46,.066),.018,Cyan);
        Band(Point(.461,.566,.060),Point(.49,.461,.067),.004,Red);
        Band(Point(-.499,.369,.076),Point(-.353,.53,.056),.008,Gold);
        Band(Point(-.353,.53,.056),Point(-.232,.679,.035),.008,Red);
        const FVector O=Point(-.07,.302,.033);
        const FVector D=FVector(.78,0.,.626).GetSafeNormal();
        const FVector U=FVector(-D.Z,0.,D.X);
        M.Quad(O-U*.032,O+D*.576-U*.036,O+D*.576+U*.036,O+U*.032,Navy);
        M.Quad(O+D*.467-U*.035+Y*Side*.001,O+D*.58-U*.035+Y*Side*.001,
               O+D*.58+U*.035+Y*Side*.001,O+D*.485+U*.035+Y*Side*.001,Blue);
        auto Stroke=[&](double X,double H,double X2,double H2,double Width)
        {
            auto V=[&](double A,double B){return O+Y*(.002*Side)+D*(.067+.085*(Side>0.?A:4.0-A)+B*.010)+U*((B-.5)*.051);};
            Band(V(X,H),V(X2,H2),Width,Decal);
        };
        Stroke(.0,.9,.93,.9,.006); Stroke(.48,.9,.48,.0,.009);
        Stroke(1.13,.0,1.13,1.,.009); Stroke(1.11,.89,1.81,.89,.006);
        Stroke(1.82,.88,1.82,.53,.008); Stroke(1.12,.49,1.83,.49,.006); Stroke(1.51,.52,1.86,.0,.008);
        Stroke(2.13,.0,2.13,1.,.009); for(double H:{.1,.5,.9}) Stroke(2.12,H,2.90,H,.0056);
        Stroke(3.15,0.,3.15,1.,.009); Stroke(3.16,.43,3.90,.96,.0075); Stroke(3.40,.56,3.93,.0,.008);
    }
    // Twin team bottles, black cages, soft caps and contrasting valves.
    const FVector O(-.154,0.,.372),D=FVector(-.29,0.,.96).GetSafeNormal();
    M.Tube(O,O+D*.162,.032,.036,Blue,14);
    M.Tube(O+D*.162,O+D*.182,.036,.027,Navy,14);
    M.Tube(O+D*.182,O+D*.198,.028,.027,Red,14);
    M.Tube(O+D*.198,O+D*.211,.009,.008,Gold,10);
    M.Tube(O+D*.037,O+D*.057,.036,.036,Ink,14);
    for(double Side:{-1.,1.})
    {
        M.Tube(O+D*.104+Y*Side*.035,O+D*.104+Y*Side*.036,.019,.019,Gold,12);
        M.Tube(FVector(.012,.036*Side,.461),FVector(.012,.038*Side,.461),.018,.018,Gold,12);
    }
    // RED AXS chainring perimeter, machined teeth and battery housing.
    const FVector Hub(-.092,.062,.28);
    const FColor Steel(161,169,178);
    auto Rad=[](double A){return FVector(FMath::Cos(A),0.,FMath::Sin(A));};
    for(int32 I=0;I<54;++I)
    {
        const FVector V=Rad(I*2.*UE_PI/54.),W=Rad((I+1)*2.*UE_PI/54.);
        M.Quad(Hub+V*.081,Hub+V*.09,Hub+W*.09,Hub+W*.081,Steel);
        M.Tri(Hub+V*.09,Hub+(V+W)*.047,Hub+W*.09,Steel);
    }
    M.Box(FVector(-.535,.066,.301),FVector(.032,.017,.023),Ink);
    M.Box(FVector(-.53,.085,.302),FVector(.021,.002,.004),Decal);
}
}

