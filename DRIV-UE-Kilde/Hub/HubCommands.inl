// Shared by the lobby and the standalone queue regression test.
struct FNote{FString Kind,Value;};
TArray<FNote> Outbox;

bool Send(const FString& Kind,FString Arg=FString()){
    if(Outbox.Num()>=14){
        Note(English()?TEXT("Brostein is busy. Try again shortly."):TEXT("Brostein er opptatt. Prøv igjen om litt."),true);
        return false;
    }
    Outbox.Add({Kind,Arg});
    if(Kind==TEXT("ride")||Kind==TEXT("preview")||Kind==TEXT("join")||Kind==TEXT("open")||Kind==TEXT("quick")||Kind==TEXT("resume")){
        RideRemembered=false;
        PendingRide=true;LastFinished.Empty();StartFilm(false);
        if(Kind==TEXT("join")||Kind==TEXT("open")||Kind==TEXT("quick")||Kind==TEXT("resume"))SkipFilm=true;
    }
    return true;
}

// Reserve one extra slot per lifecycle message. Keep FIFO order even if the
// service is still processing a command when the player leaves the road.
void Entered(){
    if(EnterSent)return;
    Outbox.Add({TEXT("entered"),FString()});
    EnterSent=true;
}
void Returned(){
    if(WaitingForImport)return;
    Outbox.Add({TEXT("returned"),Failed?TEXT("error"):TEXT("")});
    WaitingForImport=true;AutoFocus=true;
}

bool CanExit(bool InFlight){
    if(!Outbox.Num() && !InFlight)return true;
    Note(English()?TEXT("Brostein is still processing changes. Try exiting again shortly."):
        TEXT("Brostein behandler fortsatt endringer. Prøv å avslutte igjen om litt."),true);
    return false;
}
