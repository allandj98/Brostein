#include "DrivValley.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "DrivSupporters.inl"

bool FDrivValley::Load(const FString& Filename,const TArray<FVector>& Path)
{
    TArray<FString> Lines,Cells;
    if(!FFileHelper::LoadFileToStringArray(Lines,*Filename) || Lines.Num()<100 || Lines.Num()>300000) return false;
    if(Lines[0].ParseIntoArray(Cells,TEXT(","),false)!=6) return false;
    const auto D=[&](int I){return FCString::Atod(*Cells[I]);};
    Skanse=D(0); Camp=D(1); Foot=D(2); Top=D(3); Return=D(4); Climb=D(5);
    if(!(Skanse>5000. && Skanse<Camp && Camp<Foot && Foot<Top && Top<Return && Return<Climb &&
         Climb+5590.==2.*(Path.Num()-1)))return false;
    for(int I=1;I<Lines.Num();++I)
    {
        int N=Lines[I].ParseIntoArray(Cells,TEXT(","),false);
        if(N<7 || N>9) return false;
        for(int J=0;J<FMath::Min(N,8);++J)
            if(!Cells[J].IsNumeric() || !FMath::IsFinite(D(J)) || FMath::Abs(D(J))>100000.)return false;
        const int K=int(D(0));
        if(K==0){
            if(N!=7 || !Path.IsValidIndex(int(D(2))) || D(3)<2. || D(3)>12.)return false;
            if(D(1)!=0.)Roads.AddDefaulted();
            if(!Roads.Num())return false;
            Roads.Last().Add({int(D(2)),D(3),int(D(4)),D(5),D(6)});
        }else{
            if(N!=9 || Cells[8].Len()>50)return false;
            Props.Add({K,FVector(D(1),D(2),D(3)),D(4),D(5),D(6),D(7),Cells[8]});
        }
    }
    return Roads.Num()>=3 && Props.Num()>0;
}

namespace ValleyArt
{
using V=FVector;
using Tint=FColor;
using Prop=FDrivValley::FProp;
const V Z(0.,0.,1.);
static V Dir(double A){return V(std::cos(A),std::sin(A),0.);}
static Tint Col(uint32 C,double Gain=1.,uint8 Alpha=255)
{
    auto Ch=[&](int K){return uint8(FMath::Clamp(double((C>>K)&255)*Gain,0.,255.));};
    return Tint(Ch(16),Ch(8),Ch(0),Alpha);
}
static UProceduralMeshComponent* Part(USceneComponent* Root,UMaterialInterface* Mat,double Cull)
{
    auto* M=NewObject<UProceduralMeshComponent>(Root->GetOwner());
    M->SetupAttachment(Root);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);
    M->SetCullDistance(float(Cull*100.));
    M->SetMaterial(0,Mat);
    return M;
}

// Each patch has its own bounds so UE can cull off-screen farms and woods.
// Positions are metric until upload. The two UV sets select the same asphalt
// normal and variable roughness used by the existing Tryvann road.
struct Batch
{
    TArray<V> P,N;
    TArray<int32> Id;
    TArray<FColor> Colours;
    TArray<FVector2D> UV,Param;
    TArray<FProcMeshTangent> T;
    int Vertex(V Q,V Normal,Tint Colour,FVector2D U=FVector2D::ZeroVector)
    {
        N.Add(Normal); Colours.Add(Colour); UV.Add(U); return P.Add(Q*100.);
    }
    void Face(int A,int B,int C){Id.Add(A);Id.Add(C);Id.Add(B);}
    void Tri(V A,V B,V C,Tint F)
    {
        V O=V::CrossProduct(B-A,C-A).GetSafeNormal();
        int I=Vertex(A,O,F);Vertex(B,O,F);Vertex(C,O,F);Face(I,I+1,I+2);
    }
    void Quad(V A,V B,V C,V D,Tint F)
    {
        V O=V::CrossProduct(C-A,D-B).GetSafeNormal();
        const double U=std::floor(A.X/5.12),W=std::floor(A.Y/5.12);
        int I=P.Num();
        for(V Q:{A,B,C,D})Vertex(Q,O,F,FVector2D(Q.X/5.12-U,Q.Y/5.12-W));
        Face(I,I+1,I+2);Face(I,I+2,I+3);
    }
    void Panel(V C,V X,V Y,Tint F){Quad(C-X-Y,C+X-Y,C+X+Y,C-X+Y,F);}
    void Box(V C,V X,V Y,V H,Tint F)
    {
        Panel(C+H,X,Y,F);Panel(C-H,Y,X,F);
        Panel(C+X,Y,H,F);Panel(C-X,H,Y,F);
        Panel(C+Y,H,X,F);Panel(C-Y,X,H,F);
    }
    void Pole(V A,V B,double R,double End,Tint F,int Count=6)
    {
        V X,Y; V Axis=(B-A).GetSafeNormal();Axis.FindBestAxisVectors(X,Y);
        if(V::DotProduct(Axis,V::CrossProduct(X,Y))<0.)Y=-Y;
        V U=X;
        for(int I=1;I<=Count;I++){
            const double T1=I*UE_TWO_PI/Count;
            V W=X*std::cos(T1)+Y*std::sin(T1);
            Quad(A+U*R,A+W*R,B+W*End,B+U*End,F);U=W;
        }
    }
    void Submit(USceneComponent* Root,UMaterialInterface* Material,double Cull=640.)
    {
        if(!Id.Num())return;
        auto* M=Part(Root,Material,Cull);
        M->CreateMeshSection(0,P,Id,N,UV,Param,{},{},Colours,T,false);
        M->RegisterComponent();
    }
};

