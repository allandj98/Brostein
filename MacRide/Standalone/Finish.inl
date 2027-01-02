// Included inside DrivWindow. Share layout, hover, timeout and confirmation
// with Windows. Swift owns the diary, so only expose the finish action.
using EDockAction=FDrivDock::EAction;

inline bool InRide(const ADrivPawn& P)
{
    return P.bDataReady && !P.bShowcase && !P.IsPhotoTour() && !P.Session.bStreetDemo;
}

inline EDockAction PollDock(APlayerController* PC,ADrivPawn& P,bool Escape)
{
    auto& D=P.Dock;
    if (!InRide(P)) { D=FDrivDock{}; return EDockAction::None; }
    float X=0,Y=0;
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    const bool Valid=W>0 && H>0 && PC->GetMousePosition(X,Y) && X>=0 && X<W && Y>=0 && Y<H;
    const float Scale=ScaleFor(float(W),float(H));
    X=X/Scale-D.Left(W/Scale,P.bPausedRide);
    Y=Y/Scale-D.Top(H/Scale,P.bPausedRide);
    const bool Click=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) &&
        (D.Asking() || D.Layout(P.bPausedRide).Save.Contains(X,Y));
    return D.Update(FPlatformTime::Seconds(),X,Y,Valid,Click,Escape,P.bPausedRide,
        P.Seconds>0. && (P.Speed<.2 || P.Power<=0.));
}

template<class TBox,class TLabel>
void DrawDock(const ADrivPawn& P,float W,float H,const TBox& Box,const TLabel& Label)
{
    const auto& D=P.Dock;
    if (!InRide(P) || D.bExiting || (!D.bShown && !P.bPausedRide)) return;
    const auto Row=D.Layout(P.bPausedRide);
    const float X=D.Left(W,P.bPausedRide),Y=D.Top(H,P.bPausedRide);
    const bool Save=P.bSensorOnly && P.Seconds>=1. && FParse::Param(DrivHub::Args(),TEXT("BrosteinDiary"));
    const bool English=DrivHub::English();
    const TCHAR* Status=Save ? (English?TEXT("Saving on Mac"):TEXT("Lagrer på Mac")) :
        !P.bSensorOnly ? (English?TEXT("Manual test"):TEXT("Manuell test")) :
        P.Seconds<1. ? (English?TEXT("No ride yet"):TEXT("Ingen tur ennå")) :
        (English?TEXT("Guest · not saved"):TEXT("Gjest · lagres ikke"));
    Box(X,Y,Row.W,Row.H,DrivMarine::Card,16.f);
    const auto Button=[&](const FDrivDock::FKeyArea& A,EDockAction Action,const TCHAR* Text)
    {
        Box(X+A.X,Y+A.Y,A.W,A.H,D.Hover==Action ? DrivMarine::Selected :
            Action==EDockAction::Cancel ? DrivMarine::Face : DrivMarine::Primary,12.f);
        Label(X+A.X+4,Y+A.MidY()-9,Text,DrivMarine::White,17.f,A.W-8,true,true);
    };
    const float Left=D.Asking()?Row.Accept.X+Row.Accept.W:0.f;
    const float Right=D.Asking()?Row.Back.X:Row.Save.X;
    Label(X+Left+4,Y+Row.H*.5f-9,Status,DrivMarine::White,16.f,Right-Left-8,true);
    const TCHAR* Finish=Save?(English?TEXT("End and save"):TEXT("Avslutt og lagre")):(English?TEXT("End ride"):TEXT("Avslutt tur"));
    if (D.Asking())
    {
        Button(Row.Accept,EDockAction::Confirm,Finish);
        Button(Row.Back,EDockAction::Cancel,English?TEXT("Cancel"):TEXT("Avbryt"));
    }
    else Button(Row.Save,EDockAction::Finish,Finish);
}
inline bool CanShift(const ADrivPawn&) { return false; }
