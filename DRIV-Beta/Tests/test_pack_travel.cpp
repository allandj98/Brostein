#include "../Source/DrivOslo/DrivPackTravel.h"
#include "../Source/DrivOslo/DrivPath.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>

namespace
{
struct V
{
    double X=0.,Y=0.,Z=0.;
    V operator+(V B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    V operator-(V B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    V operator*(double T) const { return {X*T,Y*T,Z*T}; }
    double Size() const { return std::sqrt(X*X+Y*Y+Z*Z); }
    V Right() const { const double L=std::hypot(X,Y); return {-Y/L,X/L,0.}; }
};

void Arc()
{
    constexpr double Pi=3.141592653589793, Radius=10., Grade=.087;
    FDrivPackTravel Wheels;
    static_assert(Wheels.Count==10);
    const double Init=31., Support=2.;
    for (int K=1;K<=Wheels.Count;++K)
    {
        const double R=Radius+(K-5.5)*.2;
        double End=0.;
        for (int J=0;J<=80;++J)
        {
            // Alternate two different frame durations on a climbing 180.
            const double T=Pi*(J+.35*(J%2))/80.;
            const V P{100.*R*std::cos(T),100.*R*std::sin(T),100.*Grade*Radius*T};
            const double Hero=Init+Radius*T*std::hypot(1.,Grade);
            End=Wheels.Update(K,Radius*T,Hero,Support,P);
            assert(End==Wheels.Update(K,Radius*T,Hero,Support,P));
        }
        const double Expected=Init+DrivFormation::Gap(K,Support)+Pi*std::hypot(R,Grade*Radius);
        assert(std::abs(End-Expected)<.0001);
    }
    // Re-anchor on a large jump, demo cut, or restart. Hero stays unchanged.
    const V P{100.,200.,300.};
    assert(Wheels.Update(0,10.,20.,0.,P)==20.);
    assert(Wheels.Update(1,1430.,740.,8.,P)==740.+DrivFormation::Gap(1,8.));
    assert(Wheels.Update(1,1430.,740.,0.,P)==740.+DrivFormation::Gap(1,0.));
    Wheels.Reset();
    assert(Wheels.Update(1,1431.,741.,1.,P)==741.+DrivFormation::Gap(1,1.));
}

struct Road
{
    std::vector<V> Lane;
    Road()
    {
        std::ifstream CSV("Content/DrivData/tryvann.csv");
        std::vector<V> Route;
        V P;
        char Sep;
        while (CSV>>P.X>>Sep>>P.Y>>Sep>>P.Z) Route.push_back(P);
        assert(Route.size()==2796);
        for (int I=0;I<2796;++I)
        {
            const V Across=(Route[std::min(2795,I+1)]-Route[std::max(0,I-1)]).Right();
            Lane.push_back(Route[I]+Across*1.52);
        }
    }
    V At(double S) const
    {
        const int I=std::clamp(int(std::floor(.5*S)),0,2794);
        return Lane[I]+(Lane[I+1]-Lane[I])*(S*.5-I);
    }
    double Scale(double S) const { return std::clamp((At(S+1.)-At(S-1.)).Size()*.5,.70,1.30); }
    // Portable counterpart of DrivPackPath::Place in centimetres.
    V Position(int K,double Station,double Time) const
    {
        const double S=Station+DrivFormation::Gap(K,Time),Offset=DrivFormation::Offset(K,Time);
        const auto Smooth=[&](double M){return DrivPath::Smooth([&](double D){return At(D);},M);};
        const V Cross=(Smooth(S+1.25)-Smooth(S-1.25)).Right();
        const double Half=.514/Scale(S);
        V P=Smooth(S)+Cross*Offset;
        P.Z=.5*(At(S+Half).Z+At(S-Half).Z)-.028*Offset*(3.04+Offset)/(3.35*3.35);
        return P*100.;
    }
};

void Sweep(const Road& R,double Start,double Finish,int Hz,bool Coast)
{
    constexpr int Count=FDrivPackTravel::Count;
    constexpr double Speed=6.;
    const int Frames=int((Finish-Start)*Hz/Speed);
    const int Sub=8;
    FDrivPackTravel Wheels;
    std::array<V,Count+1> Previous{};
    double Old=0.,New=0.,WorstOld=0.,WorstNew=0.,Hero=0.;
    for (int J=0;J<Frames;++J)
    {
        const double H=Speed/Hz,S=Start+J*H;
        const double Time=Coast?12.:12.+double(J)/Hz;
        const double End=Time+(Coast?0.:1./Hz);
        const double Step=H*R.Scale(S);
        for (int K=1;K<=Count;++K)
        {
            auto& P=Previous[K];
            if (!J) P=R.Position(K,S,Time);
            const double Before=Wheels.Update(K,S,Hero,Time,P);
            double Reference=0.;
            for (int L=1;L<=Sub;++L)
            {
                const double T=double(L)/Sub;
                const V Q=R.Position(K,S+H*T,Time+(End-Time)*T);
                Reference+=(Q-P).Size()*.01;
                P=Q;
            }
            const double Current=Wheels.Update(K,S+H,Hero+Step,End,P)-Before;
            const double Legacy=Step+DrivFormation::Gap(K,End)-DrivFormation::Gap(K,Time);
            const double A=std::abs(Legacy-Reference),B=std::abs(Current-Reference);
            Old+=A;
            New+=B;
            WorstOld=std::max(WorstOld,A/Reference);
            WorstNew=std::max(WorstNew,B/Reference);
            assert(Current>0.);
        }
        Hero+=Step;
    }
    std::cout<<Start<<"-"<<Finish<<" m at "<<Hz<<" Hz "<<(Coast?"coasting":"pedalling")
        <<", "<<Frames*Count<<" wheel increments, peak relative error "<<100.*WorstOld
        <<"% -> "<<100.*WorstNew<<"%, mean absolute error "<<1000.*Old/(Frames*Count)
        <<" -> "<<1000.*New/(Frames*Count)<<" mm\n";
    assert(WorstNew<.001 && New<Old*.005);
}
}

int main()
{
    Arc();
    const Road R;
    Sweep(R,0.,5562.,24,false);
    Sweep(R,2140.,2242.,30,true);
    Sweep(R,2140.,2242.,60,false);
    Sweep(R,2140.,2242.,144,true);
}
