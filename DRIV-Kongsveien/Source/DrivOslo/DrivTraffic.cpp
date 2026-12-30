#include "DrivTraffic.h"
#if __has_include("U3Settings.h")
#include "InputCoreTypes.h"
#include "U3Settings.h"
#endif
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
};
}

struct FDrivStreetScene
{
    FRandomStream Dice;
    double Time=0., LastPosition=0., Direction=1., CarWait=0., CarGap=0., CarTravel=0., StopTime=0.;
    double LineUntil=-1., AudioUntil=-1.;
    bool Demo=false, Stopping=false, Pass=false, CarSpoke=false, Displayed=false;
    FString Line;
    TArray<UProceduralMeshComponent*> Parts;
    UProceduralMeshComponent *Car=nullptr,*Arm=nullptr,*Rims[4]{},*Bike=nullptr,*Standing=nullptr,*Jet=nullptr;
    DrivStreet::FVoice DriverSpeech;
    TWeakObjectPtr<UAudioComponent> Playing;
    bool AudioPaused=false;
    float VoiceGain()const{
#if __has_include("U3Settings.h")
        const auto& Settings=U3::Get();
        return .608f*Settings.Volume[0]*Settings.Volume[4];
#else
        return .608f;
#endif
    }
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
    void Init(ADrivPawn& P)
    {
        Demo=FParse::Param(FCommandLine::Get(),TEXT("DrivStreetDemo")) && !P.bSensorOnly;
        if(P.Session.IsOpen() && !P.Session.bCheck && !Demo)
            CaptionFile=P.Session.File+TEXT(".speak");
        Dice.Initialize(Demo?2197:FMath::Rand());
        LastPosition=P.Metres;
        Direction=P.bReturning?-1.:1.;
        CarWait=Demo?6.:Dice.FRandRange(36.f,121.f);
        DriverSpeech.Read(TEXT("driver.wav"));
        if(Demo) UE_LOG(LogTemp,Display,TEXT("DRIV STREET driver speech=%d"),int(DriverSpeech.Hz>0));
    }
    void Audio(bool Pause,bool Mute)
    {
        const float Level=VoiceGain();
        if(bReading && (Pause || Mute || Level<=0.f)) Caption(-1);
        if(UAudioComponent* A=Playing.Get())
        {
            A->SetVolumeMultiplier(Level);
            if(Mute || Time>=AudioUntil) { A->Stop(); Playing.Reset(); }
            else if(AudioPaused!=Pause) { A->SetPaused(Pause); AudioPaused=Pause; }
        }
    }
    void DriverCall(ADrivPawn& P)
    {
        // Driver caption 4 is shared with the Windows speech fallback.
        Line=TEXT("Ferrari   ·   Get the [BEEP] out of the road!");
        const auto& Clip=DriverSpeech;
        LineUntil=Time+FMath::Max(3.,Clip.Duration+.4);
        if(Demo)UE_LOG(LogTemp,Display,TEXT("DRIV STREET %.2f %s"),Time,*Line);
        if(P.bMuted || VoiceGain()<=0.f) return;
        if(!Clip.Bytes.Num()) { Caption(4); return; }
        Audio(false,true);
        USoundWaveProcedural* Voice=NewObject<USoundWaveProcedural>(&P);
        Voice->SetSampleRate(Clip.Hz);
        Voice->NumChannels=Clip.Channels;
        Voice->Duration=float(Clip.Duration);
        Voice->bLooping=false;
        Voice->QueueAudio(Clip.Bytes.GetData(),Clip.Bytes.Num());
        AudioPaused=false;
        Playing=UGameplayStatics::SpawnSound2D(&P,Voice,VoiceGain());
        AudioUntil=Time+Clip.Duration+.3;
    }
    void HideCar()
    {
        Pass=false;
        if(!Car)return;
        Car->SetVisibility(false); Arm->SetVisibility(false);
        for(auto* M:Rims)M->SetVisibility(false);
    }
    void Drive(ADrivPawn& P,const DrivStreet::FRoad& Road,UMaterialInterface* Material,double Dt)
    {
        const double End=(Road.Path.Num()-1)*2.;
        const double Ahead=Direction>0.?End-P.Metres:P.Metres;
        if(!Pass)
        {
            CarWait-=Dt;
            if(CarWait>0. || Stopping || Ahead<108. || (!Demo && (P.Metres<22. || End-P.Metres<22. || P.Speed<2.)))return;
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
            DriverCall(P);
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
    void Roadside(ADrivPawn& P,const DrivStreet::FRoad& Road,UProceduralMeshComponent* Rider,UCameraComponent* Cam,const FDrivRoadBike& Model,FDrivRiders& Pack)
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
        Scene->Init(P);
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

bool FDrivTraffic::SoundCar(FVector& Source)const
{
    if(!Scene || !IsValid(Scene->Car) || !Scene->Car->IsVisible())return false;
    Source=Scene->Car->GetComponentLocation();
    return true;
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
        Scene->Init(P);
    }
    FDrivStreetScene& S=*Scene;
    Dt=FMath::Clamp(Dt,0.,.25);
    if(S.Direction!=(P.bReturning?-1.:1.) || FMath::Abs(S.LastPosition-P.Metres)>65.)
    {
        S.HideCar();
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
    const DrivStreet::FRoad Road{P.Path};
    if (P.GroupRide.Active()) return; // No passing cars in group rides.
    S.Drive(P,Road,P.Rider->GetMaterial(0),Dt);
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
        Scene->Roadside(P,DrivStreet::FRoad{P.Path},P.Rider.Get(),P.Cam.Get(),P.HeroBuffers.RoadBike,P.PackBuffers);
}

FString FDrivTraffic::Message() const
{
    if(!Scene)return FString();
    if(Scene->Stopping)return TEXT("Pissestopp    ·    P for å sykle videre");
    if(Scene->LineUntil>Scene->Time)return Scene->Line;
    return FString();
}
