#include "DrivTram.inl"
namespace OsloTransit
{
struct FDirection
{
    TArray<FVector> Rail;
    TWeakObjectPtr<UProceduralMeshComponent> Cars[5];
    int32 Reference=0;
    double FilmStart=0.;
    FVector At(double S) const
    {
        const int32 I=FMath::Clamp(FMath::FloorToInt32(S),0,Rail.Num()-2);
        return Rail[I]+(Rail[I+1]-Rail[I])*(S-I);
    }
    void Move(double Centre,bool Active)
    {
        constexpr double Offset[]={13.085,5.69,0.,-5.69,-13.085};
        constexpr double Half[]={3.995,3.40,2.29,3.40,3.995};
        for(int32 I=0;I<5;++I)
        {
            UProceduralMeshComponent* Part=Cars[I].Get();
            if (!Part) continue;
            const bool Visible=Active && Centre>=17.1 && Centre<=Rail.Num()-18.1;
            if(Part->IsVisible()!=Visible)Part->SetVisibility(Visible);
            if(!Visible)continue;
            double S=Centre+Offset[I];
            FVector A=At(S-Half[I]), B=At(S+Half[I]);
            Part->SetWorldLocationAndRotation((A+B)*.5,(B-A).Rotation());
        }
    }
};
struct FFleet
{
    TWeakObjectPtr<UProceduralMeshComponent> Owner;
    FDirection Dir[2];
    double Start=-1.;
    int32 LastShot=-1;
    bool Ready=false;
    void Init(UProceduralMeshComponent* Parent)
    {
        Owner=Parent;Start=-1.;LastShot=-1; Ready=false;
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("DrivData/trams.bin"))))return;
        FMemoryReader File(Bytes);
        UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
        for(int32 D=0;D<2;++D)
        {
            int32 N=0;FDirection& Line=Dir[D];
            File<<N<<Line.Reference;
            if (N<100 || N>15000 || Line.Reference<0 || Line.Reference>=N) return;
            Line.Rail.Reset(N);
            for(int32 K=0;K<N;++K)
            {
                float X=0,Y=0,Z=0; File<<X<<Y<<Z;
                Line.Rail.Emplace(X*100.,Y*100.,Z*100.);
            }
            if(File.IsError()) return;
            for(int32 K=0;K<5;++K)
            {
                UProceduralMeshComponent* Part=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
                Line.Cars[K]=Part;
                Part->SetupAttachment(Parent);
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetCanEverAffectNavigation(false);
                Part->SetMaterial(0,Mat);
                Part->SetVisibility(false);
                DrivScenery::FBatch Car;
                MakeOsloTram(Car,K,D==0);
                Part->CreateMeshSection(0,Car.Points,Car.Indices,Car.Normals,TArray<FVector2D>(),Car.Colors,TArray<FProcMeshTangent>(),false);
                Part->RegisterComponent();
            }
        }
        Ready=File.AtEnd();
        UE_LOG(LogTemp,Display,TEXT("DRIV: Ekeberg line, %d and %d samples. Offset 450 seconds, repeat 900."),Dir[0].Rail.Num(),Dir[1].Rail.Num());
    }
};
}
void UpdateOsloTrams(UProceduralMeshComponent* Parent,double Clock,double Metres,int32 Shot,const FVector& RiderPoint,double Elapsed)
{
    static OsloTransit::FFleet Fleet;
    if(Fleet.Owner.Get()!=Parent)Fleet.Init(Parent);
    if(!Fleet.Ready)return;
    // First pass is phased from the approach to the roundabout. Subsequent
    // laps keep the original clock. Pausing the ride pauses the service.
    if(Clock<Fleet.Start) Fleet.Start=-1.;
    if(Fleet.Start<0. && Metres>=Oslo::Gate-85.) Fleet.Start=Clock;
    constexpr double Velocity=8.5;
    for(int32 D=0;D<2;++D)
    {
        auto& Line=Fleet.Dir[D];
        const double Mid=Fleet.Start+108.+(D==0 ? 450. : 0.);
        const double Time=Clock-Mid;
        double Centre=Line.Reference+Velocity*(Time-900.*std::floor(Time/900.+.5));
        bool Active=Fleet.Start>=0.;
        // The cut reel restages the two same vehicles for short inspection shots.
        if(Shot>=0)
        {
            if(Shot!=Fleet.LastShot)
            {
                int32 Index=0;double Min=1.e22;
                for(int32 K=0;K<Line.Rail.Num();++K)
                {
                    double Dist=FVector::DistSquared2D(RiderPoint,Line.Rail[K]);
                    if(Dist<Min){Index=K;Min=Dist;}
                }
                Line.FilmStart=Index;
            }
            Centre=Line.FilmStart+(D==0 ? 9. : -38.)+Velocity*Elapsed;
            Active=D==0 ? (Shot==4 || Shot==11) : (Shot==2 || Shot==3);
        }
        Line.Move(Centre,Active);
    }
    Fleet.LastShot=Shot;
}
