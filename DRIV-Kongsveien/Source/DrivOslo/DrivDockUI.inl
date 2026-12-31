// Included in DrivWindow. The button locations come from FDrivDock, in HUD space.
    using EDockAction=FDrivDock::EAction;
    inline bool InRide(const ADrivPawn& P)
    {
        return P.bDataReady && P.Session.IsOpen() && P.Session.bReady && !P.Session.bStreetDemo &&
            !P.IsPhotoTour() && !P.bShowcase;
    }

    inline EDockAction PollDock(APlayerController* PC,ADrivPawn& P,bool Escape)
    {
        FDrivDock& D=P.Dock;
        if (!InRide(P))
        {
            D=FDrivDock{};
            return EDockAction::None;
        }
        float X=0.f,Y=0.f;
        int32 W=0,H=0;
        PC->GetViewportSize(W,H);
        const bool Valid=W>0 && H>0 && PC->GetMousePosition(X,Y) && X>=0 && X<W && Y>=0 && Y<H;
        const float Scale=ScaleFor(float(W),float(H));
        return D.Update(FPlatformTime::Seconds(),X/Scale-D.Left(W/Scale,P.bPausedRide),Y/Scale-D.Top(H/Scale,P.bPausedRide),
            Valid,PC->WasInputKeyJustPressed(EKeys::LeftMouseButton),Escape,P.bPausedRide,
            P.Seconds>0. && (P.Speed<.2 || P.Power<=0.));
    }

    inline bool CanShift(const ADrivPawn& P)
    {
        return P.bSensorOnly && P.bLive && !P.bDropped && P.Session.ControlsGrade() &&
            P.Session.TrainerGear>=1 && P.Session.TrainerGear<=24;
    }

    template<class TBox, class TLabel>
    void DrawDock(const ADrivPawn& P,float W,float H,const TBox& Box,const TLabel& Label)
    {
        using Action=FDrivDock::EAction;
        const auto& D=P.Dock;
        if ((!D.bShown && !P.bPausedRide) || D.bExiting || !InRide(P)) return;
        const bool Paused=P.bPausedRide;
        const auto Row=D.Layout(Paused);
        const float Left=D.Left(W,Paused), DockY=D.Top(H,Paused);
        const auto& White=DrivMarine::White;
        const auto& Grey=DrivMarine::Secondary;
        const auto& Sky=DrivMarine::Accent;
        const auto Key=[&](const FDrivDock::FKeyArea& A,bool Hot,bool Main=false)
        {
            Box(Left+A.X,DockY+A.Y,A.W,A.H,
                Main ? (Hot?DrivMarine::Selected:DrivMarine::Primary) :
                       (Hot?DrivMarine::Hot:DrivMarine::Face),Paused?14.f:12.f);
        };
        // The pause header, action row and hints share one continuous surface.
        if (!Paused) Box(Left,DockY,Row.W,Row.H,DrivMarine::Card,18.f);
        if (D.bFailed)
        {
            const float WarningY=DockY-(Paused?110.f:47.f);
            Box(Left,WarningY,Row.W,40,DrivMarine::Card,12.f);
            Label(Left+18,WarningY+11,TEXT("Lagringen feilet. Sjekk ledig plass og prøv igjen."),White,17.f,Row.W-36.f);
        }
        const bool HasRide=P.Session.MetresEarned>0.;
        const float MidY=DockY+Row.H*.5f;
        if (D.Asking())
        {
            const bool Switch=D.Pending==Action::Switch;
            Key(Row.Accept,D.Hover==Action::Confirm,true);
            const TCHAR* Accept=Switch ? (HasRide ? TEXT("Lagre og bytt") : TEXT("Bytt tur")) :
                (HasRide ? TEXT("Avslutt og lagre") : TEXT("Avslutt"));
            Label(Left+Row.Accept.X+10,MidY-10,Accept,White,19.f,Row.Accept.W-20,true,true);
            const float Info=Left+Row.Accept.X+Row.Accept.W+6.f;
            const float Space=Left+Row.Back.X-6.f-Info;
            const FString Distance=P.Session.MetresEarned>=1000. ?
                FString::Printf(TEXT("%.2f km"),P.Session.MetresEarned*.001).Replace(TEXT("."),TEXT(",")) :
                FString::Printf(TEXT("%.0f m"),P.Session.MetresEarned);
            Label(Info,MidY-21,HasRide ? Distance : FString(TEXT("Ingen distanse")),White,18.f,Space,true,true);
            Label(Info,MidY+2,HasRide ? TEXT("Til dagboka") : TEXT("Lagres ikke"),Grey,15.f,Space,true);
            Key(Row.Back,D.Hover==Action::Cancel);
            Label(Left+Row.Back.X,MidY-9,TEXT("Avbryt"),White,18.f,Row.Back.W,true,true);
            return;
        }
        const bool Manual=!P.bSensorOnly && !P.bLive && !P.bDropped;
        const bool Erg2=U2Trainer::Get().Erg;
        const bool Enabled=CanShift(P) || Manual || (Erg2 && P.bLive && !P.bDropped && U2Trainer::Get().Available);
        const int32 Gear=P.Session.TrainerGear;
        Box(Left+Row.Minus.X,MidY-Row.Minus.H*.5f,Row.Plus.X+Row.Plus.W-Row.Minus.X,Row.Minus.H,DrivMarine::Soft,14.f);
        for (int32 I=0; I<2; ++I)
        {
            const bool Up=I==1;
            const bool Active=Enabled && (Erg2 ? (Up ? U2Trainer::Get().Target<1800 : U2Trainer::Get().Target>1) : Manual ? (Up ? P.Power<1800. : P.Power>0.) :
                (Up ? Gear<24 : Gear>1));
            const bool Hot=Active && D.Hover==(Up ? Action::Harder : Action::Easier);
            const auto& A=Up?Row.Plus:Row.Minus;
            Key(A,Hot);
            const FLinearColor C=Active ? (Hot?White:Sky) : DrivMarine::Inactive;
            Box(Left+A.MidX()-10,MidY-1.5f,20,3,C,1.5f);
            if (Up) Box(Left+A.MidX()-1.5f,MidY-10,3,20,C,1.5f);
        }
        const float Number=Left+Row.Minus.X+Row.Minus.W;
        const float Space=Row.Plus.X-Row.Minus.X-Row.Minus.W;
        if (Enabled)
        {
            Label(Number,MidY-19,Erg2?TEXT("MÅL W"):Manual?TEXT("WATT"):TEXT("GIR"),Grey,12.f,Space,true,true);
            Label(Number,MidY-6,FString::FromInt(Erg2?U2Trainer::Get().Target:Manual?int32(P.Power):Gear),White,23.f,Space-1.f,true,true);
        }
        else Label(Number,MidY-8,P.Session.ControlsGrade()?TEXT("Venter"):TEXT("Gir av"),Grey,15.f,Space,true);
        Key(Row.Change,D.Hover==Action::Switch);
        const float Icon=Left+Row.Change.MidX()-(Paused?48.f:42.f);
        for (int32 I=0;I<2;++I)
        {
            const float Y=MidY+(I?4.f:-5.f);
            Box(Icon,Y,16,2,Sky);
            for(int32 J=0;J<5;++J)
                Box(Icon+(I?J:14-J),Y+(I?J:-J),2,2,Sky);
        }
        Label(Icon+23,MidY-9,TEXT("Bytt tur"),White,Paused?18.f:16.f,Paused?73.f:65.f,true,true);
        Key(Row.Save,D.Hover==Action::Finish,true);
        if (Paused && HasRide)
        {
            const float Flag=Left+Row.Save.MidX()-102;
            Box(Flag,MidY-10,2,21,White);
            for(int32 I=0;I<4;++I)
                for(int32 J=0;J<3;++J)
                    if(((I+J)&1)==0) Box(Flag+2+I*4,MidY-10+J*4,4,4,White);
            Label(Flag+26,MidY-10,TEXT("Avslutt og lagre tur"),White,20.f,180.f,true,true);
        }
        else if (HasRide)
            Label(Left+Row.Save.X+8,MidY-9,TEXT("Avslutt og lagre"),White,17.f,Row.Save.W-16,true,true);
        else
        {
            Label(Left+Row.Save.X+8,MidY-19,TEXT("Avslutt tur"),White,17.f,Row.Save.W-16,true,true);
            Label(Left+Row.Save.X+8,MidY+2,TEXT("Lagres ikke"),White,14.f,Row.Save.W-16,true);
        }
    }

