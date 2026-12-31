// Exercise every physics step at the chosen manual wattage, including
// hairpins and the turnaround. The test target counts both legs.
if ((InNetwork() || bKopparen || bValley || IsOsloNorth() || IsTryvann() || bEnebakk || bHamar || InSpain() || InFlanders()) && !bSensorOnly && !bLive && !bPausedRide && bDataReady && Session.bReady &&
    DrivManualWatts()>0 && DrivHub::TestDistance()>0.)
{
    const double Target=bFree?DrivHub::TestDistance():FMath::Min(2.*RouteLength()-5.,DrivHub::TestDistance());
    for(int32 I=0; I<3600 && !bPausedRide && (Lap==1 || InNetwork()) && (bFree?Distance:bReturning?2.*RouteLength()-Metres:Metres)<Target; ++I){
        const double PreviousQA=Metres;
        const bool TimedQA=U2::Coach().Active() && U2::Coach().Step().Unit==0;
        MoveRide(U2::Coach().Slice(1./60.));
        if(InNetwork() && Metres<PreviousQA && !bReturning){DrivHub::ClearPedal();break;}
        if(TimedQA && U2::Coach().DoneAll()){DrivHub::ClearPedal();break;}
        if(bHamar && Metres<PreviousQA){DrivHub::ClearPedal();break;}
    }
    if(InNetwork() && bPausedRide && Metres>=RouteLength()-.01){
        DrivHub::RecordTest(FString::Printf(TEXT("%s|%.2f|%.2f|%.2f|%.2f|%.2f|%d|%.2f|%.2f|%.2f"),*Network->Id,
            Metres,Seconds,Climbing,Distance,Power,Session.Finishes,Session.MetresEarned,Session.MovingTime,Session.Best),FMath::Abs(int32(GetTypeHash(Network->Id)%1000000)));
        DrivHub::ClearPedal();
    }
    if(bHamar && Session.Ghost.Active){
        const auto& RivalQA=Session.Ghost;
        const FString StatusQA=FString::Printf(TEXT("%d|%d|%d|%d|%.3f|%.3f|%.3f|%.3f|%.3f"),RivalQA.Mode,RivalQA.EffortId,RivalQA.FirstId,RivalQA.PreviousId,
            Metres,RivalQA.Time,RivalQA.AheadSeconds,RivalQA.AheadMetres,RivalQA.First.Time());
        DrivHub::RecordTest(StatusQA,RivalQA.EffortId);
    }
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
    Power=251.; Rpm=83.;
    const double Step=FMath::Clamp(double(DeltaTime),0.,.075);
    Speed=4.6;
    MoveRide(Step*.5);
    MoveRide(Step*.5);
    Animate(false);
    Pose();
    return;
}
