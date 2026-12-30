#pragma once
// Hand-built Tryvann supporters. Each figure has planted shoes and a separate
// upper body. Hands, sign and arms move together around the same waist pivot.
#include "DrivCountdown.h"
#include "DrivStreetShape.h"

namespace DrivSupporters
{
using namespace DrivStreetArt;
#include "DrivSign.inl"

struct FOutfit
{
    C Jacket,Trim,Hat,Hair,Skin;
    double Height;
    int HatType;
};
static const C Snow(248,244,224), Slate(19,33,56), Cherry(216,35,54), Ochre(255,177,38),
    Pine(16,115,106), Lake(43,108,192), Plum(123,51,97), Sky(105,205,231),
    Blond(208,132,52), Chestnut(85,41,26), Black(40,24,26),
    Fair(255,187,139), Warm(220,149,95), Brown(138,79,53);

// Each marker has its own silhouette, jacket and headwear.
static const FOutfit Wardrobe[]={
    {Cherry,Snow,Slate,Chestnut,Fair,1.02,0}, {Pine,Ochre,Ochre,Black,Warm,.97,1},
    {Lake,Snow,Cherry,Blond,Fair,1.04,2}, {Ochre,Slate,Slate,Black,Brown,.98,0},
    {Cherry,Snow,Cherry,Blond,Fair,1.,1}, {Sky,Slate,Ochre,Black,Warm,.96,2},
    {Plum,Snow,Snow,Chestnut,Warm,1.01,0}, {Lake,Snow,Snow,Blond,Fair,.95,1},
    {Cherry,Snow,Slate,Chestnut,Fair,1.05,0}
};
static_assert(UE_ARRAY_COUNT(Wardrobe)==FDrivCountdown::Count);

static void Dress(Shape& Legs,Shape& Body,int I,bool Board=true)
{
    const FOutfit& O=Wardrobe[I];
    const C Trousers=I%3==1 ? C(51,71,93) : Slate;
    const C Zip(30,41,51);
    const double Step=I%2==0 ? 1.:-1.;
    Legs.Oval({0,0,91},{13,18,12},Trousers,12);
    for(double H:{-1.,1.})
    {
        const double Stride=H*Step*7., Width=H*(17.+I%4);
        const V Hip(0,9*H,94), Knee(-5.+Stride*.35,Width*.73,51), Ankle(Stride,Width,10);
        Legs.Tube(Hip,Knee,10.2,7.2,Trousers);
        Legs.Oval(Knee,{7.4,7.2,8.1},Trousers,9);
        Legs.Tube(Knee,Ankle,7.5,5.6,Trousers);
        Legs.Tube(Ankle,Ankle+V(0,0,4),5.9,6.2,Zip,10);
        const V Shoe(Stride-5.,Width+1.4*H,5.);
        Legs.Oval(Shoe-V(0,0,2.5),{14.5,6.8,3.1},Snow,11);
        Legs.Oval(Shoe+V(.8,0,1.6),{13.8,6.6,5.1},O.Hat,11);
        Legs.Tube(Shoe+V(-6,5*H,1),Shoe+V(5,5*H,5),1.45,1.45,O.Trim,6);
    }
    // Shaped ski jacket with contrast yoke, a centre zip and two pocket zips.
    struct FBand { double H, Depth, Width; C Colour; };
    const FBand Bands[]={
        {89,11,18,Zip},{93,13,20,O.Jacket},{102,12,19,O.Jacket},{111,12,18,O.Jacket},
        {129,13,22,O.Trim},{135,12.5,22.4,O.Jacket},{143,11,20,O.Jacket},{150,8,10,O.Hat}};
    const auto Seam=[](const FBand& B,int J)
    {
        const double A=UE_TWO_PI*J/16.;
        return V(B.Depth*std::cos(A),B.Width*std::sin(A),B.H);
    };
    for(int K=0;K<7;++K)
    {
        for(int J=0;J<16;++J)
        {
            const V A=Seam(Bands[K],J), B=Seam(Bands[K],J+1);
            Body.Quad(A,B,Seam(Bands[K+1],J+1),Seam(Bands[K+1],J),
                V(A.X+B.X,A.Y+B.Y,0),Bands[K].Colour);
        }
        Body.Tube(Seam(Bands[K],8),Seam(Bands[K+1],8),.92,.92,Zip,6);
    }
    Body.Tube({0,0,140},{0,0,159},7.3,6.5,O.Skin);
    Body.Oval({2,0,148},{12,15,6},O.Hat,13);
    Body.Oval({0,0,151},{10.8,12.6,4},O.Trim,13);
    Body.Oval({-2,0,164},{10.3,8.8,12.9},O.Skin);
    Body.Oval({3.2,0,166},{9.2,9.4,12.5},O.Hair);
    Body.Oval({-12,0,162.7},{2.2,1.68,2.2},O.Skin,8);
    Body.Oval({-11.25,0,158.7},{1.,3.25,1.5},Black,9);
    Body.Oval({-12.04,0,159.1},{.61,2.51,.69},Snow,8);
    const bool Shades=(I%3==0 || I==8);
    if(Shades) Body.Tube({-12.75,-3,166},{-12.75,3,166},.69,.69,Slate,6);
    for(double H:{-1.,1.})
    {
        Body.Oval({-1,8.8*H,162.5},{2.,1.72,3.45},O.Skin,8);
        if(Shades)
        {
            Body.Oval({-11.4,4.7*H,165.3},{1.9,4.8,3.15},Slate,9);
            Body.Tube({-11.5,8.2*H,166},{-1,9*H,165.5},.85,.85,Slate,6);
            Body.Tube({-13.16,3.2*H,166},{-12.95,6.5*H,166.6},.52,.35,Sky,6);
        }
        else
        {
            Body.Oval({-11.4,3.7*H,165.3},{.84,1.14,1.42},Black,8);
            Body.Tube({-11.85,2.2*H,167.7},{-10.5,5.5*H,168.5},.59,.53,O.Hair,6);
        }
        Body.Tube({-10.9,9*H,100},{-10.1,12.4*H,111},.94,.93,Zip,6);
        if(O.HatType==1)
        {
            Body.Tube({3,7.7*H,162},{-2,10.4*H,147},3.9,3.45,O.Hair,9);
            Body.Tube({-2,10.4*H,147},{-10,11.4*H,137},3.45,1.35,O.Hair,9);
        }
    }
    Body.Oval({-.25,0,172},{11.9,10.55,9.7},O.Hat,14);
    if(O.HatType==2)
        Body.Oval({-12.,0,170.4},{9.3,10.1,1.45},O.Hat,12);
    else
    {
        Body.Tube({0,0,168.8},{0,0,173.3},11.45,11.78,O.Hat,16);
        Body.Tube({0,0,171.},{0,0,173.1},11.76,11.99,O.Trim,16);
        Body.Oval({1,0,182},{5.1,5.,5.2},O.Trim,10);
    }
    // Distinct shoulder, elbow, wrist and mitten. The fingers turn over
    // the bottom lip while the raised thumbs sit behind the board.
    for(double H:{-1.,1.})
    {
        const V Shoulder(0,18*H,141), Elbow(1,(36.+Step*H*2.)*H,167);
        const V Wrist(-10,35.*H,195.6), Grip(-11.,35.*H,201);
        Body.Oval(Shoulder,{9.6,9.2,9.5},O.Jacket,10);
        Body.Tube(Shoulder,Elbow,9.55,7.55,O.Jacket);
        Body.Oval(Elbow,{7.75,7.75,8.},O.Jacket,10);
        Body.Tube(Elbow,Wrist,7.78,5.4,O.Jacket);
        Body.Tube(FMath::Lerp(Elbow,Wrist,.34),FMath::Lerp(Elbow,Wrist,.55),7.36,6.81,O.Trim);
        Body.Tube(FMath::Lerp(Elbow,Wrist,.86),Wrist,6.15,5.75,Zip);
        Body.Oval(Grip,{5.6,5.85,6.3},Slate,10);
        Body.Oval(Grip+V(-3.7,0,2.35),{2.4,5.2,4.85},Slate,9);
        Body.Oval(Grip+V(2.4,-5.2*H,.4),{2.65,2.4,4.3},Slate,8);
    }
    if(Board) FBoard{Body}.Draw(FDrivCountdown::Markers[I].Remaining);
}

using FHoldList=TArray<TWeakObjectPtr<UProceduralMeshComponent>>;

static void Build(USceneComponent* Root,UMaterialInterface* Material,const TArray<FTransform>& Stands,FHoldList& Holders)
{
    if(Stands.Num()!=FDrivCountdown::Count) return;
    const auto Part=[&](USceneComponent* Parent,const FTransform& Local,Shape& Geometry)
    {
        auto* Component=NewObject<UProceduralMeshComponent>(Root->GetOwner());
        Component->SetupAttachment(Parent);
        Component->SetRelativeTransform(Local);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCastShadow(true);
        Component->SetCullDistance(20000.f);
        Geometry.Submit(Component);
        Component->SetMaterial(0,Material);
        Component->RegisterComponent();
        return Component;
    };
    for(int I=0;I<Stands.Num();++I)
    {
        Shape Legs,Body;
        Dress(Legs,Body,I);
        const V Waist(0,0,94);
        for(V& Vertex:Body.P) Vertex-=Waist;
        FTransform Stand=Stands[I];
        Stand.SetScale3D(V(Wardrobe[I].Height));
        USceneComponent* Feet=Part(Root,Stand,Legs);
        Holders.Emplace(Part(Feet,FTransform(Waist),Body));
    }
}

static void Cheer(const FHoldList& Holders,double Station,double Seconds)
{
    for(int I=0;I<Holders.Num();++I)
    {
        if(auto* Body=Holders[I].Get())
        {
            const double Roll=FDrivCountdown::Sway(I,Station,Seconds);
            if(Roll!=0. || Body->GetRelativeRotation().Roll!=0.)
                Body->SetRelativeRotation(FRotator(0.,0.,Roll));
        }
    }
}
}
