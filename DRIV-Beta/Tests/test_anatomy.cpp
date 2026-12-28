// Build from DRIV-Beta with C++20 and ../DRIV-Start/Modell in the include path.
#define DRIV_KIT_EXTERNAL
#include "../Source/DrivOslo/DrivRiders.h"
#include <cassert>
#include <fstream>
#include <iostream>

static void CheckRig(bool Lite)
{
    std::ifstream F(Lite?"Content/DrivData/peloton.drv":"Content/DrivData/rider.drv",std::ios::binary);
    assert(F.good());
    const std::vector<uint8> Bytes(std::istreambuf_iterator<char>(F),{});
    FDrivRiders Base,Moving;
    for(FDrivRiders* R:{&Base,&Moving})
    {
        R->Style.Enabled=true;
        assert(R->Build(Bytes.data(),int32(Bytes.size()),Lite));
    }
    const auto& C=Moving.Clip;
    const int W=Lite?14:32;
    const int Hip=Lite?24102+7*14*6:93378+15*32*6;
    const int Contact[]={0,Lite?21798:86898,Lite?22950:90138,Lite?27168:105510,Lite?29700:116448};
    FDrivBodyDrive D;
    double Peak=0.,PeakArm=0.,Error=0.;
    for(int I=0;I<180;++I)
    {
        const bool Coast=I>=144;
        const double Speed=Coast?16.:6.+I*.04;
        const double Curve=.037*std::sin(I*.074);
        D.Step(1./30.,Speed,Coast?0.:87.,Coast?0.:425.,Curve,Curve*.84);
        const float Stand=float(std::clamp(std::min(I-32,135-I)*.032,0.,1.));
        const float Steer=I<100?0.f:float(Curve);
        const double Phase=Coast?.25:std::fmod(I*.048,1.);
        Moving.Sample(Phase,I*.31,Stand,Steer,&D,Lite?2:0);
        Base.Sample(Phase,I*.31,Stand,Steer);
        const auto& V=Moving.Positions[0];
        const auto& B=Base.Positions[0];
        for(int Part=0;Part<2;++Part)
        {
            for(const auto& P:Moving.Positions[Part])assert(!P.ContainsNaN() && P.Size()<250.);
            for(const auto& N:Moving.Normals[Part])assert(!N.ContainsNaN() && std::abs(N.Size()-1.)<.09);
        }
        for(int J:Contact)assert((V[C.Index(J)]-B[C.Index(J)]).Size()<.001);
        for(int J=0;J<W;++J)
        {
            const FVector Bottom=Moving.Positions[1][C.Index(C.Split+6*J)-C.Shirt];
            assert((Bottom-V[C.Index(Hip+6*J+2)]).Size()<.001);
        }
        const int Head=C.Index(Lite?14160:55050);
        Peak=std::max(Peak,(V[Head]-B[Head]).Size());
        for(int Side=0;Side<2;++Side)
        {
            const int Start=Lite?26196+2532*Side:102054+10938*Side;
            const int Width=Lite?9:18, A=Lite?2:4,E=Lite?11:21,Wrist=Lite?18:32;
            auto Mid=[&](const TArray<FVector>& X,int Row)
            {
                FVector P=FVector::ZeroVector;
                for(int J=0;J<Width;++J)
                    P=P+X[C.Index(Start+6*(Width*std::min(Row,Wrist-1)+J)+(Row==Wrist?2:0))];
                return P*(1./Width);
            };
            PeakArm=std::max(PeakArm,(Mid(V,E)-Mid(B,E)).Size());
            if(!Steer)
            {
                const double Arm=(Mid(V,A)-Mid(V,E)).Size()-(Mid(B,A)-Mid(B,E)).Size();
                const double Fore=(Mid(V,E)-Mid(V,Wrist)).Size()-(Mid(B,E)-Mid(B,Wrist)).Size();
                Error=std::max(Error,std::max(std::abs(Arm),std::abs(Fore)));
            }
        }
    }
    std::cout<<(Lite?"pack":"hero")<<" head "<<Peak<<" elbow "<<PeakArm<<" max bone drift "<<Error<<" cm"<<std::endl;
    assert(Peak>2. && PeakArm>1. && Error<.1);
}

int main()
{
    FDrivBodyDrive Clock;
    Clock.Step(2.,14.,80.,380.,.04,-.032);
    for(int Fps:{24,30,60,120,144})
    {
        FDrivBodyDrive D;
        for(int I=0;I<2*Fps;++I) D.Step(1./Fps,14.,80.,380.,.04,-.032);
        assert(std::abs(D.Phase-Clock.Phase)<1e-9 && std::abs(D.Look-Clock.Look)<1e-9);
        assert(std::abs(D.Press-Clock.Press)<1e-9 && std::abs(D.Tuck-Clock.Tuck)<1e-9);
        assert(std::abs(D.Strain-Clock.Strain)<1e-9 && std::abs(D.Bank-Clock.Bank)<1e-9);
    }
    CheckRig(false);
    CheckRig(true);
}
