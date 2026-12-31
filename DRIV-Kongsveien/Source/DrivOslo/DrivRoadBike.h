#pragma once
#include "CoreMinimal.h"
#include "DrivMotion.h"
#include <vector>
#include <algorithm>
#include <cmath>

// DRV2 stores indexed, pre-posed surfaces. Resolve the original strip layout
// once, after FDrivCockpit has checked its signature. Keep tyre contact,
// pedal anchors, steering input and all rider skinning independent of paint.
struct FDrivRoadBike
{
private:
    struct FPatch { int32 Vertex; FVector Position, Normal; };
    std::vector<FPatch> Static, Spider, Cassette, Wheels[2], Chain[2], Caliper, Extensions;
    FVector ChainStep[2];
    int32 HardwareStart=0,HardwareEnd=0;
    // Centimetres in the DRV2 frame. Each family uses the same contact points
    // for the hands, saddle, pedals and road.
    struct FFrame
    {
        double StayRise, Slope, TopDepth, ForkDepth, Bow, SeatDepth;
        double RearDepth, FrontDepth, TyreWidth;
    };
    static constexpr FFrame Profiles[]={
        { 1.1, 1.2,.76, .81,.73,.79, 4.5,4.5,2.8}, // Road
        { 2.4, 3.7,.82, .92,1.8,.86, 3.0,3.0,4.2}, // Gravel
        {-3.8,-1.1,.98,1.17,.85,1.1, 8.5,6.8,2.8}  // Time trial
    };
    static FVector Centre() { return FVector(-10.5,0.,27.2); }

