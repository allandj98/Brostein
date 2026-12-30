// DHD1 is a sidecar for signed, immutable course data. The launcher handles
// transfer, authentication and atomic install. A worker reads only complete
// groups. It owns no UObject or pointer into the ride while doing I/O.
struct FDrivDetailCell
{
    TArray<uint8> Faces,Plants;
};

struct FDrivDetailStream
{
    static constexpr int32 Span=16;
    using FCells=TArray<FDrivDetailCell>;
    FString Course,Directory,Signal;
    TArray<FCells> Groups;
    TArray<double> Retry;
    TFuture<FCells> Pending;
    TFuture<bool> Writer;
    int32 Count=0,PendingId=-1,Loaded=0;
    bool Spain=false;
    double NextReport=0.,Previous=0.,Worst=0.,Total=0.;
    int32 Frames=0,Slow=0;
    FString Events;

    static FString Root()
    {
        return FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData");
    }
    static FString Base(const FString& Name)
    {
        FString File=Root()/(Name+TEXT(".base"));
        if(!FPaths::FileExists(File))File=FPaths::ProjectContentDir()/TEXT("DrivData")/(Name+TEXT(".base"));
        return FPaths::FileExists(File)?File:FString();
    }
    static FCells ReadGroup(const FString& File,int32 First,int32 Number,bool IsSpain)
    {
        FCells Result;
        const int64 Size=IFileManager::Get().FileSize(*File);
        TArray<uint8> Buffer;
        if(Size<16 || Size>16000000 || !FFileHelper::LoadFileToArray(Buffer,*File) || Buffer.Num()!=Size)
            return {};
        int32 At=0;
        auto Read=[&](){
            if(Buffer.Num()-At<4)return int32(-1);
            int32 Value;
            FMemory::Memcpy(&Value,Buffer.GetData()+At,4);
            At+=4;
            return Value;
        };
        if(Read()!=0x31444844 || Read()!=First || Read()!=Number || Read()!=(IsSpain?2:1))return {};
        for(int32 K=0;K<Number;++K){
            const int32 A=Read(),B=Read();
            if(A<0 || B<0 || A>Buffer.Num()-At || B>Buffer.Num()-At-A)return {};
            if(IsSpain){
                if((A>0 && A<12) || B%24 || B>144*24)return {};
            }else{
                if(A%40 || A>65000*40 || B%24 || B>900*24)return {};
                for(int32 J=0;J<B;J+=24){
                    uint32 Model;
                    FMemory::Memcpy(&Model,Buffer.GetData()+At+A+J,4);
                    if(Model>=26u)return {};
                }
            }
            FDrivDetailCell& Cell=Result.AddDefaulted_GetRef();
            Cell.Faces.Append(Buffer.GetData()+At,A);
            Cell.Plants.Append(Buffer.GetData()+At+A,B);
            At+=A+B;
        }
        if(At!=Buffer.Num())return {};
        return Result;
    }
    FString FileFor(int32 Id) const
    {
        return Directory/FString::Printf(TEXT("%s.%03d.dhd"),*Course,Id);
    }
    void Accept(int32 Id,FCells&& Data,int32 Station)
    {
        if(Data.IsEmpty())return;
        int32 Bytes=16;
        for(const auto& Cell:Data)Bytes+=8+Cell.Faces.Num()+Cell.Plants.Num();
        Groups[Id]=MoveTemp(Data);
        ++Loaded;
        if(!Signal.IsEmpty())Events+=FString::Printf(TEXT("loaded\t%s\t%d\t%d\t%d\n"),*Course,Id,Bytes,Station);
    }
    void Open(const FString& Name,const FString& Core,int32 Num,bool IsSpain)
    {
        Count=Num;
        Course=Name;
        Directory=FPaths::GetPath(Core);
        Spain=IsSpain;
        Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("DRIV_STREAM_SIGNAL"));
        Groups.SetNum(FMath::DivideAndRoundUp(Count,Span));
        Retry.Init(0.,Groups.Num());
        // Group zero was verified before launch. No network call on the game thread.
        Accept(0,ReadGroup(FileFor(0),0,FMath::Min(Span,Count),Spain),0);
    }
    const FDrivDetailCell* Get(int32 Tile) const
    {
        if(Tile<0 || Tile>=Count-2)return nullptr;
        const auto& Data=Groups[Tile/Span];
        return Data.IsValidIndex(Tile%Span)?&Data[Tile%Span]:nullptr;
    }
    void Used(int32 Tile,int32 Station)
    {
        if(!Signal.IsEmpty() && Tile<Count-2)
            Events+=FString::Printf(TEXT("mesh\t%s\t%d\t%d\t%s\n"),*Course,Tile,Station,Get(Tile)?TEXT("detail"):TEXT("base"));
    }
    void Tick(ADrivPawn& Rider,int32 Center)
    {
        const double Now=FPlatformTime::Seconds();
        const int32 Station=int32(Rider.Metres);
        if(Pending.IsValid() && Pending.IsReady())Accept(PendingId,Pending.Consume(),Station);
        if(!Pending.IsValid() && Loaded<Groups.Num()){
            // Cover the eight visible cells, then pre-read received content
            // up to four groups ahead. Revisit missing or damaged data later.
            for(int32 Ahead:{0,5,-2,16,32,48,64}){
                const int32 Id=((Center+Ahead+Count)%Count)/Span;
                if(!Groups[Id].IsEmpty() || Now<Retry[Id])continue;
                Retry[Id]=Now+.6;
                PendingId=Id;
                const FString File=FileFor(Id);
                const int32 First=Span*Id,Number=FMath::Min(Span,Count-First);
                Pending=Async(EAsyncExecution::ThreadPool,[File,First,Number,IsSpain=Spain](){
                    return ReadGroup(File,First,Number,IsSpain);
                });
                break;
            }
        }
        if(Signal.IsEmpty())return;
        Rider.StreamGroup=Center/Span+1;
        Rider.StreamCount=Groups.Num();
        Rider.StreamReady=Loaded;
        Rider.bStreamLite=Center<Count-2 && !Get(Center);
        if(Previous>0.){
            const double Ms=(Now-Previous)*1000.;
            Worst=FMath::Max(Worst,Ms);
            Total+=Ms;
            ++Frames;
            if(Ms>50.)++Slow;
        }
        Previous=Now;
        if(Now<NextReport || (Writer.IsValid() && !Writer.IsReady()))return;
        NextReport=Now+.5;
        const bool Moving=!Rider.bPausedRide && Rider.Seconds>0. && Rider.Speed>0. && !Rider.bShowcase;
        const FString State=FString::Printf(TEXT("%s\t%d\t%d\t%d\t%d\n"),*Course,Station,
            FMath::RoundToInt32(Rider.Speed),int32(Rider.bHamarAgain),int32(Moving));
        Events+=FString::Printf(TEXT("frames\t%s\t%d\t%d\t%d\t%.2f\t%.2f\t%d\t%d\n"),
            *Course,Station,int32(Moving),Frames,Total,Worst,Slow,int32(Rider.bStreamLite));
        Frames=Slow=0;
        Total=Worst=0.;
        Writer=Async(EAsyncExecution::ThreadPool,[File=Signal,State,Log=MoveTemp(Events)](){
            const auto Encoding=FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
            FFileHelper::SaveStringToFile(Log,*(File+TEXT(".log")),Encoding,&IFileManager::Get(),FILEWRITE_Append|FILEWRITE_AllowRead);
            return FFileHelper::SaveStringToFile(State,*File,Encoding,&IFileManager::Get(),FILEWRITE_AllowRead);
        });
        Events.Reset();
    }
};
