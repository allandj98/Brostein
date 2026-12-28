// Isolated partial session. Exercise the actual pause layout and the same
// save branch used for a mouse press, including cancellation and retry.
{
    if (PauseShots && FScreenshotRequest::IsScreenshotRequested()) return;
    if (StreetFrame==0)
    {
        ResetRide(0.);
        Session.Progress.Start(0.);
        bPausedRide=false;
        for (int32 I=0;I<153;++I) MoveRide(1./60.);
        bPausedRide=true;
        Pose();
        StreetFrame=1;
    }
    const auto Row=FDrivDock::Layout(true);
    const auto Tap=[&](const FDrivDock::FKeyArea& Area,bool Click=true)
    {
        return Dock.Update(FPlatformTime::Seconds(),Area.MidX(),Area.MidY(),true,Click,false,bPausedRide);
    };
    if (StreetFrame==1)
    {
        Tap(Row.Save,false);
        if (!bPausedRide || Session.MovingTime<=2. || Session.MetresEarned<=0. ||
            Dock.Hover!=EDock::Finish || Tap(Row.Save)!=EDock::None || !Dock.Asking() ||
            Tap(Row.Back)!=EDock::Cancel || Dock.Asking())
        {
            Session.Fail(TEXT("DRIV PAUSE CANCEL FAIL"));
            return;
        }
        StreetFrame=2;
        if (PauseShots)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("DRIV-Pause.png"),false,false);
            return;
        }
    }
    if (StreetFrame==2)
    {
        if (Tap(Row.Save)!=EDock::None || Dock.Pending!=EDock::Finish)
        {
            Session.Fail(TEXT("DRIV PAUSE REQUEST FAIL"));
            return;
        }
        StreetFrame=3;
        if (PauseShots)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("DRIV-Pause-Confirm.png"),false,false);
            return;
        }
    }
    Action=Tap(Row.Accept);
    if (Action!=EDock::Finish || !bPausedRide || Dock.Asking())
    {
        Session.Fail(TEXT("DRIV PAUSE FINISH FAIL"));
        return;
    }
}