    // Extra metal parts occupy the existing opaque section. Indexed rings
    // share their edges, with no additional material, tick or draw call.
    void Hardware(TArray<FVector>& P,TArray<FVector>& N,TArray<FVector2D>& UV,
                  TArray<FColor>& Paint,TArray<int32>& Faces,int32 Model)
    {
        const bool TimeTrial=Model==2;
        const FColor Machined(167,178,188),Brushed(99,112,122),Graphite(44,49,58), Black(22,25,31);
        const FVector Axle(-51.4,0.,34.), Crank=Centre(), Y=FVector::RightVector;
        auto Vertex=[&](FVector Point,FVector Normal,FColor Shade)
        {
            N.Add(Normal);
            UV.Add(FVector2D(0.,0.));
            Paint.Add(Shade);
            return P.Add(Point);
        };
        auto Tri=[&](int32 A,int32 B,int32 C)
        { Faces.Add(A); Faces.Add(C); Faces.Add(B); };
        auto Disc=[&](FVector Hub,double Inside,double Outside,int32 Count,
                      FColor Shade,double ToothHeight=0.)
        {
            const int32 Start=P.Num();
            for (int32 J=0;J<Count;++J)
            {
                const double A=6.283185307179586*J/Count;
                const FVector V(std::cos(A),0.,std::sin(A));
                Vertex(Hub+V*Inside,Y,Shade);
                Vertex(Hub+V*(Outside+((J&1) ? ToothHeight:0.)),Y,Shade);
            }
            for (int32 J=0;J<Count;++J)
            {
                const int32 A=Start+2*J,B=Start+2*((J+1)%Count);
                Tri(A,B,B+1);
                Tri(A,B+1,A+1);
            }
        };
        auto Link=[&](FVector A,FVector B,double R0,double R1,FColor Shade)
        {
            constexpr int32 Sides=8;
            const FVector Axis=(B-A).GetSafeNormal();
            const FVector U=FVector::CrossProduct(Axis,FMath::Abs(Axis.Y)>.95 ?
                FVector::UpVector:Y).GetSafeNormal();
            const FVector V=FVector::CrossProduct(Axis,U);
            const int32 Start=P.Num();
            for(int32 J=0;J<Sides;++J)
            {
                const double Angle=6.283185307179586*J/Sides;
                const FVector Radial=U*std::cos(Angle)+V*std::sin(Angle);
                Vertex(A+Radial*R0,Radial,Shade);
                Vertex(B+Radial*R1,Radial,Shade);
            }
            for(int32 J=0;J<Sides;++J)
            {
                const int32 I=Start+J*2,K=Start+((J+1)%Sides)*2;
                Tri(I,K,K+1);Tri(I,K+1,I+1);
                if(J>0 && J<Sides-1){Tri(Start,K,I);Tri(Start+1,I+1,K+1);}
            }
        };
        auto Remember=[&](int32 Begin,std::vector<FPatch>& Parts)
        {
            Parts.reserve(P.Num()-Begin);
            for (int32 I=Begin;I<P.Num();++I) Parts.push_back({I,P[I],N[I]});
        };
        if(TimeTrial)
        {
            // Clip-on extensions keep the brake hoods available to the rider.
            // Both cuffs and grips turn about the headset, not the front axle.
            const int32 Begin=P.Num();
            for(double Side:{-1.,1.})
            {
                const FVector Mount(47.6,7.9*Side,85.1),Pad(43.,9.6*Side,90.1);
                const FVector Root(47.6,7.9*Side,88.9),Bend(65.,4.6*Side,91.8),Tip(70.,4.*Side,98.);
                Link(Mount,Root,1.64,1.24,Graphite);
                Link(Pad-FVector::UpVector,Root,1.08,1.05,Black);
                Link(Root,Bend,1.12,1.03,Black);
                Link(Bend,Tip,1.25,1.19,Graphite);
                Link(Tip,Tip+(Tip-Bend)*.094,1.19,1.12,FColor(196,252,123));
                // Shallow oval forearm pads, with the long axis parallel to travel.
                const int32 FirstPad=P.Num();
                Link(Pad-FVector::UpVector*.7,Pad+FVector::UpVector*.7,3.85,3.63,Black);
                for(int32 K=FirstPad;K<P.Num();++K)
                {
                    P[K].X=Pad.X+(P[K].X-Pad.X)*1.34;
                    N[K].X/=1.34;
                    N[K]=N[K].GetSafeNormal();
                }
            }
            Remember(Begin,Extensions);
        }
        // Left-side brake carriers, rotor slots, through-axles and hydraulic
        // calipers. The rotor spins with its wheel. The caliper only steers.
        for(int32 J=0;J<2;++J)
        {
            const FVector Hub(J ? 51.4:-51.4,0.,34.);
            const FVector Brake=Hub-Y*4.20;
            const int32 Start=P.Num();
            Link(Brake+Y*.4,Brake-Y*.24,1.97,1.84,Graphite);
            Link(Brake-Y*.24,Brake-Y*.37,1.13,.99,Brushed);
            for(int32 Arm=0;Arm<6;++Arm)
            {
                const double A=6.283185307179586*Arm/6.;
                const FVector Radial(std::cos(A),0.,std::sin(A));
                const FVector Tangent(-Radial.Z,0.,Radial.X);
                Link(Brake+Radial*1.6,Brake+Radial*5.85+Tangent*1.2,.45,.30,Graphite);
                const FVector Rivet=Brake+Radial*5.85+Tangent*1.2;
                Link(Rivet+Y*.36,Rivet-Y*.41,.22,.23,Machined);
                for(double Slot:{-.23,.16})
                {
                    const double B=A+Slot;
                    const FVector V(std::cos(B),0.,std::sin(B));
                    const FVector CentreSlot=Brake+V*6.61-Y*.052;
                    const FVector Cut(-V.Z*.55,0.,V.X*.55);
                    Link(CentreSlot-Cut,CentreSlot+Cut,.13,.13,Graphite);
                }
            }
            #include "DrivWheelDetail.inl"
            if(TimeTrial && J==0)
            {
                // Two slightly dished carbon panels meet the deep rear rim.
                // The valve mark rotates with the wheel even while coasting.
                constexpr int32 Sectors=88;
                for(double Side:{-1.,1.})
                {
                    const int32 First=P.Num();
                    for(int32 K=0;K<Sectors;++K)
                    {
                        const double Angle=Side*6.283185307179586*K/Sectors;
                        const FVector Axis(std::cos(Angle),0.,std::sin(Angle));
                        const FVector Normal=(Axis*.102+Y*Side).GetSafeNormal();
                        const FColor Panel=K%22<2 ? FColor(89,80,165,160) : K%22==3 ? FColor(149,183,108,160) : FColor(28,29,43,160);
                        Vertex(Hub+Y*(Side*2.65)+Axis*2.15,Normal,Panel);
                        Vertex(Hub+Y*(Side*.46)+Axis*23.5,Normal,K==0 ? FColor(96,88,232) : Panel);
                    }
                    for(int32 K=0;K<Sectors;++K)
                    {
                        const int32 A=First+K*2,B=First+((K+1)%Sectors)*2;
                        Tri(A,B,B+1);Tri(A,B+1,A+1);
                    }
                }
            }
            Remember(Start,Wheels[J]);
            const int32 ClampStart=P.Num();
            const FVector Side=J ? FVector(-.36,0.,.93):FVector(.986,0.,.166);
            const FVector Across(-Side.Z,0.,Side.X);
            const FVector Block=Brake+Side*7.18-Y*.35;
            Link(Block-Across*2.9,Block+Across*2.9,1.12,.96,Black);
            Link(Block-Side*.36-Across*1.54-Y*.7,Block+Across*1.67-Y*.79,.74,.53,Graphite);
            for(double Bolt:{-1.4,1.4})
            {
                const FVector Screw=Block+Across*Bolt;
                Link(Screw-Y*1.25,Screw-Y*1.56,.25,.225,Brushed);
            }
            if(J) Remember(ClampStart,Caliper);
        }
        // A stepped cassette with spaces behind each sprocket. Position the
        // derailleur parallelogram over the two existing guide pulley axes.
        const int32 CassetteStart=P.Num();
        constexpr int32 Teeth[]={30,27,24,21,19,17,16,15,14,13,12,11};
        for(int32 J=0; J<12; ++J)
        {
            const double Radius=.202*Teeth[J];
            Disc(Axle+Y*(2.78+.298*J),Radius-.94,Radius,2*Teeth[J],
                J%2 ? Brushed:Machined,.132);
        }
        for(int32 J=0;J<5;++J)
        {
            const double A=6.283185307179586*J/5.;
            const FVector D(std::cos(A),0.,std::sin(A));
            Link(Axle+Y*3.12+D*1.3,Axle+Y*3.0+D*5.4,.46,.51,Graphite);
        }
        Disc(Axle+Y*6.54,.44,2.25,22,Graphite);
        Disc(Axle+Y*6.61,.45,1.0,14,Machined);
        Remember(CassetteStart,Cassette);
        const FVector Upper(-55.4,0.,28.5),Lower(-50.8,0.,19.2);
        Link(Axle+Y*6.8,Upper+Y*6.83,1.17,1.35,Graphite);
        Link(Upper+Y*6.,Lower+Y*6.,.77,.49,Black);
        Link(Upper+Y*5.86,Upper+Y*7.68,1.62,1.21,Black);
        Disc(Upper+Y*7.71,.32,.71,12,Machined);
        Disc(Upper+Y*6.04,.24,1.77,20,Graphite);
        Disc(Lower+Y*6.1,.26,1.77,20,Graphite,.13);
        Disc(Lower+Y*6.16,.18,.59,12,Machined);
        Link(Upper+FVector(-1.2,1.4,1.1)+Y*5.4,Upper+FVector(.7,1.5,2.3)+Y*5.4,
             .92,.87,Black);
        // Chain plates travel one pitch per tooth. Phase depends on crank
        // position, so the chain stops when the freehub is coasting.
        for(int32 J=0;J<2;++J)
        {
            const FVector From=J ? FVector(-10.2,5.63,16.68):FVector(-51.1,5.63,36.6);
            const FVector To=J ? FVector(-51.1,5.63,17.47):FVector(-10.2,5.63,37.7);
            const int32 Begin=P.Num();
            ChainStep[J]=(To-From)*(1./32.);
            for(int32 K=0;K<32;++K)
            {
                const FVector A=From+ChainStep[J]*K;
                Link(A-ChainStep[J]*.38,A+ChainStep[J]*.38,.17,.17,Machined);
            }
            Remember(Begin,Chain[J]);
        }
        // Carbon bottle cages follow the new frame and leave the valves clear.
        auto Cage=[&](FVector Base,FVector Along,FVector Back)
        {
            for (double S:{-1.,1.})
            {
                const FVector A=Base+Back*3.45+Y*(.85*S);
                const FVector B=Base+Along*5.2+Y*(3.47*S);
                const FVector C=Base+Along*11.7-Back*1.24+Y*(3.29*S);
                Link(A,B,.285,.325,Graphite);
                Link(B,C,.325,.29,Black);
                Link(C,Base+Along*12.25-Back*3.4,.29,.27,Black);
            }
        };
        const FVector D=FVector(49.2,0.,47.8).GetSafeNormal();
        const FVector U=FVector::CrossProduct(D,Y);
        Cage(Crank+D*22.1+U*7.26,D,-U);
        const FVector S=FVector(-.28,0.,.96);
        Cage(FVector(-8.55,0.,43.6),S,FVector(-.96,0.,-.28));

        // Register the rotating parts only. Their phase is the same value
        // passed to the crank sampler, including a stationary coasting pose.
        const int32 Moving=P.Num();
        Disc(Crank+Y*4.46,5.86,6.87,68,Graphite,.145);
        Disc(Crank+Y*5.65,7.46,10.14,104,Black);
        Disc(Crank+Y*5.72,9.88,10.40,104,Machined,.185);
        Disc(Crank+Y*5.9,.72,2.56,28,Graphite);
        Disc(Crank+Y*5.98,.32,1.17,18,Black);
        for(int32 J=0;J<5;++J)
        {
            const double A=6.283185307179586*J/5.;
            const FVector D0(std::cos(A),0.,std::sin(A));
            const FVector End=Crank+D0*7.65;
            Link(Crank+D0*2.08+Y*5.36,End+Y*5.28,.96,.57,Graphite);
            Disc(End+Y*5.80,.17,.376,8,Machined);
        }
        Remember(Moving,Spider);
    }

public:
    // The first 55,050 corners form the original bicycle. Additional bike
    // vertices follow the body, before any optional helmet and face meshes.
    // Filter by vertex range since avatar selection can remove body faces.
    static constexpr int32 OriginalBikeIndices=55050;
    bool CanPark(int32 Vertices,int32 Indices) const
    {
        return HardwareEnd>HardwareStart && Vertices>=HardwareEnd && Indices>=OriginalBikeIndices;
    }
    int32 ParkedIndices(TArray<uint32>& Faces) const
    {
        auto IsHardware=[&](uint32 I){return I>=uint32(HardwareStart) && I<uint32(HardwareEnd);};
        int32 Count=OriginalBikeIndices;
        for(int32 I=OriginalBikeIndices;I+2<Faces.Num();I+=3)
        {
            if(!IsHardware(Faces[I]) || !IsHardware(Faces[I+1]) || !IsHardware(Faces[I+2])) continue;
            for(int32 K=0;K<3;++K) Faces[Count++]=Faces[I+K];
        }
        return Count;
    }
    void Bind(const FDrivMotion& Clip,bool Other,TArray<FVector>& P,TArray<FVector>& N,
              TArray<FVector2D>& UV,TArray<FColor> Palettes[][2],TArray<int32>& Faces,int32 Model=0)
    {
        Static.clear(); Spider.clear(); Cassette.clear(); Caliper.clear(); Extensions.clear();
        HardwareStart=HardwareEnd=0;
        for(int32 J=0;J<2;++J){ Wheels[J].clear(); Chain[J].clear(); }
        if(Other || Model<0 || Model>=int32(UE_ARRAY_COUNT(Profiles))) Model=0;
        const FFrame& Fit=Profiles[Model];
        const bool Lite=Clip.Verts==6164;
        const FVector Crank=Centre(), Y=FVector::RightVector;
        const FVector Old=FVector(53.8,0.,38.6).GetSafeNormal();
        const FVector OldUp=FVector::CrossProduct(Old,Y);
        const FVector D=FVector(49.2,0.,47.8).GetSafeNormal();
        const FVector Up=FVector::CrossProduct(D,Y);
        const FColor Carbon(24,29,36),Ocean(8,53,74),Lagoon(22,170,187),
            Ice(229,252,248),Pearl(240,239,236);
        auto Dot=[](const FVector& A,const FVector& B){return FVector::DotProduct(A,B);};
        auto Rotate=[&](FVector V)
        { return D*Dot(V,Old)+Up*Dot(V,OldUp)+Y*V.Y; };
        std::vector<bool> Seen(Clip.Shirt,false);
        const int32 First=Other ? 1:0;
        auto Surface=[&](int32 Start,int32 End,auto Map)
        {
            for(int32 J=Start;J<End;++J)
            {
                const int32 I=Faces[J];
                if (Seen[I]) continue;
                Seen[I]=true;
                const auto* V=Clip.Samples+9*I;
                FVector A(FDrivMotion::Coord(V)*.01,FDrivMotion::Coord(V+2)*.01,
                          FDrivMotion::Coord(V+4)*.01);
                FVector B(FDrivMotion::Normal(V+6),FDrivMotion::Normal(V+7),
                          FDrivMotion::Normal(V+8));
                FColor C=Palettes[First][0][I];
                Map(A,B,C);
                Static.push_back({I,A,B.GetSafeNormal()});
                if (!Other) Palettes[0][0][I]=C;
            }
        };
        auto Tube=[&](FVector& A,FVector& B,FColor& C)
        {
            const double X=Dot(A-Crank,Old);
            const double H=Dot(A-Crank,OldUp);
            A=Crank+D*(X*1.0359)+Up*(H*.822)+Y*(A.Y*.936);
            B=Rotate(B)+Up*(.17*Dot(B,OldUp));
            C=X<11. ? Carbon:(X<19. ? Lagoon:(X<20.9 ? Ice:(X<48.5 ? Ocean:Lagoon)));
        };
        Surface(Lite?7320:33348,Lite?7740:34188,Tube);
        if(!Lite)
        {
            // Replace only the two raised badges. These 576 vertices are private
            // to their 1,728 indices in the verified full-size DRV2 mesh.
            #include "BrosteinFoil.inl"
            int32 FoilIds[576],FoilCount=0;
            for(int32 K=50070;K<51798;++K){
                const int32 I=Faces[K];
                if(!Seen[I]){
                    Seen[I]=true;
                    if(FoilCount<576)FoilIds[FoilCount]=I;
                    ++FoilCount;
                }
            }
            if(FoilCount==576){
                int32 VertexCursor=0,FaceCursor=50070;
                for(double Side:{-1.,1.}){
                    auto FoilPoint=[&](double X,double Row){
                        const int32 I=FoilIds[VertexCursor++];
                        const double H=(50.-Row)*.035;
                        const double L=36.70+Side*((X-293.)*.035+.249328*H);
                        // The flanks are flat to +/-0.8 cm, then a sloping facet.
                        // Interpolate actual lateral radii across rings 6 and 7.
                        const double W=2.284-.094*(L-23.39)/26.68;
                        const double Slope=std::max(0.,std::abs(H)-.79);
                        const double Offset=W-.311*Slope+.159;
                        const FVector Point=Crank+D*L+Up*H+Y*(Side*Offset);
                        const FVector Normal=(Y*Side+Up*std::clamp(H*.194,-.311,.311)+D*.00352).GetSafeNormal();
                        Static.push_back({I,Point,Normal});
                        if(!Other)Palettes[0][0][I]=Pearl;
                        return I;
                    };
                    for(const auto& Glyph:BrosteinFoil){
                        const int32 A=FoilPoint(Glyph.L,Glyph.T),B=FoilPoint(Glyph.R,Glyph.T);
                        const int32 C=FoilPoint(Glyph.A,Glyph.U),E=FoilPoint(Glyph.B,Glyph.U);
                        // Two-sided foil keeps the original frame index count,
                        // including the boundary used for parked bicycles.
                        for(int32 I:{A,C,B,B,C,E,A,B,C,B,E,C})Faces[FaceCursor++]=I;
                    }
                }
            }

            Surface(46476,46524,[&](FVector& A,FVector& B,FColor& C)
            {
                const FVector V=A-FVector(17.01,0.,47.82);
                A=Crank+D*31.9+Up*3.12+Rotate(V)*.48;
                B=Rotate(B);
                C=Carbon;
            });
            Surface(46524,47760,[&](FVector& A,FVector& B,FColor&)
            {
                const FVector V=A-FVector(1.26,0.,41.82);
                A=Crank+D*22.1+Up*7.26+Rotate(V);
                B=Rotate(B);
            });
            Surface(47760,49044,[](FVector& A,FVector&,FColor&){ A.X+=.45; A.Z+=.07; });
        }
        // Raise and set back the fork crown. The old 34 cm front wheel
        // passed through the lower head tube and a portion of the down tube.
        Surface(Lite?8118:34944,Lite?8244:35196,[&](FVector& A,FVector&,FColor& C)
        {
            const double T=FMath::Clamp((82.6-A.Z)/16.8,0.,1.);
            A.Z+=T*5.85;
            A.X-=T*3.36;
            C=T>.84 ? Lagoon : Ice;
        });
        Surface(Lite?7740:34188,Lite?7992:34692,[&](FVector& A,FVector& B,FColor& C)
        {
            const double X0=-10.5-(A.Z-27.2)*.29;
            // Blend into the fixed bottom bracket and seatpost.
            const double Body=FMath::Clamp((A.Z-42.)*.068,0.,1.)*FMath::Clamp((92.-A.Z)*.08,0.,1.);
            const double Width=.843+(Fit.SeatDepth-.843)*Body;
            A.X=X0+(A.X-X0)*Width;
            B.X/=Width; B.Y/=.865;
            A.Y*=.865;
            C=A.Z>79.1 ? Carbon:(A.Z>69.1 ? Lagoon:Ocean);
        });
        Surface(Lite?7992:34692,Lite?8118:34944,[&](FVector& A,FVector& B,FColor& C)
        {
            const double AxisZ=78.2+(A.X+25.5)*.041;
            const double Back=FMath::Clamp(1.-(A.X+25.5)/63.,0.,1.);
            A.Z=AxisZ+(A.Z-AxisZ)*Fit.TopDepth-Fit.Slope*Back;
            A.X+=Fit.Slope*.29*Back;
            B.Z/=Fit.TopDepth;
            B.X-=B.Z*((1.-Fit.TopDepth)*.041+Fit.Slope/63.);
            C=A.X<0. ? Lagoon : Ice;
        });
        for(int32 J=0;J<2;++J)
        {
            const double Sign=J ? 1.:-1.;
            const int32 Fork=Lite?8628+612*J:36282+1296*J;
            const int32 Stay=Lite?8412+612*J:35868+1296*J;
            Surface(Stay,Fork,[&](FVector& A,FVector&,FColor& C)
            {
                const double T=FMath::Clamp((A.Z-35.)/35.5,0.,1.);
                const double Rise=T*Fit.StayRise;
                A.Z+=Rise;
                A.X-=.29*Rise;
                A.Y+=Sign*.69*std::sin(T*3.141592653589793);
                A.Y*=1.-.36*FMath::Clamp((T-.84)/.16,0.,1.);
                C=A.Z>59. ? Lagoon:(A.Z>40. ? Ocean:Carbon);
            });
            Surface(Fork,Fork+(Lite?126:252),[&](FVector& A,FVector& B,FColor& C)
            {
                const double T=FMath::Clamp((A.Z-34.)/31.9,0.,1.);
                const double AxisX=51.4-8.10*T;
                A.X=AxisX+(A.X-AxisX)*Fit.ForkDepth-3.36*T;
                B.X/=Fit.ForkDepth;
                A.Z+=5.87*T;
                A.Y+=Sign*(1.1*T+Fit.Bow*std::sin(T*3.141592653589793));
                C=T>.84 ? Lagoon:(T>.53 ? Ocean:Carbon);
            });
        }
        // Flush rear safety lamp in place of the round protruding lens.
        Surface(Lite?9972:39132,Lite?10260:39996,[](FVector& A,FVector&,FColor& C)
        {
            A.X=-31.1+(A.X+31.1)*.81;
            A.Y*=.63;
            A.Z=93.6+(A.Z-93.6)*1.13;
            if (C.R>180) C=FColor(233,41,26);
        });
        if(!Other && !Lite)
        {
            auto Shade=[&](int32 Begin,int32 End,FColor Swatch)
            { for(int32 I=Begin;I<End;++I) Palettes[0][0][Faces[I]]=Swatch; };
            // Calm the original billboard-like sidewall markings, retain the
            // rolling visual reference of the wheel's three unequal stripes.
            for(int32 I:{0,16674})
            {
                Shade(I+2112,I+3168,FColor(155,114,77));
                Shade(I+8448,I+9504,FColor(155,114,77));
                Shade(I+14772,I+16644,FColor(80,87,94));
            }
            Shade(42336,42504,FColor(51,56,61));
            Shade(44484,44652,FColor(51,56,61));
            Shade(46860,47028,Lagoon);
            Shade(48144,48312,Ice);
            // Recess the original smooth cassette behind the new cogs.
            Surface(49044,49716,[](FVector& A,FVector&,FColor&)
            {
                A.X=-51.4+(A.X+51.4)*.68;
                A.Z=34.+(A.Z-34.)*.68;
            });
            // Fit the two straight chain spans to the 52 x 13 chain line.
            Surface(49980,50010,[](FVector& A,FVector&,FColor&)
            {
                A.Z+=-.90+2.10*FMath::Clamp((A.X+51.1)/40.9,0.,1.); A.Y=5.4+(A.Y-5.)*.54;
            });
            Surface(50010,50040,[](FVector& A,FVector&,FColor&)
            {
                A.Z+=-1.83+.91*FMath::Clamp((A.X+51.1)/40.9,0.,1.); A.Y=5.4+(A.Y-5.)*.54;
            });
            Surface(50040,50070,[](FVector& A,FVector&,FColor&)
            {
                A.Y=5.4+(A.Y-5.)*.57;
                A.Z-=.84*FMath::Clamp((30.-A.Z)/10.,0.,1.);
            });
            HardwareStart=P.Num();
            Hardware(P,N,UV,Palettes[0][0],Faces,Model);
            HardwareEnd=P.Num();
            // Fit the wheel in local space once, before steering and rolling.
            // More tyre width leaves the 34 cm rolling radius unchanged.
            for(int32 I=0;I<int32(Clip.Front);++I)
            {
                const int32 Front=I>=int32(Clip.Rear) ? 1 : 0;
                const FVector Hub(Front ? 51.4 : -51.4,0.,34.);
                const auto* V=Clip.Samples+9*I;
                FVector R=FVector(FDrivMotion::Coord(V),FDrivMotion::Coord(V+2),FDrivMotion::Coord(V+4))*.01-Hub;
                const double Radius=std::sqrt(R.X*R.X+R.Z*R.Z);
                if(Radius<=22.) continue;
                FVector Normal(FDrivMotion::Normal(V+6),FDrivMotion::Normal(V+7),FDrivMotion::Normal(V+8));
                if(Radius<31.5)
                {
                    const double Depth=Front ? Fit.FrontDepth : Fit.RearDepth;
                    const double Scale=1.+(5.-Depth)*FMath::Clamp((31.5-Radius)/5.,0.,1.)/Radius;
                    R.X*=Scale;R.Z*=Scale;
                }
                else if(Fit.TyreWidth>2.8)
                {
                    const double Width=1.+(Fit.TyreWidth/2.8-1.)*FMath::Clamp((Radius-31.5)/1.2,0.,1.);
                    R.Y*=Width; Normal.Y/=Width;
                }
                else continue;
                Wheels[Front].push_back({I,Hub+R,Normal.GetSafeNormal()});
            }
        }
    }

