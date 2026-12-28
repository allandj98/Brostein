#pragma once
#include "DrivMotion.h"
#include <vector>

// Optional, post-sample skin for the two DRV2 layouts shipped with Tryvann.
// The decoder already turns the front wheel, so leave both wheels untouched.
// Face offsets refer to the original Surface strips in rider.js. Vertex IDs
// alone are not contiguous after packing the full-resolution mesh.
struct FDrivCockpit
{
private:
    using U32=FDrivMotion::U32;
    struct FInfluence { U32 Vertex; float Turn, BiasX, BiasY, Elbow; };
    struct FAxis
    {
        double X,Y,Z;
        FAxis operator+(FAxis V) const { return {X+V.X,Y+V.Y,Z+V.Z}; }
        FAxis operator-(FAxis V) const { return {X-V.X,Y-V.Y,Z-V.Z}; }
        FAxis operator*(double F) const { return {X*F,Y*F,Z*F}; }
        double Dot(FAxis V) const { return X*V.X+Y*V.Y+Z*V.Z; }
    };
    struct FArm
    {
        U32 N=0, Shoulder[18]{}, Elbow[18]{}, Wrist[18]{};
        template<class Positions>
        FAxis Solve(const Positions& P,double S,double D) const
        {
            auto Centre=[&](const U32* Ring)
            {
                FAxis Sum{};
                for (U32 K=0;K<N;++K)
                {
                    const auto& V=P[Ring[K]];
                    Sum=Sum+FAxis{V.X,V.Y,V.Z};
                }
                return Sum*(1./N);
            };
            // Intersect spheres about the shoulder and turned wrist using
            // this pose's original bone lengths. The animated elbow guides
            // the bend direction, so the arm retains its seated/standing sway.
            const FAxis A=Centre(Shoulder), E=Centre(Elbow), W=Centre(Wrist);
            const FAxis Shift={D*(W.X-36.8)-S*W.Y,S*(W.X-36.8)+D*W.Y,0.};
            const FAxis Axis=W+Shift-A, Upper=E-A, Lower=W-E;
            const double Length2=Axis.Dot(Axis);
            if (Length2<1.e-8) return Shift*.5;
            const FAxis CentreLine=Axis*((Length2+Upper.Dot(Upper)-Lower.Dot(Lower))/(2.*Length2));
            const FAxis Guide=Upper+Shift*.5;
            const FAxis Pole=Guide-Axis*(Guide.Dot(Axis)/Length2);
            const double Radius2=std::max(0.,Upper.Dot(Upper)-CentreLine.Dot(CentreLine));
            return CentreLine+Pole*std::sqrt(Radius2/std::max(1.e-8,Pole.Dot(Pole)))-Upper;
        }
    };
    FArm Arms[2];
    std::vector<FInfluence> Skin;

public:
    bool Bind(const FDrivMotion& Clip)
    {
        Skin.clear();
        const bool Lite=Clip.Verts==6164 && Clip.Indices==31092 && Clip.Shirt==5954 &&
            Clip.Front==1400 && Clip.Rear==700 && Clip.Split==30000;
        const bool Full=Clip.Verts==23563 && Clip.Indices==122874 && Clip.Shirt==22804 &&
            Clip.Front==6340 && Clip.Rear==3170 && Clip.Split==118650;
        if ((!Lite && !Full) || !Clip.Faces || !Clip.Samples) return false;
        // A reorder with identical counts must fall back to the base pose.
        U32 Signature=2166136261u;
        for (U32 K=0;K<Clip.Indices;++K) Signature=(Signature^Clip.Index(K))*16777619u;
        if (Signature!=(Lite?0x832eced5u:0xa891bd11u)) return false;

        constexpr float Head=36.8f, Axle=51.4f;
        std::vector<bool> Seen(Clip.Shirt,false);
        Skin.reserve(Lite?920:3560);
        auto Add=[&](U32 K,float Turn,float BiasX,float BiasY,float ElbowWeight=0.f)
        {
            const U32 I=Clip.Index(K);
            if (I>=Clip.Front && I<Clip.Shirt && !Seen[I])
            {
                Seen[I]=true;
                Skin.push_back({I,Turn,BiasX,BiasY,ElbowWeight});
            }
        };
        auto Rigid=[&](U32 Begin,U32 End,float Pivot)
        {
            for (U32 K=Begin;K<End;++K) Add(K,1.f,-Pivot,0.f);
        };
        // Each quad starts with two indices on one ring and one on the
        // next. The last ring therefore uses the third index of each quad.
        auto Ring=[&](U32 Start,U32 N,U32 Row,U32 Last,float Turn,float BiasX,float BiasY,float ElbowWeight=0.f)
        {
            const U32 Offset=Start+(Row==Last?6*N*(Row-1)+2:6*N*Row);
            for (U32 K=0;K<N;++K) Add(Offset+6*K,Turn,BiasX,BiasY,ElbowWeight);
        };
        Rigid(Lite?10260:39996,Lite?11994:46476,Head); // stem through hoods + computer
        for (U32 Side=0;Side<2;++Side)
        {
            const U32 Fork=Lite?8628+612*Side:36282+1296*Side;
            const U32 Cap=Lite?8844+612*Side:36804+1296*Side;
            // Centre each fork ring on the rake line, from axle to crown.
            constexpr float ForkX[]={Axle,48.16f,45.811f,43.3f};
            for (U32 R=0;R<4;++R) Ring(Fork,Lite?7:14,R,3,1.f,-ForkX[R],0.f);
            Rigid(Cap,Cap+(Lite?90:270),Axle);

            const U32 Arm=Lite?26196+2532*Side:102054+10938*Side;
            const U32 Glove=Arm+(Lite?972:3456);
            Rigid(Glove,Glove+(Lite?300:2202),Head);
            // Ring stations on the articulated chain. Shoulder=0, elbow=1,
            // wrist=2. Move the elbow with the grip but confine wrist twist
            // to the distal forearm. Cuff, glove and hood share one transform.
            constexpr float Station[]={-.195f,-.175f,-.131f,-.058f,0,.11f,.23f,.34f,
                .46f,.51f,.52f,.59f,.60f,.641f,.65f,.69f,.696f,.73f,.81f,.90f,
                .951f,1,1.05f,1.1f,1.23f,1.35f,1.55f,1.72f,1.90f,1.91f,1.95f,1.98f,2};
            constexpr U32 Reduced[]={0,2,4,5,7,9,10,13,15,16,18,20,22,24,26,28,29,30,32};
            const U32 Last=Lite?18:32;
            FArm& Chain=Arms[Side];
            Chain.N=Lite?9:18;
            const U32 Bend=Lite?11:21;
            for (U32 K=0;K<Chain.N;++K)
            {
                const U32 First=Arm+6*K;
                Chain.Shoulder[K]=Clip.Index(First+6*Chain.N*(Lite?2:4));
                Chain.Elbow[K]=Clip.Index(First+6*Chain.N*Bend);
                Chain.Wrist[K]=Clip.Index(First+6*Chain.N*(Last-1)+2);
            }
            const float Pivot=Lite ? .951f : 1.f;
            for (U32 R=0;R<=Last;++R)
            {
                const float T=Station[Lite?Reduced[R]:R];
                if (T<=0.f) continue;
                const float Follow=std::clamp((T-Pivot)/(1.9f-Pivot),0.f,1.f);
                const float ElbowWeight=(Side?1.f:-1.f)*(T<Pivot?T/Pivot:1.f-Follow);
                const float Twist=T>=1.90f ? 1.f : std::max(0.f,(T-1.55f)/.35f);
                const float WristY=Side?19.8f:-19.8f;
                Ring(Arm,Lite?9:18,R,Last,Twist,
                    (Follow-Twist)*49.5f-Follow*Head,(Follow-Twist)*WristY,ElbowWeight);
            }
        }
        return true;
    }

