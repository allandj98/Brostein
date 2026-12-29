#include "DrivTraffic.h"
#include "DrivGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "DrivTrafficArt.inl"

namespace DrivStreet
{
using FMesh=UProceduralMeshComponent;
struct FGuest { const TCHAR* Name; double Watts,Kg,CdA; int32 Colour; };
// Fictional opponents, displayed watts are sustained game presets.
static const FGuest Guests[]={
    {TEXT("Liv Berg"),115.,73.,.39,3},
    {TEXT("Noah Vik"),175.,82.,.36,4},
    {TEXT("Maja Dahl"),230.,65.,.33,7},
    {TEXT("Leon Sol"),305.,77.,.32,8},
    {TEXT("Aksel Ro"),365.,71.,.30,5},
    {TEXT("Luka Vrh"),430.,66.,.285,2}};
static const TCHAR* Lines[]={
    TEXT("Eyy jonge!"),TEXT("God tur!"),TEXT("Fantastisk vær vi har!"),TEXT("Stå på kompis!"),
    TEXT("Get the [BEEP] out of the road!")};

struct FCyclist
{
    FMesh* Mesh=nullptr;
    bool Ready=false, Riding=false, Waves=false, Said=false;
    int32 Id=0, Greeting=0;
    double Station=0., Speed=0., Travel=0., Crank=0., Wait=0., Age=0., LastFrame=-1.;
    double WaveTime=-1., Offset=0.;
    FDrivBodyDrive Body;
};

// Repose the original 18-ring left arm using two rigid bone rotations,
// with the forearm and glove following the elbow through a casual wave.
// No offsets from a preceding frame survive the next sample.
struct FWave
{
    int32 Rings[19][9]{};
    TArray<int32> Glove;
    bool Bind(const FDrivMotion& Clip)
    {
        if (Clip.Verts!=6164 || Clip.Indices!=31092 || Clip.Shirt!=5954 || Clip.Split!=30000) return false;
        uint32 Signature=2166136261u;
        for(uint32 K=0;K<Clip.Indices;++K) Signature=(Signature^Clip.Index(K))*16777619u;
        if(Signature!=0x832eced5u) return false;
        const int32 Start=26196;
        for(int32 R=0;R<=18;++R)
        for(int32 J=0;J<9;++J)
            Rings[R][J]=Clip.Index(Start+6*(9*FMath::Min(R,17)+J)+(R==18?2:0));
        for(int32 I=Start+972;I<Start+1272;++I)Glove.AddUnique(int32(Clip.Index(I)));
        return true;
    }
    void Apply(FDrivRiders& Riders,double T) const
    {
        if(T<0. || T>=1.88) return;
        const double Weight=FMath::SmoothStep(0.,.43,T)*(1.-FMath::SmoothStep(1.33,1.88,T));
        auto& P=Riders.Positions[0];
        auto& N=Riders.Normals[0];
        const auto Centre=[&](int32 R)
        {
            FVector Sum=FVector::ZeroVector;
            for(int32 I:Rings[R])Sum+=P[I];
            return Sum/9.;
        };
        const FVector A=Centre(2),E=Centre(11),W=Centre(18);
        const FQuat Upper=FQuat::Slerp(FQuat::Identity,
            FQuat::FindBetweenNormals((E-A).GetSafeNormal(),FVector(.18,-.91,-.47).GetSafeNormal()),Weight);
        const FVector NewElbow=A+Upper.RotateVector(E-A);
        const FVector Direction=FVector(.56,-.24+.34*std::sin(11.7*T),.88).GetSafeNormal();
        const FQuat Lower=FQuat::Slerp(FQuat::Identity,
            FQuat::FindBetweenNormals((W-E).GetSafeNormal(),Direction),Weight);
        const auto Place=[&](int32 I,double Blend,double Follow)
        {
            const FVector Q=A+Upper.RotateVector(P[I]-A);
            const FVector R=NewElbow+Lower.RotateVector(P[I]-E);
            const FVector M=Upper.RotateVector(N[I]), L=Lower.RotateVector(N[I]);
            P[I]=FMath::Lerp(P[I],FMath::Lerp(Q,R,Blend),Follow);
            N[I]=FMath::Lerp(N[I],FMath::Lerp(M,L,Blend),Follow).GetSafeNormal();
        };
        for(int32 R=0;R<=18;++R)
            for(int32 I:Rings[R]) Place(I,FMath::SmoothStep(9.,13.,double(R)),FMath::SmoothStep(0.,3.,double(R)));
        for(int32 I:Glove) Place(I,1.,1.);
    }
};

struct FVoice
{
    TArray<uint8> Bytes;
    int32 Hz=0,Channels=0;
    double Duration=0.;
    void Read(const FString& Name)
    {
        TArray<uint8> File;
        const FString Path=FPaths::ProjectContentDir()/TEXT("DRIVVoice")/Name;
        if(!FFileHelper::LoadFileToArray(File,*Path) || File.Num()<44 || File.Num()>8000000) return;
        const uint8* Data=File.GetData();
        if(FMemory::Memcmp(Data,"RIFF",4) || FMemory::Memcmp(Data+8,"WAVE",4))return;
        for(int32 Pos=12;Pos<=File.Num()-8;)
        {
            const uint8* Chunk=Data+Pos;
            const uint32 Len=FDrivMotion::Word(Chunk+4);
            if(Len>uint32(File.Num()-Pos-8))return;
            if(FMemory::Memcmp(Chunk,"fmt ",4)==0 && Len>=16)
            {
                if(Chunk[8]!=1 || Chunk[9]!=0 || Chunk[22]!=16 || Chunk[23]!=0) return;
                Channels=Chunk[10]+256*Chunk[11];
                Hz=int32(FDrivMotion::Word(Chunk+12));
                if(Channels<1 || Channels>2 || Hz<8000 || Hz>96000)return;
            }
            if(FMemory::Memcmp(Chunk,"data",4)==0 && Channels && Hz && Len && !(Len%(2*Channels)))
            {
                Bytes.Append(Chunk+8,int32(Len));
                Duration=double(Len)/(2.*Hz*Channels);
                return;
            }
            Pos+=8+int32(Len)+int32(Len&1);
        }
    }
};

struct FRoad
{
    const TArray<FVector>& Path;
    FVector At(double S) const
    {
        const double U=S*.5;
        const int32 I=FMath::Clamp(FMath::FloorToInt32(U),0,Path.Num()-2);
        return Path[I]+(Path[I+1]-Path[I])*(U-I);
    }
    FVector Axis(double S,double D) const
    {
        return (At(S+1.45*D)-At(S-1.45*D)).GetSafeNormal();
    }
    FVector Point(double S,double D,double Lane) const
    {
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Axis(S,D)).GetSafeNormal();
        return At(S)+Across*(Lane*100.)-FVector::UpVector*(2.8*FMath::Square(Lane/3.35));
    }
    double Bend(double S,double D) const
    {
        return FVector::CrossProduct(Axis(S-3.*D,D),Axis(S+3.*D,D)).Z/6.;
    }
};
}

