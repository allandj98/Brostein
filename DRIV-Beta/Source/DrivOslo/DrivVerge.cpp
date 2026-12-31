#include "DrivTraffic.h"
#include "DrivGameMode.h"
#include "DrivJunctions.h"
#include "DrivSupporters.inl"
#include "Gasbu.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "ProceduralMeshComponent.h"

UProceduralMeshComponent* DrivLocalVehicle(USceneComponent*,UMaterialInterface*,int32,int32);

namespace DrivVerge
{
using M=UProceduralMeshComponent;
using V=FVector;
using C=FColor;
const V Z=V::UpVector;
constexpr int32 Spans=14, Slots=7;
static C Ink(uint32 RGB,double K=1.)
{
    auto Channel=[&](int32 Shift){return uint8(FMath::Clamp(K*((RGB>>Shift)&255u),0.,255.));};
    return C(Channel(16),Channel(8),Channel(0));
}
static M* Part(ADrivPawn& P,UMaterialInterface* Material,bool Cast)
{
    M* Mesh=NewObject<M>(&P);
    Mesh->SetupAttachment(P.GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(Cast);
    Mesh->SetMaterial(0,Material);
    Mesh->RegisterComponent();
    return Mesh;
}

// Project the artwork onto the two end profiles of a surveyed 2 m span.
// Local distances are metres, world positions and heights are centimetres.
struct Strip
{
    V A,B,U,W;
    double Half,Next;
    bool Spain,Kop;
    V Point(double T,double D,double Lift=.59) const
    {
        auto Height=[&](double Width){
            if(Kop)return Kopparen::CrownCm(D,Width);
            const double X=FMath::Abs(D)*(Spain?3.68/Width:1.);
            return -2.8*FMath::Square(FMath::Min(X,3.35)/3.35)
                   -(Spain?2.352*FMath::Clamp((X-3.35)/.33,0.,1.):0.);
        };
        return FMath::Lerp(A+U*(D*100.)+Z*Height(Half),B+W*(D*100.)+Z*Height(Next),T)+Z*Lift;
    }
};

struct Surface
{
    TArray<V> Pos,N;
    TArray<int32> Id;
    TArray<FVector2D> UV,Params;
    TArray<FProcMeshTangent> Tangents;
    TArray<C> Colours;
    // Independent UV phase and smaller aggregate on fresh repairs. Project
    // from each facet origin to keep precision through the longest courses.
    void Face(V A,V B,V D,V E,C Colour,double Gloss=.0)
    {
        V Normal=V::CrossProduct(B-A,E-A).GetSafeNormal();
        if(Normal.IsNearlyZero())return;
        const bool Flip=Normal.Z<0.;
        if(Flip)Normal=-Normal;
        const V T=(B-A).GetSafeNormal();
        const V R=V::CrossProduct(Normal,T);
        const int32 K=Pos.Num();
        for(const V& Q:{A,B,D,E}){
            Pos.Add(Q);N.Add(Normal);Colours.Add(Colour);
            UV.Emplace(V::DotProduct(Q-A,T)/373.,V::DotProduct(Q-A,R)/373.);
            Params.Emplace(Gloss>.4?.35:1.,Gloss);
            Tangents.Emplace(T,false);
        }
        for(int32 J:{0,1,2,0,2,3})Id.Add(K+(Flip?J:(4-J)%4));
    }
    void Repair(const Strip& S,FRandomStream& Dice,double Width,bool City,bool Gravel,bool Tunnel,bool Parking,double Wet)
    {
        auto R=[&](){return double(Dice.FRand());};
        const double Side=R()>.28?1.:-1.;
        const double Draw=R(),D=Side*(.58+R()*FMath::Max(.05,Width-1.26));
        const double Dark=Tunnel?.74:1.-Wet*.21;
        auto Plate=[&](double T,double Y,double L,double H,double Lift,uint32 Tint){
            Face(S.Point(T-L,Y-H,Lift),S.Point(T+L,Y-H,Lift),S.Point(T+L,Y+H,Lift),S.Point(T-L,Y+H,Lift),Ink(Tint,Dark));
        };
        if(!Gravel && (City || Parking || Tunnel) && Draw<.092){
            // Paired slots in the catch basin with a cast rim.
            const double Y=(Width-.47)*Side;
            Plate(.54,Y,.158,.185,.68,0x74746e);
            Plate(.54,Y,.142,.166,.84,0x222629);
            for(int32 J=-4;J<=4;++J)Plate(.54+.030*J,Y,.006,.169,1.01,0x626564);
            Plate(.54,Y,.146,.012,1.16,0x535753);
        }else if(!Gravel && City && Draw>.966){
            const double Y=Side*.91;
            for(int32 J=0;J<20;++J){
                auto Arc=[&](int K,double Rad,double Lift){
                    const double Angle=K*UE_TWO_PI/20.;
                    return S.Point(.5+.5*Rad*FMath::Cos(Angle),Y+Rad*FMath::Sin(Angle),Lift);
                };
                Face(Arc(J,.34,.62),Arc(J+1,.34,.62),Arc(J+1,.28,.62),Arc(J,.28,.62),Ink(0x767771,Dark));
                Face(Arc(J,.28,.65),Arc(J+1,.28,.65),S.Point(.5,Y,.65),S.Point(.5,Y,.65),Ink(0x303334,Dark));
            }
            for(int J=-3;J<=3;++J)Plate(.5,Y+.068*J,.125-.005*J*J,.009,.81,0x525454);
        }else if(!Gravel && Draw>.12 && Draw<.205){
            const double H=.115+.26*R(), L=.19+.26*R();
            const double Tilt=.047*(R()-.5);
            auto Border=[&](double T,double Rho,double Lift){
                return S.Point(.5+L*T,D+Rho*H+Tilt*T,Lift);
            };
            Face(Border(-1,-1,.51),Border(1,-1,.51),Border(1,1,.51),Border(-1,1,.51),Ink(0x373938,Dark),.1);
            Face(Border(-.97,-.94,.66),Border(.97,-.94,.66),Border(.97,.94,.66),Border(-.97,.94,.66),
                 Ink(S.Spain?0x54534e:0x41454c,Dark*(.91+.16*R())),.04+.16*Wet);
        }else if(!Gravel && Draw>.34 && Draw<.51){
            double Last=D;
            const C Tar=Ink(0x303235,Dark*(.85+.27*R()));
            for(int32 J=0;J<12;++J){
                const double A=J*.078+.031,B=A+.078;
                const double K=Last+.123*(R()-.5)+.23*(D-Last);
                const double H=.008+.012*R();
                Face(S.Point(A,Last-H),S.Point(B,K-H),S.Point(B,K+H),S.Point(A,Last+H),Tar,.13);
                if(J==6)Face(S.Point(A,Last-.009),S.Point(A+.115,Last-.146),S.Point(A+.119,Last-.145),S.Point(A,Last+.009),Tar);
                Last=K;
            }
        }
        if(!Tunnel && Wet>.16 && Draw>.625 && Draw<.85){
            const double Y=Side*(Width-.54-.5*R());
            const double L=.17+.22*R(),H=.06+.17*R();
            const double Scale=FMath::SmoothStep(.14,.93,Wet);
            for(int J=0;J<14;++J){
                auto Edge=[&](int K){
                    const double T=UE_TWO_PI*K/14.;
                    const double Radius=(.79+.11*FMath::Sin(3.*T)+.09*FMath::Cos(5.*T+D))*Scale;
                    return S.Point(.5+L*Radius*FMath::Cos(T),Y+H*Radius*FMath::Sin(T),.61);
                };
                V O=S.Point(.5,Y,.61);
                Face(Edge(J),Edge(J+1),O,O,Ink(Gravel?0x685645:0x303c46,.97+.09*FMath::Sin(J*.78)),.62);
            }
        }
        // Stone chips on the very edge, with clusters deep into loose gravel.
        const int32 NChip=Gravel?37:(S.Spain?13:8);
        for(int32 J=0;J<NChip;++J){
            const double Y=(R()<.5?-1.:1.)*(Width-.09-R()*(Gravel?Width-.1:.33));
            const double T=.05+.89*R(), H=.006+R()*(Gravel?.036:.019);
            const V Tip=S.Point(T,Y+.82*H,.91);
            Face(S.Point(T-H*.56,Y-H),S.Point(T+H*.49,Y-H*.62),Tip,Tip,
                Ink(Gravel?0xab8c6b:S.Spain?0xac987a:0x7b7970,Dark*(.69+.51*R())));
        }
    }
};

struct Tufts
{
    TArray<V> Pos,N,Wind;
    TArray<int32> Id;
    TArray<C> Col;
    struct Tip {int32 Vertex;double Phase,Amplitude;};
    TArray<Tip> Tips;
    void Plant(V Ground,bool South,FRandomStream& Dice,double Weight)
    {
        auto R=[&](){return double(Dice.FRand());};
        const double Phase=Ground.X*.0021+Ground.Y*.0017;
        const bool Agave=South && R()<.12;
        const bool Flowers=!Agave && R()<.21;
        const uint32 Tint=Agave?0x66917b:South?(R()<.5?0xc9ae65:0x969441):(R()<.48?0x92ab49:0x699942);
        const double Size=(Agave?62.:19.+28.*R())*Weight,Angle=R()*6.28;
        const int32 Count=Agave?12:8;
        for(int32 J=0;J<Count;++J){
            const double A=Angle+J*2.39996,Q=double(J)/Count;
            const V U(FMath::Sin(A),FMath::Cos(A),0.),W=V::CrossProduct(Z,U);
            const V Foot=Ground+U*(Q*11.);
            const V Top=Foot+(Z*(1.24-Q*.61)+U*(.14+.75*Q))*Size;
            const V Cross=W*(Agave?6.2:1.18+.72*R());
            const int32 K=Pos.Num();
            Pos.Add(Foot-Cross);Pos.Add(Foot+Cross);Pos.Add(Top);
            const V Normal=(Z-U*.54).GetSafeNormal();
            N.Add(Normal);N.Add(Normal);N.Add(Z);
            Col.Add(Ink(Tint,.37));Col.Add(Ink(Tint,.54));Col.Add(Ink(Tint,.91+.27*R()));
            Id.Append({K,K+1,K+2});
            Tips.Add({K+2,Phase+.09*J,Size*(Agave?.018:.087)});
            if(Flowers && J%2==0){
                const uint32 Blossom=South?0xef87a0:J==4?0xffca32:0xfff8dc;
                const int32 B=Pos.Num();
                for(const V& Q0:{Top-3.5*U,Top+W*2.8,Top+3.5*U,Top-W*2.8}){
                    Tips.Add({Pos.Add(Q0),Phase+.09*J,Size*.087});
                    N.Add(Z);Col.Add(Ink(Blossom));
                }
                Id.Append({B,B+1,B+2,B,B+2,B+3});
            }
        }
    }
    void Sway(M* Mesh,double Time)
    {
        if(Tips.IsEmpty())return;
        if(Wind.IsEmpty())Wind=Pos;
        for(const Tip& T:Tips){
            const double Bend=.68*FMath::Sin(Time*1.7+T.Phase)+.32*FMath::Sin(Time*3.9+T.Phase*1.4);
            Wind[T.Vertex]=Pos[T.Vertex]+V(.79,.58,-.087)*(Bend*T.Amplitude);
        }
        Mesh->UpdateMeshSection(1,Wind,N,TArray<FVector2D>(),Col,TArray<FProcMeshTangent>());
    }
};

struct Tile
{
    TWeakObjectPtr<M> Mesh;
    int32 Cell=-1;
    Tufts Growth;
    double Clock=-100.;
};
} // namespace DrivVerge

struct FDrivVergeState
{
    using M=DrivVerge::M;
    DrivVerge::Tile Pieces[DrivVerge::Slots];
    TWeakObjectPtr<UMaterialInterface> Paint,Ground;
    int32 Revision=-1;
    TWeakObjectPtr<M> Auto,Pool[9];
    TWeakObjectPtr<UPointLightComponent> Beam,Rear;
    TWeakObjectPtr<M> Torsos[8],Feet[8];
    double CarStation=-1.,PreviousStation=-1.,LastTime=-1.,Velocity=11.,Due=0.;
    bool Reverse=false;
    int32 Sequence=0,Vehicle=0;
    FRandomStream TrafficTiming;
    bool HasSchedule=false;
};

void FDrivTraffic::UpdateVerge(ADrivPawn& P,int32 Vegetation,int32 Cars,int32 Crowd,double Wetness,bool Night)
{
    using namespace DrivVerge;
    // Tour and free ride can replace the active lane with a composite or
    // one-way line. Never assume that such a line is the pavement centre.
    if(P.bTrack || P.bFree || P.Tour.Active || P.Path.Num()<3 || (P.InNetwork() && P.Network->French))return;
    Vegetation=FMath::Clamp(Vegetation,0,4);
    Cars=FMath::Clamp(Cars,0,4);
    Crowd=FMath::Clamp(Crowd,0,4);
    if(!Verge){
        Verge=MakeShared<FDrivVergeState>();
        Verge->Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
        Verge->Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
        if(!Verge->Ground.IsValid())Verge->Ground=Verge->Paint;
    }
    auto& State=*Verge;
    if(!State.Paint.IsValid() || !State.Ground.IsValid())return;
    const int32 WetStep=FMath::RoundToInt32(FMath::Clamp(Wetness,0.,1.)*6.);
    const double Wet=WetStep/6.;
    const int32 Revision=Vegetation+8*WetStep;
    const int32 Centre=FMath::FloorToInt32(P.Metres/(2.*Spans));
    const int32 End=P.Path.Num()-1;
    const bool South=P.InSpain();
    const double Time=P.Seconds;
    auto SpainRow=[&](int32 I)->const uint8*{
        const int32 Base=12+4*(I%End);
        return South && I>=0 && P.SpainBytes.IsValidIndex(Base+3)?P.SpainBytes.GetData()+Base:nullptr;
    };
    auto WidthAt=[&](int32 I){
        if(const uint8* Attr=SpainRow(I))return .02*Attr[3];
        if(P.bKopparen)return Kopparen::HalfWidth(I*2.);
        if(P.Valley.VergeProfile.IsValidIndex(I) && P.Valley.VergeProfile[I].Width>1.f)
            return double(P.Valley.VergeProfile[I].Width);
        return P.bLyse?3.42:P.bHamar?3.24:3.35;
    };
    auto Across=[&](int32 I){
        const V F=P.Path[FMath::Min(I+1,End)]-P.Path[FMath::Max(0,I-1)];
        return V::CrossProduct(Z,F).GetSafeNormal();
    };
    if(Revision!=State.Revision){
        for(auto& Block:State.Pieces)Block.Cell=-1;
        State.Revision=Revision;
    }
    for(int32 K=Centre-Slots/2;K<=Centre+Slots/2;++K){
        const int32 Slot=(K+Slots)%Slots;
        auto& Block=State.Pieces[Slot];
        if(K<0 || K*Spans>=End){
            if(Block.Mesh.IsValid())Block.Mesh->SetVisibility(false);
            Block.Cell=-1;
            continue;
        }
        if(Block.Cell!=K || !Block.Mesh.IsValid()){
            if(!Block.Mesh.IsValid()){
                Block.Mesh=Part(P,State.Ground.Get(),false);
                Block.Mesh->SetMaterial(1,State.Paint.Get());
            }
            auto* Patch=Block.Mesh.Get();
            Block.Cell=K;
            Block.Growth=Tufts{};
            Block.Clock=-100.;
            Surface Deck;
            for(int32 I=K*Spans;I<FMath::Min((K+1)*Spans,End);++I){
                const double Station=2.*I;
                const double HallDistance=FMath::Min(Station,P.RouteLength()-Station);
                if(P.bHamar && HallDistance<141.)continue;
                if((P.IsTryvann() || P.bValley) && Station>P.RouteLength()-FDrivValley::SummitLength-6.)continue;
                const V A=P.Path[I],B=P.Path[I+1];
                const double Half=WidthAt(I),Next=WidthAt(I+1);
                const int32 Flags=P.Valley.VergeProfile.IsValidIndex(I)?P.Valley.VergeProfile[I].Flags:0;
                const uint8* Row=SpainRow(I);
                const bool Try=P.IsTryvann() || (P.bValley && Station>P.Valley.Climb);
                const double Hill=Station-(P.bValley?P.Valley.Climb:0.);
                const bool Gravel=P.bKopparen?Kopparen::IsGravel(Station):P.Session.bGravel;
                const bool Parking=P.bHamar && HallDistance<562.;
                const bool City=(Flags&32)!=0 || (Try && Hill<3420.) || (P.bHamar && HallDistance<2520.) ||
                    (Row && (Row[1]==1 || Row[2]==1));
                const double LyseStation=P.bReverse?P.RouteLength()-Station:Station;
                const bool Tunnel=(Flags&2048)!=0 || (P.bLyse && LyseStation>=1938. && LyseStation<=3042.);
                if((Flags&(256|512|4096|8192)) || (Row && (Row[1]==4 || Row[2]==4)))continue;
                const Strip Section{A,B,Across(I),Across(I+1),Half,Next,South,P.bKopparen};
                FRandomStream Seed(17591+I*4787);
                const double Width=FMath::Min3(Half,Next,3.55);
                if(!P.bDawn || Station>3500.)
                    Deck.Repair(Section,Seed,Width,City,Gravel,Tunnel,Parking,Tunnel?0.:Wet);
                if(!Vegetation || Tunnel || Parking || (Flags&1024) || (P.bDawn && Station<3500.) ||
                   (P.bHamar && HallDistance<2880.) || (P.bKopparen && Station<455.))continue;
                for(int32 Sign:{1,-1}){
                    if(Row && Row[Sign<0?1:2]!=0)continue;
                    if(!Row && City && (!Try || Sign>0))continue;
                    if(Try && (FDrivJunctions::Blocks(Hill,Sign*3.9,2.2) || (Hill>4578. && Hill<4980.)))continue;
                    // Leave exits clear. Each side has its own stream and
                    // changing density never relocates the existing tufts.
                    FRandomStream Flora(13781+I*13007+Sign*913);
                    auto R=[&](){return double(Flora.FRand());};
                    const double Cover=.34+.31*FMath::Sin(Station*.103+Sign)+.18*FMath::Cos(Station*.26);
                    if(Cover<R()*.5)continue;
                    for(int32 J=0;J<Vegetation+1;++J){
                        const double T=R(),D=FMath::Lerp(Half,Next,T)+(South?.16+.46*R():.28+.24*R());
                        const double Depth=South?-6.:P.bHamar?-12.:Try?-11.:-9.;
                        V Root=FMath::Lerp(A,B,T)+FMath::Lerp(Section.U,Section.W,T)*(100.*Sign*D)+Z*Depth;
                        Block.Growth.Plant(Root,South,Flora,.61+.74*Cover);
                    }
                }
            }
            if(Deck.Pos.IsEmpty())Patch->ClearMeshSection(0);
            else Patch->CreateMeshSection(0,Deck.Pos,Deck.Id,Deck.N,Deck.UV,Deck.Params,{},{},Deck.Colours,Deck.Tangents,false);
            auto& G=Block.Growth;
            if(G.Pos.IsEmpty())Patch->ClearMeshSection(1);
            else Patch->CreateMeshSection(1,G.Pos,G.Id,G.N,{},G.Col,{},false);
            Patch->SetVisibility(true);
        }
        if(Vegetation>1 && FMath::Abs(Centre-K)<=1 && FMath::Abs(Time-Block.Clock)>=1./20.){
            Block.Growth.Sway(Block.Mesh.Get(),Time);
            Block.Clock=Time;
        }
    }
    // Route-specific motor traffic remains in its native fleet. Filter its
    // render meshes only, leaving timers, scripted events and physics alone.
    if(P.bRing3)P.Valley.RenderCars=Cars;
    if(P.bHamar && Cars<2){
        for(int32 J=2;J<P.HamarActors.Num() && J<=5;++J)
            if(!Cars || J!=3)P.HamarActors[J]->SetVisibility(false);
    }
    // Extra viewers use DRIV's own outfits. Reuse eight bodies as groups
    // along the final metres of selected climbs and on Spanish sidewalks.
    const double Mark=P.bHamar?(P.bHamarLong?61944.:DrivGasbu::Gate):P.IsTryvann()?5535.:P.bLyseOpp?P.RouteLength()-15.:-1.;
    const double Start=South?640.*FMath::FloorToDouble((P.Metres+168.)/640.)+160.:Mark;
    for(int32 J=0;J<8;++J){
        const int32 Side=(J&1)?-1:1;
        const double S=South?Start+2.*J:Start-32.+6.3*(J/2)+Side*.85;
        const int32 I=FMath::FloorToInt32(S*.5);
        bool Show=(South || Mark>0.) && S>4. && I<End-1 && J<(South?FMath::Min(Crowd,3):Crowd*2) &&
                  FMath::Abs(P.Metres-S)<(South?57.:106.);
        if(Show && South){
            const uint8* R=SpainRow(I);
            Show=R && R[Side>0?2:1]==1 && R[Side>0?1:2]!=4 && S>102.;
        }
        if(!Show){
            if(State.Feet[J].IsValid() && State.Feet[J]->IsVisible())State.Feet[J]->SetVisibility(false,true);
            continue;
        }
        if(!State.Feet[J].IsValid()){
            DrivStreetArt::Shape Legs,Body;
            DrivSupporters::Dress(Legs,Body,J,false);
            for(auto& Point:Body.P)Point.Z-=94.;
            M* Shoes=Part(P,State.Paint.Get(),true);
            M* Torso=Part(P,State.Paint.Get(),true);
            Legs.Submit(Shoes);Body.Submit(Torso);
            Torso->AttachToComponent(Shoes,FAttachmentTransformRules::KeepRelativeTransform);
            Torso->SetRelativeLocation(Z*94.);
            State.Feet[J]=Shoes;State.Torsos[J]=Torso;
        }
        auto* Shoes=State.Feet[J].Get();
        const V Right=Across(I);
        V Feet=P.At(S)+Right*(Side*(South?100.*WidthAt(I)+42.:P.bLyseOpp?402.:384.));
        Feet.Z+=South?10.:-6.;
        Shoes->SetWorldLocationAndRotation(Feet,(Right*Side).Rotation());
        Shoes->SetWorldScale3D(V(.93+.04*(J%4)));
        if(!Shoes->IsVisible())Shoes->SetVisibility(true,true);
        State.Torsos[J]->SetRelativeRotation(FRotator(1.42*FMath::Sin(Time*2.+J),0.,4.3*FMath::Sin(Time*3.6+J*2.45)));
    }

    // An opposite-lane car with a speed target driven by curvature. No
    // passing manoeuvres on single track or through the campsite gate.
    const bool Open=Cars>0 && !P.GroupRide.Active() && (South || P.bMaridalen || P.bValley);
    const double Dt=Time-State.LastTime;
    const double Dir=P.bReturning?-1.:1.;
    const bool Seek=State.LastTime<0. || Dt<0. || Dt>1. || FMath::Abs(State.PreviousStation-P.Metres)>36. || State.Reverse!=P.bReturning;
    State.PreviousStation=P.Metres;State.LastTime=Time;State.Reverse=P.bReturning;
    auto Hide=[&](){
        if(State.Auto.IsValid() && State.Auto->IsVisible())State.Auto->SetVisibility(false,true);
        State.CarStation=-1.;
    };
    if(!Open){Hide();return;}
    // Spain: plan an encounter once, in absolute course metres. A seek
    // cancels the old car rather than recreating it in front of the rider.
    if(South && !State.HasSchedule){
        State.TrafficTiming.Initialize(int32(FPlatformTime::Cycles()) ^ End);
        State.HasSchedule=true;
    }
    auto Rest=[&](){
        Hide();
        if(South){
            const double DensityScale=Cars==1?1.65:Cars==2?1.2:Cars==3?1.:.78;
            State.Due=Time+State.TrafficTiming.FRandRange(26.f,53.f)*DensityScale;
        }else State.Due=Time+(6.+3.8*(State.Sequence++%4))*(5.-Cars)*.48;
    };
    if(Seek){
        Hide();
        State.Due=Time+(South?State.TrafficTiming.FRandRange(28.f,49.f):0.);
    }
    if(State.CarStation<0.){
        if(Time<State.Due)return;
        if(South){
            if(P.Metres<145. || P.RouteLength()-P.Metres<340. || P.SpainTeamOnRoad())return;
            const double Reach=State.TrafficTiming.FRandRange(223.f,288.f);
            const double SpawnStation=P.Metres+Dir*Reach;
            const int32 Candidate=FMath::FloorToInt32(SpawnStation*.5);
            if(Candidate<5 || Candidate>=End-5){Rest();return;}
            const bool Transit=WidthAt(Candidate)>=3.33 && P.Path[Candidate].Z<7000.;
            // Alternate body shape and paint. A van or a coach is uncommon.
            constexpr int32 Fleet[]={4,5,3,6,7,1,8,4,3,5,6,0,7,8};
            int32 Pick=Fleet[State.TrafficTiming.RandRange(0,13)];
            if(Transit && State.TrafficTiming.RandRange(0,14)==0)Pick=2;
            if(Pick==State.Vehicle)Pick=Pick==6?8:6;
            const double Required=Pick==2?3.18:Pick==1?2.98:2.77;
            // Check all stations through the passing point before spawning,
            // including the part behind the rider visible on a bend.
            const int32 Back=FMath::FloorToInt32((P.Metres-Dir*68.)*.5);
            if(Back<5 || Back>=End-5){Rest();return;}
            for(int32 J=FMath::Min(Candidate,Back);J<=FMath::Max(Candidate,Back);++J){
                if(WidthAt(J)<Required || J<90 || End-J<90){Rest();return;}
            }
            State.Vehicle=Pick;
            State.CarStation=SpawnStation;
            State.Velocity=Pick==2?8.8:11.4;
        }else{
            State.CarStation=P.Metres+Dir*(Seek?79.:201.);
            State.Velocity=10.;
            const int32 Pick=State.Sequence%7;
            State.Vehicle=Pick==1 || Pick==5?3:Pick==3?1:0;
        }
    }
    double S=State.CarStation;
    const int32 I=FMath::FloorToInt32(S*.5);
    const bool Valid=I>=4 && I<End-4 && (S-P.Metres)*Dir>-65. && WidthAt(I)>=(State.Vehicle==2?2.88:2.77) &&
        (!South || (S>178. && P.RouteLength()-S>178.)) && (!P.bValley || S<P.Valley.Climb-45.);
    if(!Valid){
        Rest();return;
    }
    const double Bend=(Across(I-2)-Across(I+2)).Size()*.125;
    const double Target=FMath::Clamp(FMath::Sqrt(1.78/FMath::Max(.005,Bend)),5.3,State.Vehicle==2?9.1:South?12.1:14.1);
    const double Step=Seek?0.:FMath::Clamp(Dt,0.,.2);
    State.Velocity+=FMath::Clamp(Target-State.Velocity,-3.7*Step,1.8*Step);
    if(!State.Pool[State.Vehicle].IsValid()){
        constexpr int32 Kinds[]={0,5,6,7,0,0,0,0,0};
        constexpr int32 Styles[]={1,3,4,2,0,7,4,2,6};
        State.Pool[State.Vehicle]=DrivLocalVehicle(P.GetRootComponent(),State.Paint.Get(),
            !South && State.Vehicle==0?4:!South && State.Vehicle==1?9:Styles[State.Vehicle],Kinds[State.Vehicle]);
    }
    M* Car=State.Pool[State.Vehicle].Get();
    if(!State.Beam.IsValid()){
        for(int32 J=0;J<2;++J){
            UPointLightComponent* Lamp=NewObject<UPointLightComponent>(&P);
            Lamp->SetupAttachment(Car);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetCastShadows(false);
            Lamp->SetLightColor(J?FLinearColor(1.f,.05f,.02f):FLinearColor(.91f,.94f,1.f));
            Lamp->SetAttenuationRadius(J?172.f:454.f);
            Lamp->RegisterComponent();
            if(J)State.Rear=Lamp;else State.Beam=Lamp;
        }
    }
    if(State.Auto.Get()!=Car){
        if(State.Auto.IsValid())State.Auto->SetVisibility(false,true);
        State.Auto=Car;
        const double Length=State.Vehicle==3?109.:State.Vehicle==2?331.:State.Vehicle==1?283.:260.;
        for(int32 J=0;J<2;++J){
            auto* Lamp=J?State.Rear.Get():State.Beam.Get();
            Lamp->AttachToComponent(Car,FAttachmentTransformRules::KeepRelativeTransform);
            Lamp->SetRelativeLocation(V(J?-Length:Length,0.,State.Vehicle==3?94.:72.));
        }
    }
    // A 42 cm rider envelope plus 119 cm for the widest mirror leaves
    // 1.51 m on a straight. Interpolate the cross section at the axles
    // instead of jumping sideways when a new 2 m station is reached.
    auto Lane=[&](double D){
        const int32 Index=FMath::FloorToInt32(D*.5);
        const double Width=FMath::Lerp(WidthAt(Index),WidthAt(Index+1),D*.5-Index);
        const double Offset=FMath::Clamp(Width*.5,1.60,1.73)*Dir;
        const V Right=V::CrossProduct(Z,P.At(D+1.)-P.At(D-1.)).GetSafeNormal();
        return P.At(D)-Right*(100.*Offset)-Z*(2.8*FMath::Square(Offset/3.35));
    };
    const double Axle=State.Vehicle==3?.73:(State.Vehicle==1 || State.Vehicle==2)?1.625:1.43;
    const V Nose=Lane(S-Dir*Axle),Tail=Lane(S+Dir*Axle);
    FRotator Facing=(Nose-Tail).Rotation();
    if(State.Vehicle==3){
        const double Turn=V::CrossProduct(Across(I-2),Across(I+2)).Z*(-Dir)*.125;
        Facing.Roll=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(Turn*State.Velocity*State.Velocity/9.81)),-22.,22.);
    }
    State.Auto->SetWorldLocationAndRotation((Nose+Tail)*.5,Facing);
    if(!State.Auto->IsVisible())State.Auto->SetVisibility(true,true);
    const bool Slowing=State.Velocity>Target+.45;
    State.Beam->SetIntensity(Night?1270.f:0.f);
    State.Rear->SetIntensity(Slowing?244.f:Night?64.f:0.f);
    State.CarStation-=Dir*Step*State.Velocity;
}

bool FDrivTraffic::VergeCar(FVector& Out) const
{
    if(!Verge || !Verge->Auto.IsValid() || !Verge->Auto->IsVisible())return false;
    Out=Verge->Auto->GetComponentLocation();
    return true;
}