    void Pose(double Cycle,TArray<FVector>& P,TArray<FVector>& N,double Travel=0.,float Steer=0.f) const
    {
        for (const auto& V:Static) { P[V.Vertex]=V.Position;N[V.Vertex]=V.Normal; }
        if (Spider.empty()) return;
        constexpr double Tau=6.283185307179586;
        const double YawS=std::sin(Steer),YawC=std::cos(Steer);
        auto Turn=[&](const std::vector<FPatch>& Group,FVector Axis,double Angle,bool Front=false)
        {
            const double S=std::sin(Angle),C=std::cos(Angle);
            auto Spin=[&](const FVector& V)
            {
                const double X=C*V.X+S*V.Z;
                return FVector(Front ? YawC*X-YawS*V.Y:X,Front ? YawS*X+YawC*V.Y:V.Y,C*V.Z-S*V.X);
            };
            for(const auto& V:Group)
            {
                P[V.Vertex]=Axis+Spin(V.Position-Axis);
                N[V.Vertex]=Spin(V.Normal);
            }
        };
        const FVector Rear(-51.4,0.,34.),FrontHub(51.4,0.,34.);
        const double Rolling=std::fmod(Travel/.34,Tau);
        Turn(Spider,Centre(),Cycle*Tau);
        Turn(Cassette,Rear,Cycle*Tau*4.);
        Turn(Wheels[0],Rear,Rolling);
        Turn(Wheels[1],FrontHub,Rolling,true);
        Turn(Caliper,FrontHub,0.,true);
        Turn(Extensions,FVector(36.8,0.,0.),0.,true);
        const double Pitch=52.*Cycle-std::floor(52.*Cycle);
        for(int32 J=0;J<2;++J)
        {
            const FVector Shift=ChainStep[J]*Pitch;
            for(const auto& V:Chain[J]) P[V.Vertex]=V.Position+Shift;
        }
    }
};