#include "ValleyNature.inl"
#include "ValleyLake.inl"
#include "ValleyHomes.inl"
#include "ValleySigns.inl"
#include "ValleySurface.inl"
}

#include "TryvannTop.inl"

void FDrivValley::Build(USceneComponent* Root,const TArray<FVector>& Path)
{
    using namespace ValleyArt;
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    auto* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"));
    if(!Ground) Ground=Mat;
    USceneComponent* World=Root;
    Root=NewObject<USceneComponent>(World->GetOwner());
    Root->SetupAttachment(World);
    Root->RegisterComponent();
    ValleyRoot=Root;
    Dinosaurs.Reset();
    Lake(Root,Mat,Dinosaurs);
    for(const auto& R:Roads)
        Road(R.Num() && R[0].Index*2>Climb-100. ? World:Root,Ground,Path,R);
    TMap<FIntPoint,TArray<int32>> Cells;
    for(int I=0;I<Props.Num();++I){
        const FVector P=Props[I].P;
        Cells.FindOrAdd(FIntPoint(FMath::FloorToInt(P.X/180.),FMath::FloorToInt(P.Y/180.))).Add(I);
    }
    for(const auto& Cell:Cells)
    {
        Batch B,Soil,ClimbPlates;
        for(int Idx:Cell.Value)
        {
            const Prop& A=Props[Idx];
            switch(A.Kind)
            {
                case 1: case 2: case 3: Tree(B,A);break;
                case 4: case 5: case 6: case 7: Home(B,A);break;
                case 8: Animal(Root,Mat,A);break;
                case 9: Spectator(Root,Mat,A,Fans);break;
                case 10: case 11: case 12: case 13: Sign(A.C==999.?ClimbPlates:B,A);break;
                case 14: case 15: case 16: case 17: case 18: Detail(B,A);break;
                case 19: tile(Soil,A);break;
                case 20: Church(B,A);break;
                case 21: Cabin(B,A);break;
                case 22: case 23: case 24: Sign(B,A);break;
                default: break;
            }
        }
        ClimbPlates.Submit(World,Mat,500.);
        B.Submit(Root,Mat,1350.);
        Soil.Submit(Root,Ground,4200.);
    }
    Props.Empty();Roads.Empty();
}

void FDrivValley::Update(double S,double Time,const FVector& Rider)
{
    // Hide the original climb's decorative distant skyline while in the valley.
    const bool Show=S>Climb-833.;
    if(Show!=bAtSummit){
        for(auto& Part:Summit)if(auto* Comp=Part.Get())Comp->SetVisibility(Show,true);
        if(ValleyRoot.IsValid())ValleyRoot->SetVisibility(!Show,true);
        bAtSummit=Show;
    }
    if(Show)return;
    if(Dinosaurs.Num()==8 && (S<1600. || (S>Camp-1600. && S<Camp+600.)))ValleyArt::Swim(Dinosaurs,Time);
    for(int I=0;I<Fans.Num();++I)if(auto* Person=Fans[I].Get())
    {
        const double Dist=FVector::DistSquared2D(Person->GetComponentLocation(),Rider);
        if(Dist<1.e8){
            const double T=Time*(3.4+.29*(I%4))+1.86*I;
            Person->SetRelativeRotation(FRotator(3.*std::cos(T),0.,6.5*std::sin(T)));
        }
    }
}
