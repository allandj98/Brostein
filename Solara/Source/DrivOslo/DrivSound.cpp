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
        ForestWave->QueueAudio(ForestPCM.GetData() + ForestCursor, Count);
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
