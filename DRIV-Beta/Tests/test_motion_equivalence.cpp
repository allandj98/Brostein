// From game/ run a C++17 optimized build. Pass --bench to time CPU sampling only.
#include "../Source/DrivOslo/DrivMotion.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Frozen pre-optimization sampler. Share only DRV2 file validation and storage.
struct Reference : FDrivMotion
{
    struct FSlice
    {
        const Byte* Frame[4];
        float Weight[4];
        float Alpha;
        FPoint Read(U32 V) const
        {
            float P[3]={};
            for (int K=0;K<4;++K)
            {
                std::int16_t Q[3]; std::memcpy(Q,Frame[K]+V*9,6);
                for (int D=0;D<3;++D) P[D]+=Weight[K]*Q[D];
            }
            std::int8_t N[3],M[3];
            std::memcpy(N,Frame[1]+9*V+6,3); std::memcpy(M,Frame[2]+9*V+6,3);
            return {P[0],P[1],P[2],N[0]+(M[0]-N[0])*Alpha,N[1]+(M[1]-N[1])*Alpha,N[2]+(M[2]-N[2])*Alpha};
        }
    };

    FSlice Slice(double Cycle, bool Standing) const
    {
        const double Time=(Cycle-std::floor(Cycle))*Frames;
        const U32 I=U32(Time);
        const float T=float(Time-I), Q=T*T, C=Q*T;
        FSlice S{};
        for (U32 K=0;K<4;++K)
        {
            const U32 F=(I+Frames+K-1)%Frames+(Standing?Frames:0);
            S.Frame[K]=Samples+9*Verts*F;
        }
        S.Weight[0]=.005f*(-T+2*Q-C);
        S.Weight[1]=.005f*(2-5*Q+3*C);
        S.Weight[2]=.005f*(T+4*Q-3*C);
        S.Weight[3]=.005f*(-Q+C);
        S.Alpha=T;
        return S;
    }

    // Speed and cadence are independent. The front wheel turns into the bend,
    // both wheels keep rolling when the cranks stop. Each callback receives
    // a point in centimetres with its interpolated, normalized surface normal.
    template<class Sink>
    void Evaluate(double Cycle, double Distance, float Rise, float Steer, Sink&& Emit) const
    {
        const FSlice Sit=Slice(Cycle,false), Stand=Slice(Cycle,true), Fixed=Slice(0.,false);
        const float A=float(std::fmod(Distance/.340,6.283185307179586));
        const float S=std::sin(A),C=std::cos(A),U=std::sin(Steer),W=std::cos(Steer);
        for (U32 I=0;I<Verts;++I)
        {
            FPoint R;
            if (I<Front)
            {
                R=Fixed.Read(I);
                const bool Fork=I>=Rear;
                const float H=Fork?51.4f:-51.4f;
                const float X=R.X-H, Z=R.Z-34.f;
                const float Tx=X*C+Z*S, Nx=R.NX*C+R.NZ*S;
                R.Z=34.f+Z*C-X*S; R.NZ=R.NZ*C-R.NX*S;
                R.X=H+(Fork? Tx*W-R.Y*U:Tx); R.NX=Fork? Nx*W-R.NY*U:Nx;
                if (Fork) { R.Y=Tx*U+R.Y*W; R.NY=Nx*U+R.NY*W; }
            }
            else
            {
                R=Rise>=1.f?Stand.Read(I):Sit.Read(I);
                if (Rise>0.f && Rise<1.f)
                {
                    const FPoint B=Stand.Read(I);
                    R.X+=(B.X-R.X)*Rise; R.Y+=(B.Y-R.Y)*Rise; R.Z+=(B.Z-R.Z)*Rise;
                    R.NX+=(B.NX-R.NX)*Rise;R.NY+=(B.NY-R.NY)*Rise;R.NZ+=(B.NZ-R.NZ)*Rise;
                }
            }
            const float Len2=R.NX*R.NX+R.NY*R.NY+R.NZ*R.NZ;
            if (Len2<1.e-5f) { R.NX=R.NY=0.f; R.NZ=1.f; }
            else
            {
                const float F=1.f/std::sqrt(Len2); R.NX*=F; R.NY*=F; R.NZ*=F;
            }
            Emit(I,R);
        }
    }
};

using Point=FDrivMotion::FPoint;
struct Clip
{
    std::vector<FDrivMotion::Byte> Bytes;
    Reference Ref;
    const FDrivMotion& Current() const { return Ref; }
    explicit Clip(const char* Path)
    {
        std::ifstream F(Path,std::ios::binary|std::ios::ate);
        if (!F) throw std::runtime_error(Path);
        Bytes.resize(F.tellg());
        F.seekg(0);
        if (!F.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()) ||
            !Ref.Open(Bytes.data(),Bytes.size())) throw std::runtime_error(Path);
    }
};

