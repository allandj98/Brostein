// Reproducible offscreen photo review. No device connection or session.
{
    struct FStop {int32 Id;double D;int32 View;bool HUD;};
    static constexpr FStop Stops[]={
        {11,64,0,true},{12,72,0,false},{11,5120,0,true},{12,12310,0,true},{12,12490,0,false},
        {13,3210,0,false},{13,16742,0,true},{13,24812,0,false},{13,30125,2,true},
        {13,31810,0,true},{13,31919,0,false},{16,29943,0,false},{19,32210,0,false},
        {11,5239,0,true},{13,31931,0,true},{13,31902,0,false},{11,1,0,true}
    };
    if(!bToggle)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if(PhotoTimer>=0.)
        {
            PhotoTimer+=1.;
            if(PhotoTimer>=38.)
            {
                FString Folder;
                FParse::Value(FCommandLine::Get(),TEXT("ShotsOut="),Folder,false);
                FString File=FString::Printf(TEXT("Solerna-%02d.png"),PhotoIndex);
                FScreenshotRequest::RequestScreenshot(Folder/File,false,false);
                PhotoTimer=-1.;
            }
            return;
        }
    }
    const int32 Next=bToggle?0:PhotoIndex+1;
    if(Next>=int32(UE_ARRAY_COUNT(Stops))){PhotoIndex=-1;return;}
    const auto Stop=Stops[Next];
    if(RouteId!=Stop.Id&&!SetRoute(Stop.Id)){PhotoIndex=-1;return;}
    ResetRide(Stop.D);
    bPausedRide=false;Speed=Grade>4.?3.5:9.;Rpm=84.;Phase=.17;
    for(int32 I=0;I<45;++I)MoveRide(1./60.);
    if(Next==16)ResetRide(0.);
    PhotoIndex=Next;PhotoTimer=0.;
    bHideHUD=!Stop.HUD;CameraMode=Stop.View;
    Animate(false);Pose();
    return;
}