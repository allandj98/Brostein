#pragma once
#include "CoreMinimal.h"
#include "DrivEffort.h"
#include "DrivMotion.h"
#include <vector>

// Additive race posture on the verified DRV2 rig, in centimetres. Fit and
// cadence have already been applied. Steering IK runs afterwards. No wheel,
// shoe, glove, pelvis or leg vertex is touched by this pass.
struct FDrivAnatomy
{
private:
    static double Dot(const FVector& A,const FVector& B) { return FVector::DotProduct(A,B); }
    static double Ease(double T) { T=std::clamp(T,0.,1.); return T*T*(3.-2.*T); }
    static FVector Lerp(const FVector& A,const FVector& B,double T) { return A+(B-A)*T; }

    struct FRotation
    {
        FVector X,Y,Z;
        FVector Rotate(const FVector& A) const {return X*A.X+Y*A.Y+Z*A.Z;}
        static FRotation Spine(double Lean,double Pitch,double Twist)
        {
            const double C=std::cos(Lean),S=std::sin(Lean),D=std::cos(Pitch),T=std::sin(Pitch);
            const double A=std::cos(Twist),B=std::sin(Twist);
            return {{A*D,B*D,-T},{A*T*S-B*C,B*T*S+A*C,D*S},{A*T*C+B*S,B*T*C-A*S,D*C}};
        }
        // Shortest arc between the sampled bone and its fitted axis.
        static FRotation Align(FVector A,FVector B)
        {
            A=A.GetSafeNormal(); B=B.GetSafeNormal();
            const FVector U=FVector::CrossProduct(A,B);
            const double D=1./std::max(.0001,1.+Dot(A,B));
            auto R=[&](const FVector& V){
                const FVector W=FVector::CrossProduct(U,V);
                return V+W+FVector::CrossProduct(U,W)*D;
            };
            return {R(FVector::ForwardVector),R(FVector::RightVector),R(FVector::UpVector)};
        }
    };
    struct FRing
    {
        int32 Id[32]{};
        int32 Count=0;
        FVector Mid(const TArray<FVector>& P) const
        {
            FVector V=FVector::ZeroVector;
            for(int32 K=0;K<Count;++K)V=V+P[Id[K]];
            return V*(1./Count);
        }
    };
    struct FArm
    {
        FRing Row[33];
        int32 Shoulder=0, Elbow=0, Wrist=0;
        void Adjust(TArray<FVector>& P,TArray<FVector>& N,const FRotation& Upper,
                    const FVector& Origin,const FVector& Delta) const
        {
            const FVector A=Row[Shoulder].Mid(P),E=Row[Elbow].Mid(P),W=Row[Wrist].Mid(P);
            const FVector M=Origin+Upper.Rotate(A-Origin)+Delta;
            const FVector Arm=E-A,Forearm=W-E;
            // Sphere intersection with the original elbow guiding the pole.
            const FVector Axis=W-M;
            const double Length2=std::max(.01,Dot(Axis,Axis));
            const FVector Line=Axis*((Length2+Dot(Arm,Arm)-Dot(Forearm,Forearm))/(2.*Length2));
            const FVector Guide=Arm+(A-M)*.55;
            const FVector Pole=Guide-Axis*(Dot(Axis,Guide)/Length2);
            const double Radius2=std::max(0.,Dot(Arm,Arm)-Dot(Line,Line));
            const FVector Joint=M+Line+Pole*std::sqrt(Radius2/std::max(.0001,Dot(Pole,Pole)));
            const FRotation UpperArm=FRotation::Align(Arm,Joint-M);
            const FRotation LowerArm=FRotation::Align(Forearm,W-Joint);
            for(int32 R=0;R<Wrist;++R)
            {
                const double ShoulderW=1.-Ease((R-Shoulder+2.)/4.);
                const double WristW=Ease((R-Wrist+5.)/4.);
                const double ForeW=Ease((R-Elbow+2.)/4.);
                for(int32 K=0;K<Row[R].Count;++K)
                {
                    const int32 I=Row[R].Id[K];
                    const FVector V=P[I],Q=N[I];
                    FVector Target=Lerp(M+UpperArm.Rotate(V-A),W+LowerArm.Rotate(V-W),ForeW);
                    FVector Normal=Lerp(UpperArm.Rotate(Q),LowerArm.Rotate(Q),ForeW);
                    if (ShoulderW>0.)
                    {
                        Target=Lerp(Target,Origin+Upper.Rotate(V-Origin)+Delta,ShoulderW);
                        Normal=Lerp(Normal,Upper.Rotate(Q),ShoulderW);
                    }
                    P[I]=Lerp(Target,V,WristW);
                    N[I]=Lerp(Normal,Q,WristW).GetSafeNormal();
                }
            }
        }
    };
    FRing Waist,Collar;
    FArm Arms[2];
    struct FWeight { int32 I; double Follow; };
    std::vector<FWeight> Head,Torso;
public:
    void Bind(const FDrivMotion& Clip)
    {
        Torso.clear(); Head.clear();
        const bool Lite=Clip.Verts==6164;
        auto Ring=[&](int32 Start,int32 Count,int32 R,int32 Last,int32 Bias)
        {
            FRing Out; Out.Count=Count;
            for(int32 K=0;K<Count;++K)
                Out.Id[K]=int32(Clip.Index(Start+6*(Count*std::min(R,Last-1)+K)+(R==Last?2:0)))-Bias;
            return Out;
        };
        const int32 C=Lite?14:32,Last=Lite?13:22;
        Waist=Ring(int32(Clip.Split),C,0,Last,int32(Clip.Shirt));
        Collar=Ring(int32(Clip.Split),C,Last,Last,int32(Clip.Shirt));
        for(int32 I=0;I<int32(Clip.Verts-Clip.Shirt);++I)
        {
            const double Rise=1.-FDrivMotion::Real(Clip.UV+8*I+4);
            Torso.push_back({I,Ease(Rise/.61)});
        }
        for(int32 Side=0;Side<2;++Side)
        {
            const int32 First=Lite?26196+2532*Side:102054+10938*Side;
            FArm& Limb=Arms[Side];
            Limb.Shoulder=Lite?2:4; Limb.Elbow=Lite?11:21; Limb.Wrist=Lite?18:32;
            for(int32 R=0;R<=Limb.Wrist;++R)
                Limb.Row[R]=Ring(First,Lite?9:18,R,Limb.Wrist,0);
        }
        std::vector<bool> Visited(Clip.Shirt,false);
        auto Region=[&](int32 Begin,int32 End,bool Neck)
        {
            for(int32 F=Begin;F<End;++F)
            {
                const int32 I=int32(Clip.Index(F));
                if(Visited[I])continue;
                Visited[I]=true;
                const double X=.01*FDrivMotion::Coord(Clip.Samples+9*I);
                Head.push_back({I,Neck?Ease((X-25.)/13.):1.});
            }
        };
        Region(Lite?14160:55050,Lite?21798:86898,false);
        Region(Lite?24774:96450,Lite?24936:96774,true);
    }
    void Apply(const FDrivBodyDrive& Drive,double Cycle,float Stand,int32 RiderIndex,
               TArray<FVector>* P,TArray<FVector>* N) const
    {
        if(Torso.empty())return;
        constexpr double Tau=6.283185307179586;
        const double Inhale=std::sin(Drive.Phase+2.13*RiderIndex);
        const double Tension=Drive.Press;
        const double Stroke=std::sin(Tau*Cycle-.59)*Tension;
        const double Squat=4.*Stand*(1.-Stand);
        const double Tuck=Drive.Tuck*(1.-Stand);
        const double Breathing=Inhale*(.19+.39*Drive.Strain);
        const double Lift=Breathing-.23*std::cos(2.*Tau*Cycle-.74)*Tension;
        // Close the hip angle when accelerating, fold into the wind on a
        // descent and send weight towards the bars before leaving the seat.
        // Carry the shoulders over the hoods on a loaded standing stroke.
        // Anticipate peak pedal force so the outside arm stays supple even
        // at the top of the shoulder rise. Ease off as crank torque drops.
        const double PressWave=std::sin(Tau*Cycle-.33);
        const double Brace=Stand*Tension*(.44+.56*PressWave*PressWave);
        // Relax the shoulders at touring pace, narrow the frontal area
        // at threshold and load alternate shoulders in an all-out effort.
        const double Reach=RiderIndex?0.:Drive.ReachBottle;
        const double LookBack=RiderIndex?0.:Drive.Glance;
        // Relative load supplements absolute power. A rider on the hoods of a TT
        // bike folds deeper, the gravel rider stays a little higher. The whole
        // shift is resolved before arm IK so wrist and glove anchors stay fixed.
        const double Work=RiderIndex?0.:.58*Ease((Drive.RelativeLoad()-1.85)/2.65)
            +.42*Ease((Drive.RidingWatts-170.)/215.);
        const double Sprint=RiderIndex?0.:.49*Ease((Drive.RelativeLoad()-5.8)/4.3)
            +.51*Ease((Drive.RidingWatts-510.)/390.);
        const double Aero=RiderIndex?0.:Drive.Aero;
        const double Seated=1.-Stand;
        const double Descent=Drive.Descent*Seated;
        const double InBend=Ease((std::abs(Drive.Bank)-.06)/.31);
        const double Pitch=std::clamp(.146*Tuck+.038*Tension+.060*Squat+.031*Brace
            +(.053*Work+.088*Aero-.033*Drive.Gravel-.022*Drive.Climb)*Seated
            +.128*Sprint+.109*Descent+.17*Reach,-.012,.337);
        const double Roll=Stroke*(.020+.041*Stand+.027*Sprint)-Drive.Bank*.067*InBend;
        const double Twist=Stroke*(.020+.022*Stand+.014*Sprint)+.16*Drive.Look-.115*LookBack;
        const FRotation Spine=FRotation::Spine(Roll,Pitch,Twist);
        const FVector Origin=Waist.Mid(P[1]),Neck=Collar.Mid(P[1]);
        const FVector Shift(.84*Squat+.52*Brace+.95*Drive.Climb-.74*Descent,
            -(.61+.67*Sprint)*Stroke+Drive.Bank*2.1*InBend,
            Lift-4.1*Reach-.42*Descent-.33*Sprint*std::cos(Tau*Cycle*2.-.41));
        const FVector Base=Origin+Spine.Rotate(Neck-Origin)+Shift;
        // The eyes follow the exit of a corner. The helmet counters the
        // bicycle bank and the pitch of the trunk to stabilise the horizon.
        const FRotation View=FRotation::Spine(.52*Drive.Bank-.27*Roll,
            .38*Pitch+.019*Inhale*Drive.Strain,Drive.Look+.16*Twist-.95*LookBack);
        for (const FArm& A:Arms) A.Adjust(P[0],N[0],Spine,Origin,Shift);
        for(const FWeight& H:Head)
        {
            const FVector V=P[0][H.I]-Neck,Q=N[0][H.I];
            if(H.Follow==1.)
            {
                P[0][H.I]=Base+View.Rotate(V);
                N[0][H.I]=View.Rotate(Q);
            }
            else
            {
                P[0][H.I]=Base+Lerp(Spine.Rotate(V),View.Rotate(V),H.Follow);
                N[0][H.I]=Lerp(Spine.Rotate(Q),View.Rotate(Q),H.Follow).GetSafeNormal();
            }
        }
        for(const FWeight& H:Torso)
        {
            const FVector V=P[1][H.I],Q=N[1][H.I];
            const double Expansion=H.Follow*(1.-H.Follow)*Breathing*1.2;
            P[1][H.I]=Lerp(V,Origin+Spine.Rotate(V-Origin)+Shift,H.Follow)+Q*Expansion;
            N[1][H.I]=Lerp(Q,Spine.Rotate(Q),H.Follow).GetSafeNormal();
        }
    }
};