void Check(const Clip& C)
{
    std::vector<Point> Expected(C.Ref.Verts);
    unsigned Count=0;
    float PositionError=0.f, NormalError=0.f;
    for (float Rise : {0.f,.001f,.4f,.999f,1.f})
    for (int K=-8; K<=128; ++K)
    {
        const double Phase=K%2 ? K*.013637 : K/64.;
        const double Distance=K*71.85;
        const float Steer=.21f*std::sin(.21f*K);
        C.Ref.Evaluate(Phase,Distance,Rise,Steer,[&](unsigned I,Point V){ Expected.at(I)=V; });
        unsigned Next=0;
        C.Current().Evaluate(Phase,Distance,Rise,Steer,[&](unsigned I,Point V){
            const Point& E=Expected.at(I);
            if (Next++!=I) throw std::runtime_error("Unexpected vertex order");
            const float DX=std::abs(E.X-V.X), DY=std::abs(E.Y-V.Y), DZ=std::abs(E.Z-V.Z);
            const float DNX=std::abs(E.NX-V.NX), DNY=std::abs(E.NY-V.NY), DNZ=std::abs(E.NZ-V.NZ);
            if (!std::isfinite(DX+DY+DZ+DNX+DNY+DNZ)) throw std::runtime_error("Nonfinite result");
            PositionError=std::max({PositionError,DX,DY,DZ});
            NormalError=std::max({NormalError,DNX,DNY,DNZ});
        });
        if (Next!=Expected.size()) throw std::runtime_error("Missing vertex");
        Count+=Next;
    }
    std::cout<<C.Ref.Verts<<" vertices: "<<Count<<" samples, max abs position delta "
             <<PositionError<<" cm, normal delta "<<NormalError<<std::endl;
    // Targets with fused multiply-add may round wheel rotations differently.
    if (PositionError>5.e-5f || NormalError>2.e-6f)
        throw std::runtime_error("Sampler exceeded tolerance");
}

// Simulate one hero and ten group riders, sharing the group's working buffer.
template<bool Legacy>
double Time(const Clip& Hero,const Clip& Pack,float Rise,int Steps)
{
    std::vector<Point> Local(Hero.Ref.Verts), Group(Pack.Ref.Verts);
    double Sum=0.;
    const auto Start=std::chrono::steady_clock::now();
    for (int K=0; K<Steps; ++K)
    for (int J=0; J<11; ++J)
    {
        const Clip& C=J?Pack:Hero;
        auto& Out=J?Group:Local;
        auto Sample=[&](const auto& M){
            M.Evaluate(K*.023+J*.277,K*.12+J*3.,J==0 || J%3==2 ? Rise : 0.f,.1f,
                [&](unsigned I,Point V){ Out[I]=V; });
        };
        if constexpr (Legacy) Sample(C.Ref);
        else Sample(C.Current());
        Sum+=Out[(K*1879+J*2297)%Out.size()].Z;
    }
    const auto Stop=std::chrono::steady_clock::now();
    if (!std::isfinite(Sum)) throw std::runtime_error("Invalid sample");
    return std::chrono::duration<double,std::milli>(Stop-Start).count()/Steps;
}

int main(int Argc,char** Argv)
{
    Clip Hero("Content/DrivData/rider.drv"), Pack("Content/DrivData/peloton.drv");
    Check(Hero);
    Check(Pack);
    if (Argc==2 && std::string(Argv[1])=="--bench")
    for (float Rise : {0.f,.5f,1.f})
    {
        Time<true>(Hero,Pack,Rise,4);
        Time<false>(Hero,Pack,Rise,4);
        std::vector<double> Before,After;
        for (int K=0; K<11; ++K)
        {
            if (K%2==0) Before.push_back(Time<true>(Hero,Pack,Rise,32));
            After.push_back(Time<false>(Hero,Pack,Rise,32));
            if (K%2==1) Before.push_back(Time<true>(Hero,Pack,Rise,32));
        }
        std::sort(Before.begin(),Before.end());
        std::sort(After.begin(),After.end());
        std::cout<<"11 riders rise="<<Rise<<" sampler median "<<Before[5]<<" -> "<<After[5]
                 <<" ms ("<<100.*(1.-After[5]/Before[5])<<"% less)\n";
    }
}
