// Use C++20 and the preview types in DRIV-Start/Modell as an include path.
// Run from DRIV-Beta. This checks the actual paired DRV2 model at runtime.
#define DRIV_KIT_EXTERNAL
#include "../Source/DrivOslo/DrivRiders.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>
#include <vector>

static std::vector<uint8> ReadModel(const char* Name)
{
    std::ifstream F(Name,std::ios::binary);
    assert(F.good());
    return std::vector<uint8>(std::istreambuf_iterator<char>(F),{});
}

int main()
{
    const auto File=ReadModel("Content/DrivData/rider.drv");
    const auto Pack=ReadModel("Content/DrivData/peloton.drv");
    FDrivRiders Base,Others;
    assert(Base.Build(File.data(),int32(File.size()),false));
    Others.Style.Enabled=true;
    assert(Others.Build(Pack.data(),int32(Pack.size()),true));
    assert(!Base.Style.Enabled && !Others.Style.Enabled);
    const auto& Clip=Base.Clip;
    std::set<std::vector<uint8>> Distinct[8];
    const int32 Zones[][2]={{33348,35196},{70326,84150},{63846,65502},{118650,122874},
                              {93378,96450},{105510,105870},{100206,102054},{88290,89130}};
    const auto Channel=[&](const FDrivRiders& R,int32 J)
    {
        std::vector<uint8> Bytes;
        for(int32 K=Zones[J][0];K<Zones[J][1];++K)
        {
            const auto& C=R.Kit[0][J==3][Clip.Index(K)-(J==3?Clip.Shirt:0)];
            Bytes.insert(Bytes.end(),{C.R,C.G,C.B});
        }
        return Bytes;
    };
    std::vector<uint8> Reference[8][10];
    for(int32 Id=0;Id<10;++Id)
    {
        FDrivRiders Rider;
        auto& S=Rider.Style;
        S.Enabled=true;
        S.Bike=Id%3;
        S.Helmet=S.Glasses=S.Jersey=S.Bibs=S.Gloves=S.Socks=S.Shoes=Id;
        S.Build=Id%3;
        S.Height=145.+8.*Id;
        assert(Rider.Build(File.data(),int32(File.size()),false) && S.Enabled);
        for(int32 J=0;J<2;++J)
        {
            const int32 Count=Rider.Positions[J].Num();
            assert(Rider.Kit[0][J].Num()==Count && Rider.UVs[J].Num()==Count && Rider.Normals[J].Num()==Count);
            for(const auto K:Rider.Indices[J]) assert(K>=0 && K<Count);
        }
        for(int32 J=0;J<8;++J)
        {
            Reference[J][Id]=Channel(Rider,J);
            Distinct[J].insert(Reference[J][Id]);
        }
        for(int32 Frame=0;Frame<32;++Frame)
        {
            const double Phase=Frame/32.;
            const float Stand=Frame<10?0.f:(Frame<22?.58f:1.f),Steer=float(.133*std::sin(Phase*7.));
            Rider.Sample(Phase,13.*Phase,Stand,Steer);
            Base.Sample(Phase,13.*Phase,Stand,Steer);
            for(int32 J=0;J<2;++J)
            {
                for(const auto& V:Rider.Positions[J]) assert(!V.ContainsNaN() && V.Size()<250.);
                for(const auto& V:Rider.Normals[J]) assert(!V.ContainsNaN() && V.Size()>.91 && V.Size()<1.1);
            }
            for(int32 I=0;I<32;++I)
            {
                const auto A=Rider.Positions[0][Clip.Index(93378+15*192+I*6+2)];
                const auto B=Rider.Positions[1][Clip.Index(Clip.Split+I*6)-Clip.Shirt];
                assert((A-B).Size()<.001);
            }
            // Pedal, glove and tyre contacts must not drift at any fit.
            for(int32 K:{0,16674,86898,90138,105510,116448})
            {
                const auto I=Clip.Index(K);
                assert((Rider.Positions[0][I]-Base.Positions[0][I]).Size()<.001);
            }
        }
    }
    std::set<std::vector<uint8>> Collection;
    for(int32 Id:{-101,-102,-103,-104,-105,-106,-107,-108})
    {
        FDrivRiders Rider;
        Rider.Style.Enabled=true;
        Rider.Style.Jersey=Rider.Style.Bibs=Id;
        assert(FDrivOutfit::IsCollection(Id));
        assert(Rider.Build(File.data(),int32(File.size()),false));
        assert(Rider.Style.Jersey==-100-Id && Rider.Style.Bibs==-100-Id);
        Collection.insert(Channel(Rider,3));
        assert(Channel(Rider,4)!=Reference[4][-100-Id]);
        for(int32 J:{0,1,2,5,6,7}) assert(Channel(Rider,J)==Reference[J][0]);
    }
    assert(Collection.size()==8);
    assert(!FDrivOutfit::IsCollection(-109));
    assert(Distinct[0].size()==3);
    for(int32 J=1;J<8;++J) assert(Distinct[J].size()==10);
    int32 FDrivOutfit::*Slots[]={&FDrivOutfit::Bike,&FDrivOutfit::Helmet,&FDrivOutfit::Glasses,&FDrivOutfit::Jersey,
        &FDrivOutfit::Bibs,&FDrivOutfit::Gloves,&FDrivOutfit::Socks,&FDrivOutfit::Shoes};
    for(int32 Slot=0;Slot<8;++Slot)
    for(int32 Id=1;Id<(Slot==0?3:10);++Id)
    {
        FDrivRiders Rider;
        Rider.Style.Enabled=true;
        Rider.Style.*Slots[Slot]=Id;
        assert(Rider.Build(File.data(),int32(File.size()),false));
        for(int32 J=0;J<8;++J)
            assert(Channel(Rider,J)==Reference[J][Slot==J?Id:0]);
    }
    std::cout<<"PASS 3 bikes, 70 clothing options, 65 independent swaps, 320 animated samples, garment seams, tyre, hand and pedal anchors.\n";
}
