    // Only the main world has a timed Coll de Rates segment.
    template <typename PawnT> inline auto OnCollDeRates(const PawnT& Rider,int) -> decltype(Rider.OnRates()) {return Rider.OnRates();}
    template <typename PawnT> inline bool OnCollDeRates(const PawnT&,long) {return false;}

    // The second world has no Tryvann segment. Keep its pawn interface optional.
    template <typename PawnT> inline auto OnTryvannClimb(const PawnT& Rider,int) -> decltype(Rider.IsTryvann()) {return Rider.IsTryvann();}
    template <typename PawnT> inline bool OnTryvannClimb(const PawnT&,long) {return false;}

    // Shared by both packaged worlds. The finish display never changes the
    // simulation. Snapshot results at the line, even if the road continues.
    inline void Draw(const DrivMarine::FPainter& P,const ADrivPawn& Ride,float W,float Top,double CaptureTime=-1.)
    {
        const auto& S=Ride.Session;
        const auto& G=S.Ghost;
        const double Now=FPlatformTime::Seconds();
        struct FResult
        {
            FString File;
            int32 Routes=0, Number=0;
            double Since=-100., Time=0., Metres=0., Watts=0., Gap=0.;
            bool Climb=false, HasGap=false, FromEffort=false;
        };
        static FResult Badge;
        if(Badge.File!=S.File || S.Finishes<Badge.Routes)
        {
            Badge=FResult{};
            Badge.File=S.File;
            // Restored totals may already contain previous laps.
            if(S.Resumed)Badge.Routes=S.Finishes;
        }
        const bool Route=S.Finishes>Badge.Routes;
        const bool NewEffort=G.ShowResult() && (G.ResultNumber!=Badge.Number || !Badge.FromEffort);
        if(NewEffort || Route)
        {
            Badge.Routes=S.Finishes;
            Badge.FromEffort=NewEffort;
            Badge.Climb=NewEffort && G.IsClimb;
            Badge.Number=NewEffort?G.ResultNumber:Badge.Routes;
            Badge.Time=NewEffort?G.ResultTime:S.MovingTime;
            Badge.Metres=NewEffort?G.ResultMetres:S.MetresEarned;
            Badge.Watts=NewEffort?G.ResultWatts:S.Kilocalories*(4184.*.24)/FMath::Max(.001,S.MovingTime);
            Badge.Gap=G.ResultGap;
            Badge.HasGap=NewEffort && G.HasGap;
            Badge.Since=Now;
        }
        float Age=float(Now-Badge.Since);
        bool Visible=Badge.FromEffort ? G.ShowResult() : (Badge.Routes>0 && Age<11.f);
#if !UE_BUILD_SHIPPING
        if(!S.IsOpen() && FParse::Param(DrivHub::Args(),TEXT("DrivCelebrationPreview")))
        {
            static const double Origin=Now;
            double T=CaptureTime>=0.?CaptureTime:Now-Origin;
            FParse::Value(DrivHub::Args(),TEXT("DrivCelebrationTime="),T);
            if(FMath::IsFinite(T)){Visible=true;Age=float(FMath::Fmod(FMath::Max(0.,T),double(Duration)));}
        }
#endif
        if(!Visible || Age<0.f)return;
        if(Age<Duration)
        {
            FArt Art(P);
            Fireworks(Art,W,Age);
        }
        const bool English=DrivHub::English();
        const float Alpha=Rise(0.f,.24f,Age)*(1.f-Rise(10.5f,11.f,Age));
        const float Width=554.f,Height=193.f;
        const float X=(W-Width)*.5f,Y=Top-13.f*(1.f-Alpha);
        const Colour Accent=Tint(0x81efd8,Alpha);
        const Colour White=Fade(DrivMarine::White,Alpha), Pale=Fade(DrivMarine::Secondary,Alpha);
        const Colour Stroke=Fade(DrivMarine::Stroke,Alpha);
        P.Rect(X,Y+5.f,Width,Height,Tint(0x040d20,.22f*Alpha),21.f);
        P.Rect(X,Y,Width,Height,Fade(Accent,.78f),21.f);
        P.Rect(X+1.f,Y+1.f,Width-2.f,Height-2.f,Tint(0x081c40,.985f*Alpha),20.f);
        P.Rect(X+23,Y+20,2,29,Accent);
        for(int32 I=0;I<5;++I)for(int32 J=0;J<3;++J)if((I+J)%2==0)
            P.Rect(X+25+I*6,Y+20+J*6,6,6,Accent,0);
        FString Title;
        const bool RatesFinish=Badge.Climb && OnCollDeRates(Ride,0);
        const bool TryvannFinish=Badge.Climb && OnTryvannClimb(Ride,0);
        if(TryvannFinish)
            Title=FString(English?TEXT("TRYVANN   /   EFFORT "):TEXT("TRYVANN   /   DRAG "))+FString::FromInt(Badge.Number);
        else if(RatesFinish)
            Title=TEXT("COLL DE RATES");
        else if(Badge.Climb)
            Title=FString(English?TEXT("GÅSBU   /   EFFORT "):TEXT("GÅSBU   /   DRAG "))+FString::FromInt(Badge.Number);
        else if(S.bTrack)Title=English?TEXT("LAP COMPLETE"):TEXT("RUNDE FULLFØRT");
        else Title=English?TEXT("ROUTE COMPLETE"):TEXT("RUTE FULLFØRT");
        P.Caption(X+71,Y+20,Title,Accent,23,298,false,true);
        P.Caption(X+378,Y+25,S.bTrainer?(English?TEXT("TRAINER"):TEXT("RULLE")):
            English?TEXT("MANUAL TEST"):TEXT("MANUELL TEST"),Pale,13,152,true,true);
        P.Rect(X+23,Y+60,508,1,Stroke);
        const auto Result=[&](float A,float Size,const TCHAR* Header,const FString& Value){
            P.Caption(X+A,Y+75,Header,Pale,13,Size,true,true);
            P.Caption(X+A,Y+95,Value,White,26,Size,true,true);
        };
        const int32 N=FMath::Max(0,FMath::RoundToInt32(Badge.Time*10.));
        const FString Time=N>=36000?FString::Printf(TEXT("%d:%02d:%02d"),N/36000,N/600%60,N/10%60):
            FString::Printf(TEXT("%02d:%02d,%d"),N/600,N/10%60,N%10);
        const auto Number=[&](const FString& Text){return English?Text:Text.Replace(TEXT("."),TEXT(","));};
        Result(13,134,English?TEXT("TIME"):TEXT("TID"),Time);
        Result(150,123,English?TEXT("DISTANCE"):TEXT("DISTANSE"),Number(FString::Printf(TEXT("%.2f km"),Badge.Metres*.001)));
        Result(276,118,English?TEXT("AVG. POWER"):TEXT("SNITTEFFEKT"),FString::Printf(TEXT("%.0f W"),Badge.Watts));
        Result(397,144,English?TEXT("AVG. SPEED"):TEXT("SNITTFART"),Number(FString::Printf(TEXT("%.1f"),Badge.Metres*3.6/FMath::Max(.001,Badge.Time)))+(English?TEXT(" km/h"):TEXT(" km/t")));
        for(int32 I:{148,274,395})P.Rect(X+I,Y+77,1,42,Stroke);
        P.Rect(X+23,Y+136,508,1,Stroke);
        FString Notice;
        Colour Tone=Accent;
        if(Badge.HasGap)
        {
            Notice=FMath::Abs(Badge.Gap)<.05?(English?TEXT("Level with Ghost"):TEXT("Likt med Ghost")):
                Number(FString::Printf(TEXT("%.1f s"),FMath::Abs(Badge.Gap)))+(Badge.Gap>0.?
                    (English?TEXT(" ahead of Ghost"):TEXT(" foran Ghost")):(English?TEXT(" behind Ghost"):TEXT(" bak Ghost")));
            if(Badge.Gap<-.05)Tone=Fade(DrivMarine::Pulse,Alpha);
        }
        else if(RatesFinish || TryvannFinish)Notice=English?TEXT("K   Leaderboard"):TEXT("K   Resultatliste");
        else if(Badge.Climb)Notice=English?TEXT("E   Choose another climb"):TEXT("E   Ta ett drag til");
        else if(Ride.bPausedRide)Notice=English?TEXT("Save or review the ride below"):TEXT("Se resultatene og lagre økta under");
        else Notice=English?TEXT("Keep riding or pause to save"):TEXT("Sykle videre eller ta pause for å lagre");
        P.Caption(X+24,Y+155,Notice,Tone,17,380,false,true);
        if(Badge.FromEffort)P.Caption(X+408,Y+156,English?TEXT("V   Dismiss"):TEXT("V   Lukk"),Pale,15,120,true,true);
    }
}
