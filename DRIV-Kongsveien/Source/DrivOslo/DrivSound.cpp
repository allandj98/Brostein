#include "DrivGameMode.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#if __has_include("U3Settings.h") && __has_include("U3Mix.h")
#include "InputCoreTypes.h"
#include "U3Settings.h"
#include "U3Mix.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#define U3_KONG_MIX 1
#else
#define U3_KONG_MIX 0
#endif

namespace DrivForest
{
    // Interleaved left/right, signed PCM16 LE. The ends are crossfaded
    // offline, so the audio thread only needs to consume complete frames.
    constexpr int32 Rate = 44100;
    constexpr int32 Channels = 2;
    constexpr int32 FrameBytes = Channels * sizeof(int16);
    constexpr int32 BytesPerSecond = Rate * FrameBytes;
    constexpr int32 ChunkBytes = BytesPerSecond / 4;
}

void ADrivPawn::StartForest()
{
    StopForest();
    const FString File = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("DrivData/forest.pcm"));
    if (!FFileHelper::LoadFileToArray(ForestPCM, *File) ||
        ForestPCM.Num() < DrivForest::ChunkBytes ||
        ForestPCM.Num() % DrivForest::FrameBytes != 0)
    {
        ForestPCM.Empty();
        UE_LOG(LogTemp, Warning, TEXT("DRIV: Missing or invalid forest ambience at %s"), *File);
        return;
    }

    ForestWave = NewObject<USoundWaveProcedural>(this);
    ForestWave->SetSampleRate(DrivForest::Rate);
    ForestWave->NumChannels = DrivForest::Channels;
    ForestWave->Duration = INDEFINITELY_LOOPING_DURATION;
    ForestWave->bLooping = false; // The PCM queue loops, never the component.
#if U3_KONG_MIX
    U3Mix=MakeShared<FU3Mix>();
    ForestAudio=UGameplayStatics::CreateSound2D(this,ForestWave.Get(),1.f,1.f,0.f,nullptr,false,false);
#else
    ForestAudio=UGameplayStatics::CreateSound2D(this,ForestWave.Get(),.211f,1.f,0.f,nullptr,false,false);
#endif
    if (!ForestAudio)
    {
        StopForest();
        return;
    }
    UpdateForest();
}

