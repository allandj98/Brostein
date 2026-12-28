// Build with C++20 and DRIV-Start/Modell on the include path. Run in DRIV-Beta.
#define DRIV_KIT_EXTERNAL
#include "../Source/DrivOslo/DrivRiders.h"
#include <cassert>
#include <fstream>
#include <set>
#include <vector>
#include <iostream>

namespace RaceTest
{
    #include "../Source/DrivOslo/DrivKitPalette.inl"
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
    constexpr double Rims[][2]={{4.5,4.5},{3.,3.},{8.5,6.8}};
    static_assert(UE_ARRAY_COUNT(BikePalette)==3);
    for(int Model=0;Model<3;++Model)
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
        std::set<uint32> Swatches;
        for(int I=33348;I<35196;++I)
        {
            const auto& C=Rig.Kit[0][0][Faces[I]];
            Swatches.emplace((C.R<<16)+(C.G<<8)+C.B);
        }
        for(auto Colour:BikePalette[Model]) assert(Swatches.count(Colour));
        for(int Wheel=0;Wheel<2;++Wheel)
        {
            const int Base=16674*Wheel;
            const auto Hub=Wheel?Front:Rear;
            double Inner=100.,Outer=0.,Width=0.;
            for(int I=Base;I<Base+11616;++I)
            {
                const auto V=Rest[Faces[I]]-Hub;
                const double Radius=std::hypot(V.X,V.Z);
                if(Radius>32.) Width=std::max(Width,2.*std::abs(V.Y));
                Inner=std::min(Inner,Radius); Outer=std::max(Outer,Radius);
            }
            assert(std::abs(Outer-34.)<.03);
            assert(std::abs(Inner-(31.5-Rims[Model][Wheel]))<.01);
            assert(std::abs(Width-(Model==1?4.2:2.8))<.01);
        }
        // Wheel hardware turns with distance even while the crank and chain
        // are stopped. The aero bars turn about the headset with the grips.
        constexpr double Distance=.34*Tau*.19;
        constexpr float Steer=.112f;
        Rig.Sample(0.,Distance,0.f,Steer);
        for(int I=0;I<int(Clip.Front);++I)
        {
            const bool IsFront=I>=int(Clip.Rear);
            assert(Same(Pose[I],Spin(Rest[I],IsFront?Front:Rear,Distance/.34,IsFront?Steer:0.)));
        }
        int RearBrake=0,FrontBrake=0,Caliper=0,Bars=0;
        for(int I=Clip.Shirt;I<Pose.Num();++I)
        {
            if(Same(Pose[I],Rest[I])) continue;
            if(Same(Pose[I],Spin(Rest[I],Rear,Distance/.34))) ++RearBrake;
            else if(Same(Pose[I],Spin(Rest[I],Front,Distance/.34,Steer))) ++FrontBrake;
            else if(Same(Pose[I],Spin(Rest[I],Front,0.,Steer))) ++Caliper;
            else if(Same(Pose[I],Spin(Rest[I],FVector(36.8,0.,0.),0.,Steer))) ++Bars;
            else assert(false);
        }
        assert(FrontBrake>100 && Caliper>0);
        assert(RearBrake-FrontBrake==(Model==2 ? 4*88 : 0)); // Carbon disc
        assert(Model==2 ? Bars>100 : Bars==0);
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
        // Swapping avatars and helmets may replace head geometry, but should
        // never change the front/rear wheels, frame, extensions or drivetrain.
        for(int Avatar:{0,1,6,7,8})
        {
            FDrivRiders Other;
            Other.Style.Enabled=true;
            Other.Style.Bike=Model;
            Other.Style.Persona=Avatar;
            Other.Style.Helmet=16;
            assert(Other.Build(Data.data(),int32(Data.size()),false));
            Other.Sample(0.,0.,0.f,0.f);
            auto Check=[&](int I)
            {
                assert(Same(Other.Positions[0][I],Rest[I]));
                const auto& A=Other.Kit[0][0][I];
                const auto& B=Rig.Kit[0][0][I];
                assert(A.R==B.R && A.G==B.G && A.B==B.B);
            };
            for(int I=0;I<55050;++I) Check(Faces[I]);
            for(int I=Clip.Shirt;I<Rest.Num();++I) Check(I);
            TArray<uint32> Parked;
            for(int I:Other.Indices[0]) Parked.Add(uint32(I));
            assert(Other.RoadBike.CanPark(Other.Positions[0].Num(),Parked.Num()));
            const int Count=Other.RoadBike.ParkedIndices(Parked);
            assert(Count==55050+Faces.Num()-int(Clip.Split));
            for(int I=0;I<Count;++I)
            {
                const int Source=I<55050 ? I : int(Clip.Split)+I-55050;
                assert(Parked[I]==uint32(Faces[Source]));
            }
        }
    }
    assert(Stays.size()==3 && TopTubes.size()==3 && Forks.size()==3);
    // Invalid and retired model numbers fall back to the standard road frame.
    for(int Model:{-1,3,4,5,6,7,8,9,1000})
    {
        FDrivRiders Rig;
        Rig.Style.Enabled=true;
        Rig.Style.Bike=Model;
        assert(Rig.Build(Data.data(),int32(Data.size()),false));
        assert(Rig.Style.Bike==0);
    }
    std::cout<<"PASS 3 frames, colours, gravel tyre width, rim depth, rear disc, aero bars, steering, coasting, chain travel, 52x13 gearing, rotation and triangle area.\n";
}
