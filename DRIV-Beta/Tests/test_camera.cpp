#include "../Source/DrivOslo/DrivCamera.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

constexpr double Tau=6.283185307179586;
struct Vec
{
    double X,Y,Z;
    Vec operator+(Vec B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Vec operator-(Vec B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    Vec operator*(double A) const { return {X*A,Y*A,Z*A}; }
    double XY() const { return std::sqrt(X*X+Y*Y); }
    double Dot(Vec B) const { return X*B.X+Y*B.Y+Z*B.Z; }
    Vec Unit() const { return *this*(1./std::sqrt(Dot(*this))); }
};

// Version 0.3 samples the bend on linear lanes and camera on the cubic rail.
template<class Lane>
DrivCamera::View<Vec> Original(const Lane& At,double S,int Dir,int Mode)
{
    using DrivCamera::Smooth;
    const Vec A=(At(S)-At(S-5.*Dir))*.01, B=(At(S+5.*Dir)-At(S))*.01;
    const double Bend=2.*(A.X*B.Y-A.Y*B.X)/std::max(1.,A.XY()*B.XY()*(A+B).XY());
    const double Tight=Smooth(.018,.078,std::abs(Bend));
    const double Open=Dir<0 || Mode!=0 ? 0. : std::max(Smooth(5180.,5350.,S),
        .7*Smooth(2420.,2590.,S)*(1.-Smooth(2960.,3150.,S)));
    const bool Eyes=Mode==1, Wide=Mode==2;
    const double Gap=Eyes ? -.31 : (Wide ? 7.-1.5*Tight : 5.65+.78*Open);
    const double Look=Eyes ? 13.-6.*Tight : (Wide ? 4.-2.*Tight : 2.75-1.25*Tight);
    Vec Rig=DrivPath::Smooth(At,S-Dir*Gap),Aim=DrivPath::Smooth(At,S+Dir*Look);
    Rig.Z+=Eyes ? 156. : (Wide ? 295. : 180.);
    Aim.Z+=Eyes ? 156.-4.6*Look : (Wide ? 124. : 102.+53.*Open);
    return {Rig,Aim,Eyes ? 83. : (Wide ? 73. : 65.f+10.f*float(Open))};
}

// Both lanes at 0.1 route metres/frame (60 Hz at 6 route m/s).
// Speed is camera ground distance divided by route distance, not the
// rider speed. Acceleration is a second finite difference in deg/s².
int main()
{
    std::ifstream File("Content/DrivData/tryvann.csv");
    std::vector<Vec> Path;
    Vec P{};
    char Sep;
    while (File>>P.X>>Sep>>P.Y>>Sep>>P.Z) Path.push_back(P);
    if (Path.size()!=2796) throw std::runtime_error("missing route");
    const int Last=int(Path.size())-1;
    for (int Mode : {0,1,2})
    for (bool Old : {true,false})
    {
        double SpeedMin=1.,SpeedMax=1.,Drift=0.,YawAcc=0.,PitchAcc=0.,Peak=0.,YawRms=0.,PitchRms=0.;
        int Count=0;
        for (int Dir : {1,-1})
        {
            std::vector<Vec> Lane;
            for (int I=0; I<=Last; ++I)
            {
                const Vec D=Path[std::min(I+1,Last)]-Path[std::max(I-1,0)];
                Lane.push_back(Path[I]*100.+Vec{-D.Y,D.X,0.}.Unit()*(152.*Dir)-Vec{0.,0.,2.8*std::pow(1.52/3.35,2.)});
            }
            const auto At=[&](double S)
            {
                const int I=std::clamp(int(std::floor(.5*S)),0,Last-1);
                return Lane[I]+(Lane[I+1]-Lane[I])*(.5*S-I);
            };
            double Y=0.,Pitch=0.,VY=0.,VP=0.;
            Vec Prev{};
            for (int I=0; I<=Last*20; ++I)
            {
                const double S=Dir>0 ? I*.1 : 2.*Last-I*.1;
                const auto F=Old ? Original(At,S,Dir,Mode) : DrivCamera::Evaluate(At,S,Dir<0,Mode);
                const Vec Axis=F.Aim-F.Rig;
                // Mirror the pawn's tyre contacts and visible centre.
                const Vec Span=At(S+1.)-At(S-1.);
                const double Axle=.514*Dir/std::clamp(.005*std::sqrt(Span.Dot(Span)),.70,1.30);
                Vec Front=DrivPath::Smooth(At,S+Axle), Rear=DrivPath::Smooth(At,S-Axle);
                Front.Z=At(S+Axle).Z;
                Rear.Z=At(S-Axle).Z;
                Vec Delta=DrivPath::Smooth(At,S)-F.Rig;
                Delta.Z=.5*(Front.Z+Rear.Z)-.095-F.Rig.Z;
                if (!std::isfinite(Axis.XY()+Axis.Z) || Axis.XY()<400.)
                    throw std::runtime_error("invalid camera sightline");
                const double Half=std::tan(F.Fov*Tau/720.);
                if (std::abs(Axis.Z)>=Axis.XY()*Half*9./16.)
                    throw std::runtime_error("horizon outside 16:9");
                if (Mode!=1)
                {
                    Drift=std::max(Drift,std::abs(std::atan2(Axis.X*Delta.Y-Axis.Y*Delta.X,
                                     Axis.X*Delta.X+Axis.Y*Delta.Y))*360./Tau);
                    const Vec Forward=Axis.Unit(), Right=Vec{-Axis.Y,Axis.X,0.}.Unit();
                    const Vec Up=(Vec{0.,0.,1.}-Forward*Forward.Z).Unit();
                    const Vec Tangent=(Front-Rear).Unit();
                    const auto Visible=[&](Vec V)
                    {
                        const double Edge=Forward.Dot(V)*Half*.98;
                        return std::abs(Right.Dot(V))<Edge && std::abs(Up.Dot(V))<Edge*9./16.;
                    };
                    for (Vec V : {Delta-Tangent*54.,Delta+Tangent*54.,Delta+Vec{0.,0.,192.}})
                        if (!Visible(V)) throw std::runtime_error("rider framing 16:9");
                    if (Mode==0 && Dir>0 && S>=Last*2.-350.)
                    {
                        const Vec Tower=Path.back()*100.+Vec{39000.,-3500.,1800.}-F.Rig;
                        if (!Visible(Tower) || !Visible(Tower+Vec{0.,0.,11800.}))
                            throw std::runtime_error("tower framing 16:9");
                    }
                }
                const double Ya=std::atan2(Axis.Y,Axis.X);
                const double Pi=std::atan2(Axis.Z,Axis.XY());
                const double DY=std::remainder(Ya-Y,Tau)*360./Tau*60.;
                const double DP=(Pi-Pitch)*360./Tau*60.;
                if (I>0)
                {
                    const double Speed=(F.Rig-Prev).XY()*.1;
                    SpeedMin=std::min(SpeedMin,Speed);
                    SpeedMax=std::max(SpeedMax,Speed);
                    Peak=std::max(Peak,std::abs(DY));
                }
                if (I>1)
                {
                    const double Y2=(DY-VY)*60., P2=(DP-VP)*60.;
                    YawAcc=std::max(YawAcc,std::abs(Y2));
                    PitchAcc=std::max(PitchAcc,std::abs(P2));
                    YawRms+=Y2*Y2;
                    PitchRms+=P2*P2;
                    ++Count;
                }
                Y=Ya; Pitch=Pi; VY=DY; VP=DP; Prev=F.Rig;
            }
        }
        std::cout<<(Old ? "original " : "current ")<<"mode "<<Mode<<" rig speed range "<<SpeedMin<<"/"<<SpeedMax<<" drift "<<Drift
                 <<" peak yaw "<<Peak<<" acc "<<YawAcc<<" "<<PitchAcc<<" rms "
                 <<std::sqrt(YawRms/Count)<<" "<<std::sqrt(PitchRms/Count)<<std::endl;
        if (!Old && (SpeedMin<.82 || SpeedMax>1.18 || Peak>34. || PitchAcc>3.3 ||
            YawAcc>(Mode==1 ? 22. : 31.) || Drift>(Mode==0 ? 2.3 : 3.2)))
            throw std::runtime_error("camera continuity or framing regression");
    }
}
