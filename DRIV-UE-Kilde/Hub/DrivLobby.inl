// Exercise every physics step at the chosen manual wattage, including
// hairpins and the turnaround. The test target counts both legs.
if ((bKopparen || bValley || IsOsloNorth() || IsTryvann()) && !bSensorOnly && !bLive && !bPausedRide && bDataReady && Session.bReady &&
    DrivManualWatts()>0 && DrivHub::TestDistance()>0.)
{
    const double Target=bFree?DrivHub::TestDistance():FMath::Min(2.*RouteLength()-5.,DrivHub::TestDistance());
    for(int32 I=0; I<1200 && !bPausedRide && Lap==1 && (bFree?Distance:bReturning?2.*RouteLength()-Metres:Metres)<Target; ++I)
        MoveRide(1./60.);
}
// Lobby runs the rider rig in the real scene, without opening a ride or a BLE socket.
if (DrivHub::Lobby())
{
    if (!bDataReady) return;
    if (DrivHub::Workshop(this,Cam.Get(),MotionBytes)) return;
    if(DrivHub::TakeChange())
    {
        TUniquePtr<FDrivRiders> Next = MakeUnique<FDrivRiders>();
        if (Next->Build(MotionBytes.GetData(),MotionBytes.Num(),false))
        {
            HeroBuffers=MoveTemp(*Next);
            auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
            if(HeroBuffers.Style.Persona==1)
            {
                if(auto* Portrait=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivAllan.M_DrivAllan"),nullptr,LOAD_NoWarn)) Paint=Portrait;
            }
            Rider->SetLightingChannels(true,HeroBuffers.Style.Persona==1,false);
            Rider->SetMaterial(0,Paint);
            Rider->SetMaterial(1,Paint);
            Animate(true);
        }
    }
    if (Metres<2450. || Metres>2830.)
    {
        Metres=2510.; bReturning=false; Speed=5.4;
        UpdateGrade();
        if(APlayerController* PC=Cast<APlayerController>(GetController()))
            if(PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    bGroup=false;
    Power=251.; Rpm=83.;
    const double Step=FMath::Clamp(double(DeltaTime),0.,.075);
    Speed=4.6;
    MoveRide(Step*.5);
    MoveRide(Step*.5);
    Animate(false);
    Pose();
    return;
}
