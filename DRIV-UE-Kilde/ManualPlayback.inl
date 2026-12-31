    // Inserted into each DrivWindow namespace before renaming world symbols.
    // Keep the control clock and input unscaled. Only MoveRide consumes simulation time.
    inline bool CanPlayFast(const ADrivPawn& P)
    {
        return InRide(P) && !P.Session.bCheck && !P.Session.bTrainer && !P.bSensorOnly &&
            !P.bLive && !P.bDropped && !P.bPausedRide && !P.GroupRide.Active() &&
            !P.Dock.Asking() && !P.Dock.bFailed && !P.Dock.bExiting && DrivManualWatts()>=0;
    }
    static constexpr float PlayY=Top+Height+6.f;
    inline int32 RateHit(float X,float Y,bool Confirm)
    {
        if (Y<32.f || Y>=69.f || X<8.f || X>=296.f) return 0;
        if (Confirm) return X<149.f ? -1 : X>=155.f ? 1 : 0;
        const int32 I=int32((X-8.f)/41.5f);
        return I<7 && X<8.f+41.5f*I+39.f ? 1<<I : 0;
    }
    inline int32 PlaybackHover(APlayerController* PC,bool Confirm)
    {
        float X,Y;
        if(!PC || !PC->GetMousePosition(X,Y))return 0;
        int32 W,H;
        PC->GetViewportSize(W,H);
        if(W<=0 || H<=0)return 0;
        const float Scale=ScaleFor(float(W),float(H));
        return RateHit((X-float(W))/Scale+332.f,Y/Scale-PlayY,Confirm);
    }
    inline void PlaybackInput(APlayerController* PC,ADrivPawn& P)
    {
        auto& S=P.Session;
        if(!CanPlayFast(P)){
            S.PlaybackRate=1; S.PendingRate=0;
            return;
        }
        const double Now=FPlatformTime::Seconds();
        if(Now>S.PlaybackUntil || P.bHideHUD)S.PendingRate=0;
        const bool Confirm=S.PendingRate>0;
        int32 Pick=0;
        if(Visible(P) && !P.bHideHUD && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
            Pick=PlaybackHover(PC,Confirm);
        if(!P.bHideHUD && PC->WasInputKeyJustPressed(EKeys::X))Pick=-1;
        if(PC->WasInputKeyJustPressed(EKeys::Z))Pick=1;
        const int32 Test=DrivHub::PlaybackTest(S.PlaybackRate,S.PendingRate,S.bAssisted,P.Seconds);
        if(Test)Pick=Test<0 ? -1 : RateHit(27.f+(Test-1)*41.5f,50.f,Confirm);
        if(!Pick)return;
        if(Pick==-1)Pick=Confirm ? S.PendingRate : S.PlaybackRate==64 ? 1 : 2*S.PlaybackRate;
        if(Pick>1 && !S.bAssisted){
            if(!Confirm){
                S.PendingRate=Pick; S.PlaybackUntil=Now+8.;
                return;
            }
            // The service excludes the entire launch, including any earlier
            // checkpoint. Refuse to accelerate if it cannot be marked first.
            if(!S.Write(TEXT(".assisted"),TEXT("1\n"))){
                S.PendingRate=-1; S.PlaybackUntil=Now+4.; return;
            }
            S.bAssisted=true;
            S.bCompleted=false;
            S.bReturnValid=false;
            S.Stream.bEnabled=false;
        }
        S.PendingRate=0;
        S.PlaybackRate=Pick;
    }
    inline double PlaybackSeconds(const ADrivPawn& P,float Delta)
    {
        const auto& S=P.Session;
        if(DrivHub::HoldStation())return 0.;
        if(S.PlaybackRate==1 || !S.bAssisted || !CanPlayFast(P))
            return FMath::Clamp(double(Delta),0.,2.);
        // Cap long stalls after minimisation. At 64x a 30 Hz frame is
        // still just 128 of the existing 1/60 second physics substeps.
        return FMath::Clamp(double(Delta),0.,.125)*S.PlaybackRate;
    }
    template<class TBox,class TLabel>
    void DrawPlayback(APlayerController* PC,const ADrivPawn& P,float X,const TBox& Box,const TLabel& Label)
    {
        if(!CanPlayFast(P))return;
        const auto& S=P.Session;
        const bool Confirm=S.PendingRate>0;
        const int32 Over=PlaybackHover(PC,Confirm);
        const auto& Text=DrivMarine::White;
        const auto& Dim=DrivMarine::Secondary;
        const auto& Sky=DrivMarine::Accent;
        Box(X,PlayY,Width,77.f,DrivMarine::Ink,14.f);
        if(Confirm){
            Label(X+10,PlayY+9,FString::Printf(TEXT("%dx"),S.PendingRate),Sky,16.f,37.f,true,true);
            Label(X+50,PlayY+9,TEXT("Turen lagres ikke"),Text,16.f,241.f,false,true);
            Box(X+8,PlayY+32,141,37,Over==-1?DrivMarine::Selected:DrivMarine::Primary,9.f);
            Box(X+155,PlayY+32,141,37,Over==1?DrivMarine::Hot:DrivMarine::Face,9.f);
            Label(X+8,PlayY+42,TEXT("X  Bekreft"),Text,16.f,141.f,true,true);
            Label(X+155,PlayY+42,TEXT("Z  Avbryt"),Text,16.f,141.f,true,true);
            return;
        }
        Label(X+12,PlayY+9,S.PendingRate<0 ? TEXT("Spoling utilgjengelig") :
            S.bAssisted ? TEXT("Turen lagres ikke") : TEXT("Spol uten lagring"),Text,15.f,164.f,false,true);
        Label(X+180,PlayY+10,TEXT("X  Neste    Z  1x"),Dim,14.f,116.f,true);
        for(int32 I=0;I<7;++I){
            const int32 Rate=1<<I;
            const bool Current=Rate==S.PlaybackRate;
            const float L=X+8.f+41.5f*I;
            Box(L,PlayY+32,39,37,Current ? Sky : Over==Rate ? DrivMarine::Hot : DrivMarine::Face,8.f);
            Label(L,PlayY+42,FString::Printf(TEXT("%dx"),Rate),Current?DrivMarine::Ink:Text,16.f,39.f,true,true);
        }
    }
