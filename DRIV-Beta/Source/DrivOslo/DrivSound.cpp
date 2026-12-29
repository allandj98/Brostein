#include "DrivGameMode.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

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
    if (bTrack)
    {
        // Soft rolling noise, filtered by the wooden deck. One second of
        // continuous stereo PCM, pitched from the rider's actual velocity.
        ForestPCM.SetNumUninitialized(DrivForest::BytesPerSecond);
        int16* Frames=reinterpret_cast<int16*>(ForestPCM.GetData());
        FRandomStream Seed(250);
        double Low=0.,High=0.;
        for(int32 I=0;I<DrivForest::Rate;++I)
        {
            const double Noise=Seed.FRand()*2.-1.;
            Low+=.042*(Noise-Low);
            High+=.003*(Low-High);
            const double T=double(I)/DrivForest::Rate;
            const double Seam=FMath::Min(1.,FMath::Min(T,1.-T)*220.);
            const double Wheel=FMath::Sin(2.*PI*5.*T);
            const double Hiss=(Low-High)*(.92+.08*Wheel)+.017*Noise;
            Frames[2*I]=int16(Seam*13000.*Hiss);
            Frames[2*I+1]=int16(Seam*13000.*(Hiss+.008*(Seed.FRand()*2.-1.)));
        }
    }
    else if (!FFileHelper::LoadFileToArray(ForestPCM, *File) ||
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
    ForestAudio = UGameplayStatics::CreateSound2D(
        this, ForestWave.Get(), 0.211f, 1.f, 0.f, nullptr, false, false);
    if (!ForestAudio)
    {
        StopForest();
        return;
    }
    UpdateForest();
}

void ADrivPawn::UpdateForest()
{
    if (!IsValid(ForestAudio.Get()) || !IsValid(ForestWave.Get()) || ForestPCM.IsEmpty())
    {
        return;
    }
    if (bTrack)
    {
        ForestAudio->SetVolumeMultiplier(float(FMath::Clamp(Speed*.01612,0.,.2852)));
        ForestAudio->SetPitchMultiplier(float(.65+FMath::Min(1.,Speed*.044)));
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

    // Write from the game thread only. Refill in quarter-second blocks and
    // leave over a second of headroom before the next block is required.
    int32 Queued = ForestWave->GetAvailableAudioByteCount();
    while (Queued < 6 * DrivForest::ChunkBytes)
    {
        const int32 Count = FMath::Min(DrivForest::ChunkBytes, ForestPCM.Num() - ForestCursor);
        if(!bTrack && !bKopparen && !bLyse){
            // Mix into a private quarter-second block. Replaying the base
            // ambience must never repeat the last horn or accumulate rain.
            TArray<uint8> Block;
            Block.Append(ForestPCM.GetData()+ForestCursor,Count);
            Atmos.Sound(reinterpret_cast<int16*>(Block.GetData()),Count/DrivForest::FrameBytes,DrivForest::Rate);
            ForestWave->QueueAudio(Block.GetData(),Count);
        }else ForestWave->QueueAudio(ForestPCM.GetData()+ForestCursor,Count);
        Queued += Count;
        ForestCursor = (ForestCursor + Count) % ForestPCM.Num();
    }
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

void FOsloWeather::Sound(int16* Frames,int Count,int Rate)
{
    if(!Active || !Frames || Rate<=0)return;
    const double Air=Indoors?0.:FMath::Min(1.,std::abs(Headwind)*.18+std::abs(Crosswind)*.12);
    const double Water=Rain*(Season==2?.12:1.);
    auto Noise=[&](){NoiseSeed=1664525U*NoiseSeed+1013904223U;return double(NoiseSeed>>8)/8388608.-1.;};
    const double Attenuation=Indoors?.19:Season==2?.44:1.-.42*Water;
    for(int I=0;I<Count;++I){
        SoundLevel+=.00024*(Water-SoundLevel);
        const double Hiss=Noise();
        Low+=.032*(Hiss-Low);
        Drop*=.968;
        if(Noise()>.9989)Drop=.45+.55*Noise();
        double Horn=0.;
        if(AudioHorn>0.){
            const bool Ship=HornType==1;
            const double Age=(Ship?1.42:.48)-AudioHorn;
            const double Fade=FMath::SmoothStep(0.,.06,Age)*FMath::SmoothStep(0.,.135,AudioHorn);
            const double Phase=UE_TWO_PI*Age*(Ship?139.:388.);
            Horn=Fade*(Ship?4300.:3200.)*(std::sin(Phase)+.47*std::sin(Phase*1.208)+.21*std::sin(Phase*2.));
            AudioHorn-=1./Rate;
        }
        const double Mix=Horn+Air*Low*1500.+SoundLevel*(1300.*(Hiss-Low)+3700.*Drop*Noise());
        for(int J=0;J<2;++J){
            int16& Sample=Frames[2*I+J];
            Sample=int16(FMath::Clamp(Sample*Attenuation+Mix+SoundLevel*Noise()*475.,-31500.,31500.));
        }
    }
}

void ADrivPawn::StopForest()
{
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
