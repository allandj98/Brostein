// Called in the headless session check only. Redirect the exercise to a
// temporary file in Saved, never a player's route marker or trainer.
if (!bSensorOnly && DrivManualWatts()>0)
{
    const FDrivSession Real=Session;
    Session.File=FPaths::ProjectSavedDir()/TEXT("CareerCheck")/FGuid::NewGuid().ToString();
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Session.File),true);
    Session.bCheck=false;
    Session.bReady=true;
    const int32 Goal=1;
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
#if WITH_EDITOR
    if(Ok && FParse::Param(FCommandLine::Get(),TEXT("DrivLapCheck")) &&
        FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))
    {
        // Headless only. Run the real course physics in an isolated launch for
        // each route. Diary I/O is covered above; here only the checkpoint matters.
        for(int32 Id=1; Id<=FtpHill::Id && Ok; ++Id)
        {
            Session=FDrivSession{};
            Session.File=FPaths::ProjectSavedDir()/TEXT("CareerCheck")/FGuid::NewGuid().ToString();
            Session.Stream.bEnabled=false;
            Session.bReady=true;
            if(!SetRoute(Id)){Ok=false;break;}
            const bool Closed=Id==FtpHill::Id;
            const auto StartAt=[&](double Station)
            {
                ResetRide(Station);
                bPausedRide=false;
                Session.Progress.Start(Metres);
            };
            const auto StepUntil=[&](auto Reached)
            {
                for(int32 I=0; I<1800000 && !bPausedRide && !Reached(); ++I) MoveRide(1./60.);
                return Reached() && !bPausedRide && !bFinished;
            };
            const auto CameraOK=[&]()
            {
                const double Dir=bReturning?-1.:1.;
                const FVector Base=LaneAt(Metres), Tangent=(LaneAt(Metres+Dir)-LaneAt(Metres-Dir)).GetSafeNormal2D();
                FVector Rig=Base, Aim=Base;
                double Field=0.;
                FrameRider(Base,Tangent,Rig,Aim,Field);
                return FVector::DotProduct(Base-Rig,Tangent)>300. && FVector::DotProduct(Aim-Base,Tangent)>150.;
            };
            StartAt(0.);
            Ok=StepUntil([&](){return Session.Finishes!=0;}) && CameraOK() && Session.Finishes==1 &&
                (Closed ? Lap==2 && Ftp.bComplete && Ftp.bValid : bReturning && Lap==1);
            const double Km0=Session.MetresEarned, Calories0=Session.Kilocalories, Watts0=Power, Estimate=Ftp.Estimate();
            for(int32 J=0;J<300 && Ok;++J) MoveRide(1./60.);
            Ok=Ok && !bPausedRide && !bFinished && Power==Watts0 && Session.Finishes==1 &&
                Session.MetresEarned>Km0 && Session.Kilocalories>Calories0 && CameraOK() &&
                (!Closed || (Ftp.Estimate()==Estimate && Ftp.Elapsed==FtpHill::TestSeconds && Metres>1.));
            // Skipping to just before the endpoint must never grant a reward.
            // After riding to the next start, a genuine full leg must count.
            StartAt(CourseLength()-.5);
            Ok=Ok && StepUntil([&](){return Lap==2;}) && !bReturning && CameraOK() &&
                Session.Finishes==1 && Session.Progress.bStarted &&
                StepUntil([&](){return Session.Finishes>1;}) && Session.Finishes==2 && CameraOK();
            UE_LOG(LogTemp,Display,TEXT("DRIV LAP %d %s finishes=%d lap=%d watts=%.1f"),
                Id,Ok?TEXT("PASS"):TEXT("FAIL"),Session.Finishes,Lap,Power);
            for(const TCHAR* Ext:{TEXT(".done"),TEXT(".checkpoint")})
                IFileManager::Get().Delete(*(Session.File+Ext));
        }
    }
#endif
    Session=Real;
    ResetRide(0.);
    if (!Ok) { FPlatformMisc::RequestExitWithStatus(false,2); return; }
}
