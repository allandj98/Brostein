#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>

// A view into the little-endian DRV2 file. Positions are in 0.1 mm and
// normals in signed normalized bytes. Kept independent of UObjects so this
// exact decoder and sampler can be exercised outside an editor build.
struct FDrivMotion
{
    using Byte = std::uint8_t;
    using U32 = std::uint32_t;
    struct FPoint { float X, Y, Z, NX, NY, NZ; };
    U32 Frames=0, Verts=0, Indices=0, Rear=0, Front=0, Shirt=0, Split=0;
    const Byte *RGB=nullptr, *UV=nullptr, *Faces=nullptr, *Samples=nullptr;
    static U32 Word(const Byte* P) { U32 N; std::memcpy(&N,P,4); return N; }
    static float Real(const Byte* P) { float N; std::memcpy(&N,P,4); return N; }
    U32 Index(U32 I) const { return Word(Faces+4*I); }

    bool Open(const Byte* Data, std::size_t Size)
    {
        if (!Data || Size<32 || std::memcmp(Data,"DRV2",4)!=0) return false;
        Frames=Word(Data+4); Verts=Word(Data+8); Indices=Word(Data+12);
        Rear=Word(Data+16); Front=Word(Data+20); Shirt=Word(Data+24); Split=Word(Data+28);
        if (Frames<8 || Frames>96 || Verts<4 || Verts>180000 || Indices>540000 ||
            Indices%3 || !Rear || Rear>=Front || Front>=Shirt || Shirt>=Verts ||
            !Split || Split%3 || Split>=Indices) return false;
        if (Size!=32u+3u*Verts+8u*(Verts-Shirt)+4u*Indices+18u*Frames*Verts) return false;
        RGB=Data+32; UV=RGB+3*Verts; Faces=UV+8*(Verts-Shirt); Samples=Faces+4*Indices;
        for (U32 I=0;I<Indices;++I)
        {
            const U32 K=Index(I);
            if (K>=Verts || (I<Split)!=(K<Shirt)) return false;
        }
        for (U32 I=0;I<2*(Verts-Shirt);++I)
            if (!std::isfinite(Real(UV+I*4)) || std::abs(Real(UV+I*4))>16.f) return false;
        return true;
    }

    // Samples have a nine-byte stride. Read individual unaligned values
    // without aliasing a packed struct or copying arrays through the stack.
    static float Coord(const Byte* P) { std::int16_t V; std::memcpy(&V,P,2); return float(V); }
    static float Normal(const Byte* P) { std::int8_t V; std::memcpy(&V,P,1); return float(V); }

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
                const Byte* Q=Frame[K]+V*9;
                for (int D=0;D<3;++D) P[D]+=Weight[K]*Coord(Q+D*2);
            }
            auto Blend=[&](U32 D)
            {
                const U32 Offset=9*V+6+D;
                const float N=Normal(Frame[1]+Offset);
                return N+(Normal(Frame[2]+Offset)-N)*Alpha;
            };
            return {P[0],P[1],P[2],Blend(0),Blend(1),Blend(2)};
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
    void Evaluate(double Cycle, double Distance, float Rise, float Steer, Sink&& Emit, bool WheelsOnly=false) const
    {
        const FSlice Sit=Slice(Cycle,false), Stand=Slice(Cycle,true);
        const float A=float(std::fmod(Distance/.340,6.283185307179586));
        const float S=std::sin(A),C=std::cos(A),U=std::sin(Steer),W=std::cos(Steer);
        const U32 End=WheelsOnly ? Front : Verts;
        for (U32 I=0;I<End;++I)
        {
            FPoint R;
            if (I<Front)
            {
                // Wheel geometry always uses seated frame zero. Its cubic
                // weights are [0,.01,0,0] and normal interpolation is zero.
                const Byte* P=Samples+9*I;
                R={.01f*Coord(P),.01f*Coord(P+2),.01f*Coord(P+4),Normal(P+6),Normal(P+7),Normal(P+8)};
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
