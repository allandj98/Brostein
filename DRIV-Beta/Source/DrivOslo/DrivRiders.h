#pragma once
#include "CoreMinimal.h"
#include "DrivMotion.h"
#include "DrivCockpit.h"
#include "DrivFormation.h"
#include "DrivRoadBike.h"
#include "DrivOutfit.h"
#include "DrivAnatomy.h"
#include <cmath>

// Two indexed meshes. The local rider carries the full equipment detail.
// The other riders reuse one smaller working buffer and ten colour palettes.
struct FDrivRiders
{
    static constexpr int32 Count=10;
    FDrivMotion Clip;
    FDrivCockpit Cockpit;
    FDrivRoadBike RoadBike;
    FDrivOutfit Style;
    FDrivAnatomy Anatomy;
    TArray<FDrivMotion::FPoint> Rest[2];
    TArray<FVector> Positions[2], Normals[2];
    TArray<FVector2D> UVs[2];
    TArray<int32> Indices[2];
    TArray<FColor> Kit[Count+1][2];
    bool Build(const uint8* Bytes, int32 Length, bool bOther)
    {
        if (Length<32 || !Clip.Open(Bytes,Length)) return false;
        const bool bVerifiedLayout=Cockpit.Bind(Clip);
        // Cache only the two exact seated, level-crank poses. Steering is
        // applied AFTER this copy, so a held crank never freezes the arms.
        for (int32 Slot=0;Slot<2;++Slot)
        {
            Rest[Slot].SetNumUninitialized(int32(Clip.Verts-Clip.Front));
            Clip.Evaluate(.25+.5*Slot,0.,0.f,0.f,
                [this,Slot](uint32 I,const FDrivMotion::FPoint& V)
                {
                    if (I>=Clip.Front) Rest[Slot][int32(I-Clip.Front)]=V;
                });
        }
        const FColor Team[]={
            FColor(253,85,27), FColor(18,170,186), FColor(246,189,54),
            FColor(215,218,238), FColor(232,50,85), FColor(46,93,205),
            FColor(251,138,77), FColor(39,183,116), FColor(162,87,211),
            FColor(245,237,219), FColor(37,158,251)};
        const int32 Shirt=int32(Clip.Shirt);
        for (int32 J=0; J<2; ++J)
        {
            const int32 N=J ? int32(Clip.Verts)-Shirt : Shirt;
            Positions[J].SetNumUninitialized(N);
            Normals[J].SetNumUninitialized(N);
            UVs[J].SetNumZeroed(N);
            const int32 First=bOther?1:0, Last=bOther?Count:0;
            for (int32 K=First;K<=Last;++K) Kit[K][J].Reserve(N);
            for (int32 I=0;I<N;++I)
            {
                const uint8* C=Clip.RGB+3*(I+(J?Shirt:0));
                if (J) UVs[J][I]=FVector2D(FDrivMotion::Real(Clip.UV+8*I),FDrivMotion::Real(Clip.UV+8*I+4));
                const FColor Original(C[0],C[1],C[2],255);
                const bool bAccent=bOther && C[0]>125 && int32(C[0])>int32(C[1])*2 && C[1]<120 && C[2]<92;
                for (int32 K=First;K<=Last;++K)
                {
                    FColor Shade=Original;
                    if (bAccent)
                    {
                        auto Tint=[C](uint8 Channel){return uint8((int32(Channel)*C[0]+127)/255);};
                        Shade=FColor(Tint(Team[K].R),Tint(Team[K].G),Tint(Team[K].B),255);
                    }
                    Kit[K][J].Add(Shade);
                }
            }
        }
        for (int32 I=0;I<int32(Clip.Indices);++I)
        {
            const int32 J=I>=int32(Clip.Split)?1:0;
            Indices[J].Add(int32(Clip.Index(I))-(J?Shirt:0));
        }
        if (bVerifiedLayout)
        {
            if (!bOther) Style.Read();
            RoadBike.Bind(Clip,bOther,Positions[0],Normals[0],UVs[0],Kit,Indices[0],Style.Bike);
            Anatomy.Bind(Clip);
        }
        if(bVerifiedLayout && !bOther && Clip.Verts==23563)
        {
            RoadBike.Pose(0.,Positions[0],Normals[0]);
            Style.Bind(Clip,Positions,Normals,UVs,Kit[0],Indices);
        }
        else Style.Enabled=false;
        return true;
    }
    void Sample(double Cycle, double Travel, float Stand, float Steer,
                const FDrivBodyDrive* Drive=nullptr,int32 RiderIndex=0)
    {
        const auto Write=[this](uint32 I,const FDrivMotion::FPoint& V)
        {
            const int32 J=I>=Clip.Shirt ? 1 : 0;
            const int32 L=int32(I)-(J?int32(Clip.Shirt):0);
            Positions[J][L]=FVector(V.X,V.Y,V.Z);
            Normals[J][L]=FVector(V.NX,V.NY,V.NZ);
        };
        const bool Level=Stand==0.f && (Cycle==.25 || Cycle==.75);
        Clip.Evaluate(Cycle,Travel,Stand,Steer,Write,Level);
        if (Level)
        {
            const auto& Pose=Rest[Cycle==.25?0:1];
            for (uint32 I=Clip.Front;I<Clip.Verts;++I) Write(I,Pose[int32(I-Clip.Front)]);
        }
        RoadBike.Pose(Cycle,Positions[0],Normals[0],Travel,Steer);
        Style.Fit(Positions);
        if (Drive) Anatomy.Apply(*Drive,Cycle,Stand,RiderIndex,Positions,Normals);
        // Pin Allan's sleeve trim after steering has moved his elbows and wrists.
        const bool FitSleeves=Style.Enabled && Style.Persona==1;
        if(FitSleeves) Cockpit.Steer(Steer,Positions[0],Normals[0]);
        Style.SetStroke(Cycle,Drive ? Drive->Press : 0.,Stand);
        Style.ApplyKnit(Positions,Normals);
        if(!FitSleeves) Cockpit.Steer(Steer,Positions[0],Normals[0]);
    }
};

namespace DrivSpin
{
    using DrivFormation::Gap;
    using DrivFormation::Offset;
}


