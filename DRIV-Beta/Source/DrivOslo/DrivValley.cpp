#include "DrivValley.h"
#include "DrivStreet.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/PointLightComponent.h"
#include "DrivAsphalt.h"
#include "DrivSupporters.inl"

bool FDrivValley::Load(const FString& Filename,const TArray<FVector>& Path)
{
    TArray<FString> Lines,Cells;
    if(!FFileHelper::LoadFileToStringArray(Lines,*Filename) || Lines.Num()<100 || Lines.Num()>460000) return false;
    if(Lines[0].ParseIntoArray(Cells,TEXT(","),false)!=6) return false;
    const auto D=[&](int I){return FCString::Atod(*Cells[I]);};
    Skanse=D(0); Camp=D(1); Foot=D(2); Top=D(3); Return=D(4); Climb=D(5);
    Ring=Filename.EndsWith(TEXT("ring3-scene.csv"));
    const bool Custom=Through && (Filename.EndsWith(TEXT("grefsen-scene.csv")) || Filename.EndsWith(TEXT("ekeberg-scene.csv")));
    Dawn=Filename.EndsWith(TEXT("dawn-patrol-scene.csv"));
    Network=Filename.EndsWith(TEXT("oslo-free-scene.csv"));
    Enebakk=Filename.EndsWith(TEXT("enebakk-scene.csv"));
    North=Enebakk || Network || Dawn || Custom || Ring || Filename.EndsWith(TEXT("maridalen-scene.csv"));
    if(Enebakk || Custom || Network){if(Skanse!=2.*(Path.Num()-1) || Camp!=0.)return false;}
    else if(North){
        if(Skanse!=2.*(Path.Num()-1) || Camp!=(Ring?0.:1.) ||
            (Ring ? Foot!=5020. || Top!=11568. : !Path[0].Equals(Path.Last(),.1)))return false;
    }else if(!(Skanse>5000. && Skanse<Camp && Camp<Foot && Foot<Top && Top<Return && Return<Climb &&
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
    if(Enebakk){
        if(Roads.Num()!=1 || Roads[0].Num()!=Path.Num())return false;
        for(int I=0;I<Path.Num();++I)if(Roads[0][I].Index!=I)return false;
    }
    return Roads.Num()>=((Enebakk || Ring || Custom)?1:Dawn?2:3) && Props.Num()>0;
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
#include "MaridalenArt.inl"
#include "GrefsenArt.inl"
#include "EkebergSites.inl"
#include "DawnCoast.inl"
#include "RingRoad.inl"
#include "OsloGates.inl"
#include "RingSport.inl"
#include "RingTraffic.inl"
#include "ValleySurface.inl"
#include "EnebakkRace.inl"
#include "OsloTerrain.inl"
#include "OsloStores.inl"
#include "EnebakkMetro.inl"
#include "OsloPlaces.inl"
#include "EnebakkPark.inl"
#include "EnebakkRoadside.inl"
}

#include "TryvannTop.inl"
#include "OsloPanorama.inl"

UProceduralMeshComponent* DrivLocalVehicle(USceneComponent* Root,UMaterialInterface* Material,int32 Style,int32 Kind)
{
    return ValleyArt::MotorMesh(Root,Material,Style,Kind);
}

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
    bAtSummit=!North;
    Dinosaurs.Reset();
    auto* Canopy=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivCanopy.M_DrivCanopy"),nullptr,LOAD_NoWarn);
    if(!North) Lake(Root,Mat,Dinosaurs);
    if(Ring) MakeFleet(*this,Root,Mat);
    if(Dawn || Network){
        Batch Coast;
        DawnCoast(Coast);
        Coast.Submit(Root,Mat,2900.);
    }
    if(Enebakk){
        EnebakkRace(Root,Mat,Canopy,Path,Roads[0],&Fans);
        EnebakkMetro(*this,Root,Mat,Path);
        EnebakkPark(Root,Mat,Path);
        EnebakkLocal::Build(Root,Mat,Path,Roads[0],Props);
        // The course ends at the timing line. Continue the street under the
        // gate for the finish shot, without lengthening the timed course.
        TArray<V> Exit;
        TArray<FSpan> ExitRows;
        const V Step=(Path.Last()-Path.Last(3))/3.;
        for(int I=0;I<=23;I++){
            Exit.Add(Path.Last()+Step*I);
            ExitRows.Add({I,Roads[0].Last().Width,32,0.,0.});
        }
        Road(Root,Ground,Mat,Exit,ExitRows);
    }
    if(North && !Through && !Dawn && !Network && !Enebakk) MuseumGate(Root,Mat,Path,Ring);
    if(Through && Ring)OsloGate(Root,Mat,Path,Path.Num()-9,TEXT("GREFSENKOLLEN"),false);
    if(Through && !North)OsloGate(Root,Mat,Path,9613,TEXT("OLAF BULLS VEI"),true);
    if(Network && KongSize>970 && Path.IsValidIndex(KongStart+KongSize-1)){
        Batch City;TArray<V> Section;Section.Append(Path.GetData()+KongStart,KongSize);
        Props.RemoveAll(EkebergPlaceholder);
        EkebergSites(City,Section,1540);City.Submit(Root,Mat,960.);
    }
    if(Dawn || (Through && North && !Ring)){
        Batch City;
        Props.RemoveAll(EkebergPlaceholder);
        EkebergSites(City,Path,Dawn?1540:0);
        City.Submit(Root,Mat,860.);
    }
    {
        // Mate branch roads to the crown and slope of the nearest marked road.
        for(auto& A:Props)if(A.Kind==16){
            double Best=9.;
            int32 Pick=0,Index=0,Side=1;
            for(int32 J=0;J<Roads.Num();J++)for(int32 K=0;K<Roads[J].Num();K++){
                const auto& Row=Roads[J][K];
                if((Path[Row.Index]*.01-A.P).SizeSquared()>90.)continue;
                const FOsloFrame F(Path,Row.Index);
                for(int S:{-1,1}){
                    const double Diff=(F.Pt((Row.Width-.23)*S,0.)-A.P).SizeSquared();
                    if(Diff<Best){Best=Diff;Pick=J;Index=K;Side=S;}
                }
            }
            if(Best>1.){ A.Label=TEXT("-"); continue; }
            auto& Street=Roads[Pick];
            A.Label=FString::FromInt(Street[Index].Index);
            for(int K=FMath::Max(0,Index-3);K<=FMath::Min(Street.Num()-1,Index+3);K++)
                Street[K].Flags|=Side<0?4096:8192;
        }
    }
    for(const auto& R:Roads)
    {
        Road(!North && R.Num() && R[0].Index*2>Climb-100. ? World:Root,Ground,Mat,Path,R,Network?(R.Num() && R[0].Index==KongStart?1540:-1):Dawn?1540:Through && North && !Ring?0:-1);
        if(!Network || (R.Num() && (R[0].Index==KongStart || R[0].Flags&(64|128))))RoadsidePlants(Root,Canopy,Path,R);
    }
    const FOsloPlaces Places(Path,V::ZeroVector,Enebakk);
    Props.RemoveAll([&](const Prop& A){
        if(A.Kind>=1 && A.Kind<=3)return Places.Occupied(A.P,1.);
        if(A.Kind>=4 && A.Kind<=7)return Places.Occupied(A.P,FMath::Min(14.,.43*FMath::Max(A.A,A.B)));
        return false;
    });
    const FOsloTerrain Landscape(Props);
    TMap<FIntPoint,TArray<int32>> Cells;
    for(int I=0;I<Props.Num();++I){
        const FVector P=Props[I].P;
        Cells.FindOrAdd(FIntPoint(FMath::FloorToInt(P.X/180.),FMath::FloorToInt(P.Y/180.))).Add(I);
    }
    for(const auto& Cell:Cells)
    {
        Batch B,Soil,ClimbPlates,FoliageDetail,FarLeaves;
        for(int Idx:Cell.Value)
        {
            const Prop& A=Props[Idx];
            switch(A.Kind)
            {
                case 1: case 2: case 3:
                    if(Canopy)Tree(B,A.Kind==3?FarLeaves:FoliageDetail,A);
                    else Tree(B,A);
                    break;
                case 4: case 5: case 6: case 7: Home(B,A);break;
                case 8: Animal(Root,Mat,A);break;
                case 9: Spectator(Root,Mat,A,Fans);break;
                case 10: case 11: case 12: case 13: Sign(A.C==999.?ClimbPlates:B,A);break;
                case 16:
                    if(A.Label.IsNumeric()){
                        const FOsloFrame F(Path,FCString::Atoi(*A.Label));
                        OsloSideStreet(B,A,F);
                    }
                    break;
                case 15:{
                    Detail(B,A);
                    const V In=Dir(A.Yaw);
                    DrivStreet::Add(Root,(A.P+In*1.75+Z*7.22)*100.,In);
                    break;
                }
                case 14: case 17: case 18: Detail(B,A);break;
                case 19: Landscape.Draw(Soil,A);break;
                case 20: Church(B,A);break;
                case 21: Cabin(B,A);break;
                case 22: case 23: case 24: Sign(B,A);break;
                case 30: if(A.Label==TEXT("PITCH") || A.Label==TEXT("SPORTSSTUE"))GrefsenSite(B,A);else MaridalenArt(B,A);break;
                default: break;
            }
        }
        ClimbPlates.Submit(World,Mat,500.);
        B.Submit(Root,Mat,1350.);
        if(Canopy)FoliageDetail.Submit(Root,Canopy,415.);
        if(Canopy)FarLeaves.Submit(Root,Canopy,1400.);
        Soil.Submit(Root,Ground,4200.);
    }
    if(!Through && !Network){
        VergeProfile.SetNum(Path.Num());
        for(const auto& Street:Roads)for(const auto& Row:Street)
            VergeProfile[Row.Index]={float(Row.Width),Row.Flags};
    }
    Props.Empty();Roads.Empty();
}

void FDrivValley::Update(double S,double Time,const FVector& Rider,const TArray<FVector>& Path)
{
    // Hide the original climb's decorative distant skyline while in the valley.
    if(Ring) ValleyArt::MoveFleet(*this,Path,S,Time);
    if(Enebakk) ValleyArt::EnebakkTransit::MoveMetro(*this,Time,Rider);
    const bool Show=!North && S>Climb-833.;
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