void ADrivPawn::U3TrainingCue(bool End)
{
#if U3_KONG_MIX
    if(U3Mix && !bMuted && !bPausedRide && bDataReady)U3Mix->Cue(End);
#endif
}
void ADrivPawn::UpdateForest()
{
    if (!IsValid(ForestAudio.Get()) || !IsValid(ForestWave.Get()) || ForestPCM.IsEmpty())
    {
        return;
    }
    if (bMuted || bPausedRide || !bDataReady)
    {
        if (bForestStarted && !bForestPaused)
        {
            ForestAudio->SetPaused(true);
            bForestPaused = true;
        }
        return;
    }

#if U3_KONG_MIX
    if(!U3Mix || !Cam || !Rider)return;
    auto& Mix=*U3Mix;
    auto& C=Mix.In;
    const auto& Settings=U3::Get();
    for(int32 J=0;J<9;++J)C.Bus[J]=FU3Mix::Unit(Settings.Volume[J]);
    C.Speed=Speed;C.Rpm=Rpm;C.Drive=Drive.Rpm;C.Standing=Effort.Stance(0);
    C.Load=FU3Mix::Unit(Power/490.);
    C.Bike=Session.Bike.AeroPct>=19.?2:Session.Bike.Kg>8.5?1:0;
    C.Gravel=Session.bGravel;
    C.City=Metres>Oslo::Gate && Metres<Oslo::Top?.44:.89;
    C.Forest=1.-C.City;
    C.Shore=1.-FMath::SmoothStep(650.,800.,Metres);
    const FVector Eye=Cam->GetComponentLocation();
    const FVector Right=Cam->GetRightVector();
    const FVector BikeDelta=(Rider->GetComponentLocation()+FVector(0.,0.,76.)-Eye)*.01;
    C.Near=.21+.93/(1.+.024*BikeDelta.SizeSquared());
    C.BikePan=.46*FVector::DotProduct(BikeDelta/FMath::Max(1.,BikeDelta.Size()),Right);
    const double Dt=Seconds-Mix.LastTime;
    const bool Joined=Mix.Started && Dt>0. && Dt<.34;
    C.Pack={};C.Car={};
    for(const auto& Other:Pacers){
        if(!Other || !Other->IsVisible())continue;
        const FVector Point=Other->GetComponentLocation();
        const FVector Delta=(Point-Eye)*.01;
        const double Level=1./(1.+Delta.SizeSquared()/25.);
        if(Level>C.Pack.Level)
            C.Pack={Level,.72*FVector::DotProduct(Delta.GetSafeNormal(),Right),1.};
    }
    FVector Vehicle=FVector::ZeroVector;
    if(Traffic.SoundCar(Vehicle)){
        const FVector Delta=(Vehicle-Eye)*.01;
        const double D=Delta.Size();
        const double Radial=Joined && Mix.CarKey?FMath::Clamp((D-Mix.LastCarDistance)/Dt,-49.,49.):0.;
        C.Car={1./(1.+D*D/81.),.73*FVector::DotProduct(Delta.GetSafeNormal(),Right),343./(343.+Radial)};
        Mix.CarKey=1;Mix.LastCarDistance=D;
    }else Mix.CarKey=0;
    if(Joined){
        if(Mix.LastGear>0 && Session.TrainerGear>0 && Mix.LastGear!=Session.TrainerGear)Mix.ShiftLevel=1.;
        if(Session.Stream.U2Kind<0 && ((ClimbTimer.bFinished && !Mix.Finished) || Lap>Mix.LastLap))Mix.Cue(true);
        else if(Session.Stream.U2Kind<0 && ClimbTimer.bRunning && !Mix.Running)Mix.Cue(false);
        C.Brake=FMath::SmoothStep(.62,2.42,(Mix.LastSpeed-Speed)/Dt-9.80665*Grade*.01)*FU3Mix::Unit(Speed/4.);
    }else C.Brake=0.;
    Mix.Started=true;Mix.LastGear=Session.TrainerGear;Mix.LastLap=Lap;
    Mix.LastTime=Seconds;Mix.LastSpeed=Speed;Mix.Finished=ClimbTimer.bFinished;Mix.Running=ClimbTimer.bRunning;
    int32 Left=4*FU3Mix::Block-ForestWave->GetAvailableAudioByteCount()/DrivForest::FrameBytes;
    int16 Output[FU3Mix::Block*2];
    while(Left>0){
        const int32 Frames=FMath::Min(FMath::Min(Left,FU3Mix::Block),(ForestPCM.Num()-ForestCursor)/DrivForest::FrameBytes);
        Mix.Render(Output,Frames,reinterpret_cast<const int16*>(ForestPCM.GetData()+ForestCursor));
        ForestWave->QueueAudio(reinterpret_cast<const uint8*>(Output),Frames*DrivForest::FrameBytes);
        ForestCursor=(ForestCursor+Frames*DrivForest::FrameBytes)%ForestPCM.Num();
        Left-=Frames;
    }
#else
    int32 Queued = ForestWave->GetAvailableAudioByteCount();
    while (Queued < 6 * DrivForest::ChunkBytes)
    {
        const int32 Count = FMath::Min(DrivForest::ChunkBytes, ForestPCM.Num() - ForestCursor);
        ForestWave->QueueAudio(ForestPCM.GetData() + ForestCursor, Count);
        Queued += Count;
        ForestCursor = (ForestCursor + Count) % ForestPCM.Num();
    }
#endif
    if (!bForestStarted)
    {
        ForestAudio->FadeIn(0.8f, 1.f, 0.f);
        bForestStarted = true;
    }
    else if (bForestPaused)
    {
        ForestAudio->SetPaused(false);
        bForestPaused = false;
    }
}

void ADrivPawn::StopForest()
{
    U3Mix.Reset();
    if (IsValid(ForestAudio.Get()))
    {
        ForestAudio->Stop();
        ForestAudio->DestroyComponent();
    }
    ForestAudio = nullptr;
    ForestWave = nullptr;
    ForestPCM.Empty();
    ForestCursor = 0;
    bForestStarted = false;
    bForestPaused = false;
}