    // Section zero arrays in centimetres, already populated by Evaluate().
    // No allocation, trig per vertex, or retained pose between calls.
    template<class Positions,class Normals>
    void Steer(float Angle,Positions& P,Normals& N) const
    {
        if (Angle==0.f || Skin.empty() || !std::isfinite(Angle)) return;
        const double S=std::sin(double(Angle)),D=std::cos(double(Angle))-1.;
        const FAxis Shift[]={Arms[0].Solve(P,S,D),Arms[1].Solve(P,S,D)};
        for (const FInfluence& W:Skin)
        {
            auto& V=P[W.Vertex];
            const double X=W.Turn*V.X+W.BiasX, Y=W.Turn*V.Y+W.BiasY;
            V.X+=D*X-S*Y;
            V.Y+=S*X+D*Y;
            if (W.Elbow!=0.f)
            {
                const FAxis Delta=Shift[W.Elbow>0.f?1:0]*std::abs(W.Elbow);
                V.X+=Delta.X; V.Y+=Delta.Y; V.Z+=Delta.Z;
            }
            if (W.Turn==0.f) continue;
            auto& A=N[W.Vertex];
            const double NX=A.X, NY=A.Y;
            A.X+=W.Turn*(D*NX-S*NY);
            A.Y+=W.Turn*(S*NX+D*NY);
            if (W.Turn<1.f)
            {
                const double Scale=1./std::sqrt(A.X*A.X+A.Y*A.Y+A.Z*A.Z);
                A.X*=Scale; A.Y*=Scale; A.Z*=Scale;
            }
        }
    }
};
