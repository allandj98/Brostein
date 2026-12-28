// Called in the headless session check only. Redirect the exercise to a
// temporary file in Saved, never a player's route marker or trainer.
if (!bSensorOnly && DrivManualWatts()>0)
{
    const FDrivSession Real=Session;
    Session.File=FPaths::ProjectSavedDir()/TEXT("CareerCheck")/FGuid::NewGuid().ToString();
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Session.File),true);
    Session.bCheck=false;
    Session.bReady=true;
    const int32 Goal=2;
    ResetRide(120.);
    bPausedRide=false;
    Session.Progress.Start(Metres);
    for(int32 I=0;I<120;++I) MoveRide(1./60.);
    bool Ok=Session.MovingTime==0. && !Session.Finishes;
    ResetRide(0.);
    bPausedRide=false;
    Session.Progress.Start(0.);
    for(int32 I=0;I<3500000 && Session.Finishes<Goal && !bPausedRide;++I) MoveRide(1./60.);
    Session.SaveTotals(true);
    FString Report;
    Ok=Ok && Session.Finishes==Goal && Session.Best>0. && Session.Kilocalories>0. &&
        Session.Ascent>0. && FMath::Abs(Session.MetresEarned-Distance)<.01 &&
        FMath::Abs(Session.Ascent-Climbing)<.01 && FMath::Abs(Session.Kilocalories-Work/(4184.*.24))<.001 &&
        FFileHelper::LoadFileToString(Report,*(Session.File+TEXT(".ride")));
    TArray<FString> Rows;
    Ok=Ok && FFileHelper::LoadFileToStringArray(Rows,*(Session.File+TEXT(".stream"))) && !Rows.IsEmpty();
    double PrevTime=0.;
    for (const FString& Row:Rows)
    {
        TArray<FString> Fields;
        Row.ParseIntoArray(Fields,TEXT("|"),false);
        if (Fields.Num()!=12) { Ok=false; break; }
        const double Stamp=FCString::Atod(*Fields[0]);
        if (Stamp<=PrevTime || Stamp-PrevTime>1.000002 ||
            FCString::Atod(*Fields[5])!=-1. || FCString::Atod(*Fields[6])!=-1. ||
            FMath::Abs(FCString::Atod(*Fields[11])-Mass)>.001)
        { Ok=false; break; }
        PrevTime=Stamp;
    }
    Ok=Ok && FMath::Abs(PrevTime-Session.MovingTime)<.000002;
    if (Ok && FParse::Param(FCommandLine::Get(),TEXT("DrivDiaryCheck")))
    {
        for (const TCHAR* Ext:{TEXT(".ride"),TEXT(".stream")})
            Ok=Ok && IFileManager::Get().Copy(*(Real.File+TEXT(".fixture")+Ext),*(Session.File+Ext),false)==COPY_OK;
    }
    UE_LOG(LogTemp,Display,TEXT("DRIV DIARY %s %d rows, %.6f s"),Ok?TEXT("PASS"):TEXT("FAIL"),Rows.Num(),PrevTime);
    UE_LOG(LogTemp,Display,TEXT("DRIV CAREER %s %s"),Ok?TEXT("PASS"):TEXT("FAIL"),*Report);
    for(const TCHAR* Ext:{TEXT(".done"),TEXT(".checkpoint"),TEXT(".ride"),TEXT(".stream")})
        IFileManager::Get().Delete(*(Session.File+Ext));
    Session=Real;
    ResetRide(0.);
    if (!Ok) { FPlatformMisc::RequestExitWithStatus(false,2); return; }
}
