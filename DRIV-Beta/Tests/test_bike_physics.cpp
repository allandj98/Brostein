// Standalone C++20 test. No Unreal installation or trainer needed.
#include "../Source/DrivOslo/DrivBikePhysics.h"
#include <cassert>
#include <cstdio>

int main()
{
    constexpr auto Road=FDrivBikePhysics::For(0);
    constexpr auto Gravel=FDrivBikePhysics::For(1);
    constexpr auto TT=FDrivBikePhysics::For(2);
    static_assert(Road.Kg==8. && Gravel.Kg==8.7 && TT.Kg==8.);
    static_assert(FDrivBikePhysics::For(-1).Kg==8. && FDrivBikePhysics::For(3).AeroPct==0.);
    static_assert(Gravel.GravelCrr<Road.GravelCrr && Gravel.GravelCrr<TT.GravelCrr);
    static_assert(Road.PavedCrr<Gravel.PavedCrr && Road.PavedCrr<TT.PavedCrr);
    const auto Drag=[](const FDrivBikePhysics& B){
        return B.Resistance(98.,0.,12.,false)-B.Resistance(98.,0.,0.,false);
    };
    assert(std::abs(Drag(TT)/Drag(Road)-.8)<1.e-10);
    assert(Road.Resistance(98.,-.08,0.,false)<0.);
    assert(Road.Resistance(98.,.08,2.,false)<TT.Resistance(98.,.08,2.,false));
    assert(Road.FlatKmh(90.,0.,false)==0.);
    constexpr double Expected[3][2]={{35.99,31.31},{35.18,34.12},{38.29,30.32}};
    for(int i=0;i<3;++i)
    {
        const auto Bike=FDrivBikePhysics::For(i);
        for(int surface=0;surface<2;++surface)
        {
            const double Kmh=Bike.FlatKmh(90.,251.,surface==1);
            std::printf("bike %d, %s = %.3f km/h at 251 W, rider 90 kg\n",i,surface?"gravel":"paved",Kmh);
            assert(std::abs(Expected[i][surface]-Kmh)<.012);
            const double V=Kmh/3.6;
            assert(std::abs(V*Bike.Resistance(90.+Bike.Kg,0.,V,surface==1)-.972*251.)<.001);
        }
    }
}
