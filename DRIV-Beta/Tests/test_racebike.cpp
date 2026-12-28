// Build with C++20 and DRIV-Start/Modell on the include path. Run in DRIV-Beta.
#define DRIV_KIT_EXTERNAL
#include "../Source/DrivOslo/DrivRiders.h"
#include <cassert>
#include <fstream>
#include <set>
#include <vector>
#include <utility>
#include <iostream>

namespace RaceTest
{
    #include "../Source/DrivOslo/DrivKitPalette.inl"
    #include "../Source/DrivOslo/DrivTourPalette.inl"
    FVector Spin(FVector V,FVector Pivot,double Angle,double Yaw=0.)
    {
        V=V-Pivot;
        const double X=V.X*std::cos(Angle)+V.Z*std::sin(Angle);
        return Pivot+FVector(X*std::cos(Yaw)-V.Y*std::sin(Yaw),X*std::sin(Yaw)+V.Y*std::cos(Yaw),
                             V.Z*std::cos(Angle)-V.X*std::sin(Angle));
    }
    bool Same(FVector A,FVector B){return (A-B).Size()<.0001;}
}

int main()
{
    using namespace RaceTest;
    std::ifstream File("Content/DrivData/rider.drv",std::ios::binary);
    assert(File.good());
    const std::vector<uint8> Data(std::istreambuf_iterator<char>(File),{});
    constexpr double Tau=6.283185307179586;
    const FVector Rear(-51.4,0.,34.),Front(51.4,0.,34.),Crank(-10.5,0.,27.2);
    std::set<int> Stays,TopTubes,Forks;
    for(int Model=0;Model<10;++Model)
    {
        FDrivRiders Rig;
        Rig.Style.Enabled=true; Rig.Style.Bike=Model;
        assert(Rig.Build(Data.data(),int32(Data.size()),false));
        const auto& Clip=Rig.Clip;
        Rig.Sample(0.,0.,0.f,0.f);
        const auto Rest=Rig.Positions[0];
        const auto& Pose=Rig.Positions[0];
        const auto& Faces=Rig.Indices[0];
        // Each additional triangle belongs to the opaque section and has area.
        for(int I=Clip.Split;I<Faces.Num();I+=3)
        {
            for(int K=I;K<I+3;++K) assert(Faces[K]>=int(Clip.Shirt)&&Faces[K]<Rest.Num());
            const FVector A=Rest[Faces[I]],B=Rest[Faces[I+1]],C=Rest[Faces[I+2]];
            assert(FVector::CrossProduct(B-A,C-A).Size()>1.e-6);
        }
        Stays.insert(int(Rest[Faces[36280]].Z*1000.));
        TopTubes.insert(int(Rest[Faces[34692]].Z*1000.));
        Forks.insert(int(Rest[Faces[36368]].X*1000.));
        for(int Wheel=0;Wheel<2;++Wheel)
        {
            const int Base=16674*Wheel;
            const auto Hub=Wheel?Front:Rear;
            double Inner=100.,Outer=0.;
            for(int I=Base;I<Base+9504;++I)
            {
                const auto V=Rest[Faces[I]]-Hub;
                const double Radius=std::hypot(V.X,V.Z);
                Inner=std::min(Inner,Radius); Outer=std::max(Outer,Radius);
            }
            assert(std::abs(Outer-34.)<.03);
            assert(std::abs(Inner-(31.5-.1*RimDepthMm[Model]))<.01);
        }
        // Wheel hardware turns with distance even while the crank and chain
        // are stopped. Only the front brake should follow the steering.
        constexpr double Distance=.34*Tau*.19;
        constexpr float Steer=.112f;
        Rig.Sample(0.,Distance,0.f,Steer);
        int RearBrake=0,FrontBrake=0,Caliper=0;
        for(int I=Clip.Shirt;I<Pose.Num();++I)
        {
            if(Same(Pose[I],Rest[I])) continue;
            if(Same(Pose[I],Spin(Rest[I],Rear,Distance/.34))) ++RearBrake;
            else if(Same(Pose[I],Spin(Rest[I],Front,Distance/.34,Steer))) ++FrontBrake;
            else if(Same(Pose[I],Spin(Rest[I],Front,0.,Steer))) ++Caliper;
            else assert(false);
        }
        assert(RearBrake>100 && FrontBrake==RearBrake && Caliper>0);
        // On the trainer, crank and cassette follow cadence at fixed ratios.
        // A partial pitch must advance both straight spans in opposite directions.
        constexpr double Phase=.037;
        Rig.Sample(Phase,0.,0.f,0.f);
        int Teeth=0,Cogs=0,Top=0,Bottom=0;
        for(int I=Clip.Shirt;I<Pose.Num();++I)
        {
            if(Same(Pose[I],Rest[I])) continue;
            if(Same(Pose[I],Spin(Rest[I],Crank,Phase*Tau))) ++Teeth;
            else if(Same(Pose[I],Spin(Rest[I],Rear,Phase*Tau*4.))) ++Cogs;
            else
            {
                const FVector Delta=Pose[I]-Rest[I];
                const double Expected=std::fmod(52.*Phase,1.)*40.9/32.;
                assert(std::abs(std::abs(Delta.X)-Expected)<.0001);
                if(Delta.X>0.) ++Top;
                else ++Bottom;
            }
        }
        assert(Teeth>100 && Cogs>100 && Top>0 && Bottom==Top);
        Rig.Sample(1.,Tau*.34,0.f,0.f);
        for(int I=Clip.Shirt;I<Pose.Num();++I) assert(Same(Pose[I],Rest[I]));
    }
    assert(Stays.size()==10 && TopTubes.size()==10 && Forks.size()==10);
    // Race paint and rim depth are independent. Keep the base frame and
    // steering fixed, then test every selectable millimetre and palette.
    static_assert(UE_ARRAY_COUNT(RaceColours)==23);
    std::set<std::vector<uint8>> Paints;
    for(int Rim=25;Rim<=88;++Rim)
    {
        FDrivRiders Rig;
        Rig.Style.Enabled=true;
        Rig.Style.Bike=6;
        Rig.Style.RacePaint=1+(Rim-25)%23;
        Rig.Style.RimMm=Rim;
        assert(Rig.Build(Data.data(),int32(Data.size()),false));
        Rig.Sample(.25,2.47,.4f,.09f);
        const auto& Faces=Rig.Indices[0];
        const auto& Pose=Rig.Positions[0];
        const auto& Colours=Rig.Kit[0][0];
        std::vector<uint8> Frame;
        std::set<uint32> Swatches;
        for(int I=33348;I<35196;++I)
        {
            const auto& C=Colours[Faces[I]];
            Frame.insert(Frame.end(),{C.R,C.G,C.B});
            Swatches.emplace((C.R<<16)+(C.G<<8)+C.B);
        }
        for(auto Colour:RaceColours[Rig.Style.RacePaint-1]) assert(Swatches.count(Colour)==1);
        Paints.insert(Frame);
        for(int Wheel=0;Wheel<2;++Wheel)
        {
            const int Base=16674*Wheel;
            const auto Hub=Wheel?Front:Rear;
            double Inner=100.,Outer=0.;
            for(int I=Base;I<Base+9504;++I)
            {
                const auto V=Spin(Pose[Faces[I]],Hub,0.,Wheel?-.09:0.)-Hub;
                const double Radius=std::hypot(V.X,V.Z);
                Inner=std::min(Inner,Radius); Outer=std::max(Outer,Radius);
            }
            assert(std::abs(Outer-34.)<.03);
            assert(std::abs(Inner-(31.5-.1*Rim))<.012);
        }
    }
    assert(Paints.size()==23);
    // A mixed pair must match its corresponding symmetric setup on each
    // side. Compare the entire wheel including turned spokes, rim and trim.
    auto Pair=[&](int FrontMm,int RearMm)
    {
        FDrivRiders Rig;
        Rig.Style.Enabled=true;
        Rig.Style.Bike=6;
        Rig.Style.RimMm=FrontMm;
        Rig.Style.RearRimMm=RearMm;
        assert(Rig.Build(Data.data(),int32(Data.size()),false));
        Rig.Sample(.18,7.8,.6f,.11f);
        return Rig;
    };
    for(auto [F,R]:{std::pair{42,49},std::pair{63,58},std::pair{52,63},
                    std::pair{25,88},std::pair{0,35},std::pair{59,0},std::pair{0,0}})
    {
        const auto Both=Pair(F,R);
        const auto FrontOnly=Pair(F,0),RearOnly=Pair(R?R:F,0);
        for(int I=0;I<int(Both.Clip.Front);++I)
        {
            const auto& Ref=I<int(Both.Clip.Rear) ? RearOnly : FrontOnly;
            assert(Same(Both.Positions[0][I],Ref.Positions[0][I]));
            const auto& A=Both.Kit[0][0][I];
            const auto& B=Ref.Kit[0][0][I];
            assert(A.R==B.R && A.G==B.G && A.B==B.B);
        }
    }
    std::cout<<"PASS 10 frames, 23 palettes, 25-88 mm rims, mixed wheel pairs, steering, coasting, chain travel, 52x13 gearing, rotation, added triangle area.\n";
}
