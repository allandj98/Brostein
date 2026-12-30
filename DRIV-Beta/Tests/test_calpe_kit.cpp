#define DRIV_KIT_EXTERNAL
#include "../Source/DrivOslo/DrivRiders.h"
#include "../Source/DrivOslo/CalpeKit.h"
#include <fstream>
#include <iostream>
#include <vector>
#include <cassert>
int main(){
    std::ifstream File("Content/DrivData/peloton.drv",std::ios::binary);
    assert(File.good());
    const std::vector<uint8> Data(std::istreambuf_iterator<char>(File),{});
    FDrivRiders Rig;
    assert(Rig.Build(Data.data(),int32(Data.size()),true));
    FCalpeKit Kit;
    assert(!Kit.Build(Rig,0) && !Kit.Build(Rig,24));
    int Titles=0, World=0;
    static_assert(FCalpeKit::TeamCount==23);
    for(int Team=1;Team<=FCalpeKit::TeamCount;++Team){
        assert(Kit.Build(Rig,Team));
        const auto& Design=FCalpeArt::Squad(Team);
        for(auto C:{Design.Champion,Design.Second}){
            if(C==FCalpeArt::Worlds)++World;
            else if(C!=FCalpeArt::Club)++Titles;
        }
        if(Team==4)assert(Design.Champion==FCalpeArt::Norway && Design.Second==FCalpeArt::Denmark);
        for(int K=0;K<6;++K){
            auto& Art=Kit.ForRider(K);
            const bool IsTitle=(K==4 && Design.Champion!=FCalpeArt::Club) ||
                               (K==1 && Design.Second!=FCalpeArt::Club);
            assert(IsTitle==(&Art!=&Kit.ForRider(0)));
            assert(Art.Print.Num()==Art.Pins.Num() && Art.DyeUV.Num()==Art.Print.Num());
            assert(Art.Jersey.Num()==Rig.Positions[1].Num());
            for(const auto& Body:Art.Body)assert(Body.Num()==Rig.Positions[0].Num());
            for(int I:Art.DyeI)assert(I>=0 && I<Art.Print.Num());
            for(const auto& Pin:Art.Pins){
                assert(Pin.Surface==0 || Pin.Surface==1);
                const int N=Rig.Positions[Pin.Surface].Num();
                assert(Pin.A>=0 && Pin.A<N && Pin.B>=0 && Pin.B<N && Pin.C>=0 && Pin.C<N);
                assert(Pin.W0>=-1.e-8 && Pin.W1>=-1.e-8 && Pin.W2>=-1.e-8);
            }
            for(int I=0;I<48;++I){
                Rig.Sample(I/24.,12.+I*.26,I>=24?1.f:0.f,.067f);
                Art.Fit(Rig);
                for(const auto& P:Art.DyeP)assert(!P.ContainsNaN() && P.Size()<190.);
                for(const auto& N:Art.DyeN)assert(!N.ContainsNaN() && N.Size()>.985);
            }
            assert(Art.Print.Num()>600 && Art.Print.Num()<18000 && Art.DyeI.Num()%3==0);
            std::cout<<Team<<"."<<K<<": "<<Art.Print.Num()<<" ink vertices, "<<Art.DyeI.Num()/3<<" triangles\n";
        }
    }
    assert(Titles==11 && World==1);
}