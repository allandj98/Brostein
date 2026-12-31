// Called once per input frame, after the trainer packets have been consumed.
// Do not consume a held gear button twice, even when the graphics panel owns arrows.
auto& Control2=U2Trainer::Get();
auto& Ride2=U2::Coach();
const auto Take2=[&](auto Code,const TCHAR* Name){
    return Control2.Take(Code) || (!TestKey.IsEmpty() && TestKey==Name);
};
const bool Confirm2=Take2(U2Trainer::Confirm,TEXT("RideA"));
const bool Back2=Take2(U2Trainer::Back,TEXT("RideB"));
const bool Stop2=Take2(U2Trainer::Stop,TEXT("RideStop"));
const bool Pause2=Take2(U2Trainer::Pause,TEXT("RidePause")) || (Confirm2 && !Dock.Asking() && bPausedRide);
const bool Repeat2=Take2(U2Trainer::Repeat,TEXT("RideRepeat"));
const bool Cam2=Take2(U2Trainer::Camera,TEXT("RideY"));
const bool View2=Take2(U2Trainer::Display,TEXT("RideZ"));
const bool Next2=Take2(U2Trainer::Next,TEXT("RideNext"));
const bool Toggle2=Take2(U2Trainer::Toggle,TEXT("RideMode"));
const bool Plus2=Take2(U2Trainer::Plus,TEXT("RidePlus"));
const bool Minus2=Take2(U2Trainer::Minus,TEXT("RideMinus"));
const bool DUp2=Take2(U2Trainer::Up,TEXT("RideUp"));
const bool DDown2=Take2(U2Trainer::Down,TEXT("RideDown"));
const bool DLeft2=Take2(U2Trainer::Left,TEXT("RideLeft"));
const bool DRight2=Take2(U2Trainer::Right,TEXT("RideRight"));
if(Session.bReady && !Dock.Asking() && !IsPhotoTour()){
    if(Pressed(EKeys::F3) || View2){
        Ride2.Live.NextView();
        PanelMode=Ride2.Live.View==0?2:0;
    }
    const double GuideClock2=FPlatformTime::Seconds();
    if(Pressed(EKeys::F4))U2::TrainerGuideUntil()=U2::TrainerGuideUntil()>GuideClock2?0.:GuideClock2+8.;
    if(Pressed(EKeys::W) || Toggle2){
        Ride2.ChangeMode();LastSent=-100.;Session.Ghost.SaveNow=true;
        U2::TrainerGuideUntil()=GuideClock2+3.;
    }else if(!Control2.Erg && !bDropped && (!bSensorOnly || (bLive && Session.ControlsGrade() && Control2.SimAvailable))){
        const int32 Nudge2=int32(Pressed(EKeys::Period))-int32(Pressed(EKeys::Comma));
        if(Nudge2){
            Control2.Difficulty=FMath::Clamp(Control2.Difficulty+5*Nudge2,0,100);
            U2::TrainerGuideUntil()=GuideClock2+3.;
        }
    }
    if(Ride2.Active()){
        if((Pressed(EKeys::End) || Next2) && !bPausedRide){
            U3TrainingCue(true);
            Ride2.Advance(Session.Stream,Metres,true);
            Session.Ghost.SaveNow=true;
        }
        if(Pressed(EKeys::Home))Ride2.Extend();
        if(Pressed(EKeys::PageUp) || DUp2)Ride2.Intensity=FMath::Min(150,Ride2.Intensity+1);
        if(Pressed(EKeys::PageDown) || DDown2)Ride2.Intensity=FMath::Max(50,Ride2.Intensity-1);
        Ride2.Target();
    }
    if(DLeft2)PanelMode=(PanelMode+1)%3;
    if(DRight2){Session.Ghost.Mode=(Session.Ghost.Mode+1)%6;MakePacer();Session.Ghost.Compare(FMath::Max(0.,Metres-Session.Ghost.Start));}
}