struct FDrivStreetScene
{
    FRandomStream Dice;
    double Time=0., LastPosition=0., Direction=1., CarWait=0., CarGap=0., CarTravel=0., StopTime=0.;
    double LineUntil=-1., AudioUntil=-1.;
    bool Demo=false, Stopping=false, Pass=false, CarSpoke=false, Valid=false, Displayed=false;
    int32 Previous=-1;
    FString Line, Nearby;
    TArray<UProceduralMeshComponent*> Parts;
    UProceduralMeshComponent *Car=nullptr,*Arm=nullptr,*Rims[4]{},*Bike=nullptr,*Standing=nullptr,*Jet=nullptr;
    DrivStreet::FCyclist Along, Opposite;
    DrivStreet::FVoice Speech[5];
    TWeakObjectPtr<UAudioComponent> Playing;
    bool AudioPaused=false;
    FString CaptionFile;
    bool bReading=false;
    // Announce only game-defined text. The Windows launcher can read captions
    // aloud when a packaged character recording is not installed.
    void Caption(int32 Id)
    {
        if (CaptionFile.IsEmpty()) return;
        const FString DataLine=FString::Printf(TEXT("%llu|%d"),static_cast<unsigned long long>(FPlatformTime::Cycles64()),Id);
        if(FFileHelper::SaveStringToFile(DataLine,*CaptionFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            bReading=Id>=0;
    }
    TArray<uint8> Data;
    FDrivRiders Pack;
    DrivStreet::FWave Wave;
    UProceduralMeshComponent* Part(ADrivPawn& P,UMaterialInterface* Material)
    {
        auto* M=NewObject<UProceduralMeshComponent>(&P);
        P.AddInstanceComponent(M);
        M->SetupAttachment(P.GetRootComponent());
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetVisibility(false);
        M->SetCastShadow(true);
        M->SetMaterial(0,Material);
        M->SetMaterial(1,Material);
        M->RegisterComponent();
        Parts.Add(M);
        return M;
    }
    void Init(ADrivPawn& P,UMaterialInterface* Material)
    {
        Demo=FParse::Param(FCommandLine::Get(),TEXT("DrivStreetDemo")) && !P.bSensorOnly;
        if(P.Session.IsOpen() && !P.Session.bCheck && !Demo)
            CaptionFile=P.Session.File+TEXT(".speak");
        Dice.Initialize(Demo?2197:FMath::Rand());
        LastPosition=P.Metres;
        Direction=P.bReturning?-1.:1.;
        CarWait=Demo?6.:Dice.FRandRange(36.f,121.f);
        Along.Wait=Demo?30.:1.;
        Opposite.Wait=Demo?.01:Dice.FRandRange(7.f,28.f);
        const FString Path=FPaths::ProjectContentDir()/TEXT("DrivData/peloton.drv");
        Valid=FFileHelper::LoadFileToArray(Data,*Path) && Pack.Build(Data.GetData(),Data.Num(),true) && Wave.Bind(Pack.Clip);
        if(!Valid) UE_LOG(LogTemp,Warning,TEXT("DRIV: Missing or unsupported peloton.drv, solo encounters disabled."));
        Along.Mesh=Part(P,Material);
        Opposite.Mesh=Part(P,Material);
        for(int32 I=0;I<5;++I)
            Speech[I].Read(I==4?FString(TEXT("driver.wav")):FString::Printf(TEXT("g%d.wav"),I));
        if(Demo) UE_LOG(LogTemp,Display,TEXT("DRIV STREET loaded=%d speech=%d%d%d%d%d"),int(Valid),
            int(Speech[0].Hz>0),int(Speech[1].Hz>0),int(Speech[2].Hz>0),int(Speech[3].Hz>0),int(Speech[4].Hz>0));
    }
    void Audio(bool Pause,bool Mute)
    {
        if(bReading && (Pause || Mute)) Caption(-1);
        if(UAudioComponent* A=Playing.Get())
        {
            if(Mute || Time>=AudioUntil) { A->Stop(); Playing.Reset(); }
            else if(AudioPaused!=Pause) { A->SetPaused(Pause); AudioPaused=Pause; }
        }
    }
    void Speak(ADrivPawn& P,int32 Id,const TCHAR* Name)
    {
        Line=FString::Printf(TEXT("%s   ·   %s"),Name,DrivStreet::Lines[Id]);
        const auto& Clip=Speech[Id];
        LineUntil=Time+FMath::Max(3.,Clip.Duration+.4);
        if(Demo)UE_LOG(LogTemp,Display,TEXT("DRIV STREET %.2f %s"),Time,*Line);
        if(P.bMuted) return;
        if(!Clip.Bytes.Num()) { Caption(Id); return; }
        Audio(false,true);
        USoundWaveProcedural* Voice=NewObject<USoundWaveProcedural>(&P);
        Voice->SetSampleRate(Clip.Hz);
        Voice->NumChannels=Clip.Channels;
        Voice->Duration=float(Clip.Duration);
        Voice->bLooping=false;
        Voice->QueueAudio(Clip.Bytes.GetData(),Clip.Bytes.Num());
        AudioPaused=false;
        Playing=UGameplayStatics::SpawnSound2D(&P,Voice,.608f);
        AudioUntil=Time+Clip.Duration+.3;
    }
    void HideCar()
    {
        Pass=false;
        if(!Car)return;
        Car->SetVisibility(false); Arm->SetVisibility(false);
        for(auto* M:Rims)M->SetVisibility(false);
    }
    void Encounter(ADrivPawn& P,const DrivStreet::FRoad& Road,DrivStreet::FCyclist& B,
                   bool Coming,double Dt)
    {
        if(!Valid)return;
        const double D=Direction*(Coming?-1.:1.);
        const double End=(Road.Path.Num()-1)*2.;
        if(!B.Riding)
        {
            B.Wait-=Dt;
            if(B.Wait>0. || Pass || Stopping)return;
            int32 Choice=Dice.RandRange(0,5);
            if(Choice==Previous) Choice=(Choice+1)%6;
            const bool Behind=!Coming && DrivStreet::Guests[Choice].Watts>P.Power && P.Metres>65.;
            const double Dist=Coming?(Demo?38.:Dice.FRandRange(116.f,186.f)):
                (Behind?-Dice.FRandRange(32.f,52.f):Dice.FRandRange(65.f,105.f));
            B.Station=P.Metres+Dist*Direction;
            if(B.Station<1. || B.Station>=End-1.) { B.Wait=1.; return; }
            Previous=B.Id=Choice;
            B.Riding=true;
            B.Waves=Coming && (Demo || Dice.FRand()<.30f);
            B.Greeting=Dice.RandRange(0,3);
            B.Said=false;
            B.Age=B.Travel=B.Crank=0.;
            B.WaveTime=B.LastFrame=-1.;
            B.Body=FDrivBodyDrive{};
            B.Speed=Demo&&Coming?9.:7.;
            B.Offset=Behind?.40:2.44;
        }
        const DrivStreet::FGuest& G=DrivStreet::Guests[B.Id];
        B.Age+=Dt;
        const double Slope=(Road.At(B.Station+4.*D).Z-Road.At(B.Station-4.*D).Z)*.00125;
        constexpr auto RoadBike=FDrivBikePhysics::For(0);
        const double Total=G.Kg+RoadBike.Kg;
        const double Curve=Road.Bend(B.Station,D);
        const double Limit=FMath::Min(23.,std::sqrt(3.8/FMath::Max(.001,FMath::Abs(Curve))));
        const double Load=Total*9.807*(RoadBike.Rolling(P.Session.bGravel)+Slope)/std::sqrt(1.+Slope*Slope)+.605*G.CdA*B.Speed*B.Speed;
        const double Accel=(.972*G.Watts/FMath::Max(.35,B.Speed)-Load)/(Total+1.6);
        B.Speed=FMath::Clamp(B.Speed+Dt*FMath::Clamp(FMath::Min(Accel,2.5*(Limit-B.Speed)),-5.,2.7),.3,23.);
        const double RPM=B.Speed>16.?0.:FMath::Clamp(56.+.070*G.Watts+1.4*B.Speed,60.,105.);
        B.Body.Step(Dt,B.Speed,RPM,G.Watts,Curve,Road.Bend(B.Station+7.*D,D));
        B.Crank=std::fmod(B.Crank+Dt*RPM/60.,1.);
        B.Travel+=Dt*B.Speed;
        B.Station+=D*Dt*B.Speed;
        const double Gap=(B.Station-P.Metres)*Direction;
        if(B.Station<.5 || B.Station>=End-.5 || Gap<(Coming?-25.:-65.) || Gap>205. || B.Age>205.)
        {
            B.Riding=false;
            B.Mesh->SetVisibility(false);
            B.Wait=Coming?Dice.FRandRange(15.f,48.f):Dice.FRandRange(12.f,35.f);
            return;
        }
        const double Impact=Gap/FMath::Max(1.,B.Speed+P.Speed);
        if(B.Waves && B.WaveTime<0. && Impact<=1.32) B.WaveTime=Time;
        if(B.Waves && !B.Said && Impact<.78)
        {
            B.Said=true;
            Speak(P,B.Greeting,G.Name);
        }
        if(!Coming && FMath::Abs(Gap)<38.)
            Nearby=FString::Printf(TEXT("%s    ·    %.0f W    ·    %.1f W/kg"),G.Name,G.Watts,G.Watts/G.Kg);
        const double Lane=Coming?1.85:B.Offset;
        const FVector At=Road.Point(B.Station,D,Lane);
        FRotator Rot=Road.Axis(B.Station,D).Rotation();
        Rot.Roll=FMath::Clamp(FMath::RadiansToDegrees(std::atan(Curve*B.Speed*B.Speed/9.80665)),-29.,29.);
        B.Mesh->SetWorldLocationAndRotation(At,Rot);
        if(Time-B.LastFrame< (FMath::Abs(Gap)>70.?.1:FMath::Abs(Gap)>32.?.04:0.))return;
        B.LastFrame=Time;
        Pack.Sample(B.Crank,B.Travel,0.f,float(FMath::Clamp(Curve,-.15,.15)),&B.Body,G.Colour);
        if(B.WaveTime>=0.) Wave.Apply(Pack,Time-B.WaveTime);
        for(int32 I=0;I<2;++I)
        {
            if(!B.Ready) B.Mesh->CreateMeshSection(I,Pack.Positions[I],Pack.Indices[I],Pack.Normals[I],
                Pack.UVs[I],Pack.Kit[G.Colour][I],{},false);
            else B.Mesh->UpdateMeshSection(I,Pack.Positions[I],Pack.Normals[I],Pack.UVs[I],Pack.Kit[G.Colour][I],{});
        }
        B.Ready=true;
        B.Mesh->SetVisibility(true);
    }

    void Drive(ADrivPawn& P,const DrivStreet::FRoad& Road,UMaterialInterface* Material,double Dt)
    {
        const double End=(Road.Path.Num()-1)*2.;
        const double Ahead=Direction>0.?End-P.Metres:P.Metres;
        if(!Pass)
        {
            CarWait-=Dt;
            if(CarWait>0. || Stopping || Ahead<108. || (!Demo && (P.Metres<22. || End-P.Metres<22. ||
                Opposite.Riding || (Along.Riding && Along.Offset<1.) || P.Speed<2.)))return;
            if(!Car)
            {
                Car=Part(P,Material);
                Arm=Part(P,Material);
                for(auto& Wheel:Rims)Wheel=Part(P,Material);
                DrivStreetArt::Speedster(Car,Arm,Rims);
            }
            Pass=true;
            CarSpoke=false;
            CarGap=-16.;
            CarTravel=0.;
        }
        // Relative speed eases off alongside the rider and then picks up.
        const double Speed=5.6+7.4*FMath::SmoothStep(4.,24.,CarGap);
        CarGap+=Dt*Speed;
        CarTravel+=Dt*(P.Speed+Speed);
        if(CarGap>104. || CarGap>=Ahead-3.)
        {
            HideCar();
            CarWait=Dice.FRandRange(135.f,365.f);
            return;
        }
        if(!CarSpoke && CarGap>-.6)
        {
            Speak(P,4,TEXT("Ferrari"));
            CarSpoke=true;
        }
        const double S=P.Metres+Direction*CarGap;
        const double Lane=-.54+1.93*FMath::SmoothStep(8.,35.,CarGap);
        const FVector Loc=Road.Point(S,Direction,Lane);
        const FRotator Facing=Road.Axis(S,Direction).Rotation();
        const FQuat Rotation=Facing.Quaternion();
        Car->SetWorldLocationAndRotation(Loc,Rotation);
        Car->SetVisibility(true);
        const double Raise=FMath::SmoothStep(-4.,.7,CarGap)*(1.-FMath::SmoothStep(12.,20.,CarGap));
        const double Flex=Raise*(4.*std::sin(Time*9.));
        Arm->SetWorldLocationAndRotation(Loc+Rotation.RotateVector(FVector(-17,4,109)),
            Rotation*FRotator(-106.*(1.-Raise)+Flex,0.,3.).Quaternion());
        Arm->SetVisibility(true);
        const double Spin=-FMath::RadiansToDegrees(std::fmod(CarTravel/.34,UE_TWO_PI));
        for(int32 I=0;I<4;++I)
        {
            const FVector Local(I<2?-131.:136.,(I%2)?93.:-93.,34.);
            Rims[I]->SetWorldLocationAndRotation(Loc+Rotation.RotateVector(Local),Rotation*FRotator(Spin,0.,0.).Quaternion());
            Rims[I]->SetVisibility(true);
        }
    }
    void EndStop(UProceduralMeshComponent* Rider)
    {
        if(Bike)
        {
            Bike->SetVisibility(false);
            Standing->SetVisibility(false);
            Jet->SetVisibility(false);
        }
        if(Displayed && IsValid(Rider))
        {
            Rider->SetVisibility(true);
            Rider->SetHiddenInGame(false);
            Rider->bCastHiddenShadow=bHiddenShadow;
        }
        Displayed=false;
        Stopping=false;
        StopTime=0.;
    }
    bool bHiddenShadow=false;
    void Roadside(ADrivPawn& P,const DrivStreet::FRoad& Road,UProceduralMeshComponent* Rider,UCameraComponent* Cam,const FDrivRoadBike& Model)
    {
        const FVector F=Road.Axis(P.Metres,Direction);
        const FVector Y=FVector::CrossProduct(FVector::UpVector,F).GetSafeNormal();
        const FVector Up=FVector::UpVector;
        const double Move=FMath::SmoothStep(0.,1.0,StopTime);
        const FVector Verge=Road.Point(P.Metres,Direction,3.06);
        const FVector Park=Road.Point(P.Metres,Direction,1.52+.96*Move)-F*(20.*Move);
        if(StopTime<1.)
        {
            Rider->SetWorldLocation(Park);
        }
        else
        {
            if(!Bike)
            {
                auto* Material=Rider->GetMaterial(0);
                Bike=Part(P,Material);
                Standing=Part(P,Material);
                Jet=Part(P,Material);
                DrivStreetArt::Rest(Standing,Jet,Bike,Rider,Pack,Model);
            }
            if(!Displayed)bHiddenShadow=Rider->bCastHiddenShadow;
            Displayed=true;
            Rider->bCastHiddenShadow=false;
            Rider->SetVisibility(false);
            Bike->SetWorldLocationAndRotation(Park,F.Rotation().Quaternion()*FRotator(0.,0.,-9.).Quaternion());
            Bike->SetVisibility(true);
            const FRotator Away(0.,Y.Rotation().Yaw-8.,0.);
            const double Breath=.42*std::sin(StopTime*2.8);
            Standing->SetWorldLocationAndRotation(Verge,Away);
            Standing->SetWorldScale3D(FVector(1.,1.,1.+Breath*.004));
            Standing->SetVisibility(true);
            Jet->SetWorldLocationAndRotation(Verge,Away+FRotator(0.,3.*std::sin(StopTime*4.),0.));
            Jet->SetWorldScale3D(FVector(.96+Breath*.16,1.,1.));
            Jet->SetVisibility(StopTime>1.45 && StopTime<8.);
        }
        const FVector Eye=Verge-F*282.-Y*335.+Up*146.;
        const FVector Look=Verge+Up*85.-Y*14.;
        Cam->SetWorldLocationAndRotation(FMath::Lerp(Cam->GetComponentLocation(),Eye,Move),
            FQuat::Slerp(Cam->GetComponentQuat(),(Look-Eye).Rotation().Quaternion(),Move));
        Cam->SetFieldOfView(float(FMath::Lerp(double(Cam->FieldOfView),55.,Move)));
    }
};

void FDrivTraffic::Reset(ADrivPawn& P)
{
    if(!Scene)return;
    Scene->Audio(false,true);
    Scene->EndStop(P.Rider.Get());
    for(auto* M:Scene->Parts)
        if(IsValid(M)) M->DestroyComponent();
    Scene.Reset();
}

void FDrivTraffic::ToggleStop(ADrivPawn& P)
{
    if(P.bPausedRide || P.bShowcase || P.IsPhotoTour())return;
    if(!Scene)
    {
        Scene=MakeShared<FDrivStreetScene>();
        Scene->Init(P,P.Rider->GetMaterial(0));
    }
    if(Scene->Stopping) Scene->EndStop(P.Rider.Get());
    else
    {
        Scene->Stopping=true;
        Scene->StopTime=0.;
        P.Speed=0.;
        if(!P.bLive)P.Rpm=0.;
    }
    if(Scene->Demo) UE_LOG(LogTemp,Display,TEXT("DRIV STREET %.2f roadside=%d"),Scene->Time,int(Scene->Stopping));
    P.LastSent=-100.;
}

bool FDrivTraffic::Stopped() const
{
    return Scene && Scene->Stopping;
}

void FDrivTraffic::MapCyclists(const ADrivPawn& P,TArray<FVector,TInlineAllocator<12>>& Points) const
{
    if(P.GroupRide.Active())return; // In group mode the pacer meshes represent online peers.
    auto Add=[&](const UProceduralMeshComponent* Other)
    {
        if(Other && Other->IsVisible())Points.Add(Other->GetComponentLocation());
    };
    if(P.bGroup && !P.bReturning)for(const auto& Other:P.Pacers)Add(Other.Get());
    if(!Scene)return;
    if(Scene->Along.Riding)Add(Scene->Along.Mesh);
    if(Scene->Opposite.Riding)Add(Scene->Opposite.Mesh);
}

void FDrivTraffic::Tick(ADrivPawn& P,double Dt)
{
    if(P.bPausedRide || P.bShowcase || P.IsPhotoTour() || P.Path.Num()<2)
    {
        if(Scene)Scene->Audio(true,P.bMuted);
        return;
    }
    if(!Scene)
    {
        Scene=MakeShared<FDrivStreetScene>();
        Scene->Init(P,P.Rider->GetMaterial(0));
    }
    FDrivStreetScene& S=*Scene;
    Dt=FMath::Clamp(Dt,0.,.25);
    if(S.Direction!=(P.bReturning?-1.:1.) || FMath::Abs(S.LastPosition-P.Metres)>65.)
    {
        S.HideCar();
        S.Along.Mesh->SetVisibility(false);
        S.Opposite.Mesh->SetVisibility(false);
        S.Along.Riding=S.Opposite.Riding=false;
        S.Along.Wait=6.; S.Opposite.Wait=12.;
        S.CarWait=S.Dice.FRandRange(40.f,120.f);
        S.Direction=P.bReturning?-1.:1.;
    }
    S.LastPosition=P.Metres;
    const double Before=S.Time;
    S.Time+=Dt;
    if(S.Demo && ((Before<16. && S.Time>=16. && !S.Stopping) ||
                   (Before<25. && S.Time>=25. && S.Stopping)))ToggleStop(P);
    if(S.Stopping) S.StopTime+=Dt;
    S.Audio(false,P.bMuted);
    S.Nearby.Reset();
    const DrivStreet::FRoad Road{P.Path};
    if (P.GroupRide.Active()) return; // No simulated riders or passing cars in group rides.
    S.Drive(P,Road,P.Rider->GetMaterial(0),Dt);
    S.Encounter(P,Road,S.Along,false,Dt);
    S.Encounter(P,Road,S.Opposite,true,Dt);
}

void FDrivTraffic::Pose(ADrivPawn& P)
{
    if(!Scene)return;
    if(P.IsPhotoTour() || P.bShowcase)
    {
        for(auto* M:Scene->Parts) M->SetVisibility(false);
        Scene->Audio(true,P.bMuted);
        return;
    }
    if(Scene->Stopping)
        Scene->Roadside(P,DrivStreet::FRoad{P.Path},P.Rider.Get(),P.Cam.Get(),P.HeroBuffers.RoadBike);
}

FString FDrivTraffic::Message() const
{
    if(!Scene)return FString();
    if(Scene->Stopping)return TEXT("Pissestopp    ·    P for å sykle videre");
    if(Scene->LineUntil>Scene->Time)return Scene->Line;
    return Scene->Nearby;
}
