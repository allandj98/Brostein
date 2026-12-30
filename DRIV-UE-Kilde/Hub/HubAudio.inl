// One process-wide music stream across the lobby and every riding world.
// Pause holds the cursor. The independent music switch survives a master mute.
static bool MusicOn=true, MasterOff=false, LoadedTrack=false;
static TStrongObjectPtr<UAudioComponent> TrackVoice;
static TArray<uint8> TrackBytes;
static int32 TrackCursor=44;
static double LastAudioChange=-100.;
static FString AudioPath(){
    return (QA.IsEmpty()?FPaths::ProjectSavedDir():QA)/TEXT("DRIV-audio.txt");
}
static void AudioInit(){
    const FString Setting=Read(AudioPath()).TrimStartAndEnd();
    MusicOn=Setting!=TEXT("0 0") && Setting!=TEXT("0 1");
    MasterOff=Setting==TEXT("0 1") || Setting==TEXT("1 1");
}
bool AllMuted(){return MasterOff;}
bool MusicEnabled(){return MusicOn;}
bool AudioHint(){return FPlatformTime::Seconds()-LastAudioChange<2.3;}
void AudioChange(bool Music){
    if(Music)MusicOn=!MusicOn;
    else MasterOff=!MasterOff;
    LastAudioChange=FPlatformTime::Seconds();
    const FString Path=AudioPath();
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    Write(Path,FString::Printf(TEXT("%d %d"),int(MusicOn),int(MasterOff)));
    if(IsValid(TrackVoice.Get()))TrackVoice->SetPaused(!MusicOn || MasterOff);
}
static void AudioEnd(){
    if(IsValid(TrackVoice.Get()))TrackVoice->Stop();
    TrackVoice.Reset();
    TrackBytes.Empty();
}
static void AudioPump(){
    if(!MusicOn || MasterOff || !GEngine || !GEngine->GameViewport || !GEngine->UseSound())return;
    UWorld* Context=GEngine->GameViewport->GetWorld();
    if(!Context || !Context->HasBegunPlay() || Context->bIsTearingDown)return;
    if(!LoadedTrack){
        LoadedTrack=true;
        const FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/Oslo.wav");
        if(!FFileHelper::LoadFileToArray(TrackBytes,*File) || TrackBytes.Num()<44144 || TrackBytes.Num()%2 ||
           FMemory::Memcmp(TrackBytes.GetData(),"RIFF",4) || FMemory::Memcmp(TrackBytes.GetData()+8,"WAVEfmt ",8) ||
           FMemory::Memcmp(TrackBytes.GetData()+36,"data",4) || TrackBytes[20]!=1 || TrackBytes[22]!=1 ||
           TrackBytes[24]!=34 || TrackBytes[25]!=86 || TrackBytes[34]!=16){
            TrackBytes.Empty();return;
        }
    }
    if(TrackBytes.IsEmpty())return;
    bool Start=false;
    if(!IsValid(TrackVoice.Get())){
        auto* Stream=NewObject<USoundWaveProcedural>();
        Stream->SetSampleRate(22050);
        Stream->NumChannels=1;
        Stream->Duration=INDEFINITELY_LOOPING_DURATION;
        Stream->bLooping=false;
        TrackVoice.Reset(UGameplayStatics::CreateSound2D(Context,Stream,.082f,1.f,0.f,nullptr,true,false));
        if(!TrackVoice.IsValid()){TrackBytes.Empty();return;}
        Start=true;
    }
    TrackVoice->SetVolumeMultiplier(.082f*U3::Get().Volume[0]*U3::Get().Volume[8]);
    auto* Wave=Cast<USoundWaveProcedural>(TrackVoice->Sound);
    if(!Wave)return;
    int32 Queued=Wave->GetAvailableAudioByteCount();
    while(Queued<88200){
        const int32 Count=FMath::Min(11024,TrackBytes.Num()-TrackCursor);
        Wave->QueueAudio(TrackBytes.GetData()+TrackCursor,Count);
        Queued+=Count; TrackCursor+=Count;
        if(TrackCursor==TrackBytes.Num())TrackCursor=44;
    }
    if(Start)TrackVoice->FadeIn(1.25f);
}
