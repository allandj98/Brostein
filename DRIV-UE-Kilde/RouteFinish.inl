    // Shared by the three world builds. Show one check mark per completed route.
    inline void Draw(const DrivMarine::FPainter& P,const FDrivSession& Session,float W,float Top,double CaptureTime=-1.)
    {
        static FString SessionId;
        static int32 Seen=0;
        static double Start=-100.;
        const double Now=FPlatformTime::Seconds();
        float Age=Duration;
        if(Session.IsOpen())
        {
            if(SessionId!=Session.File || Session.Finishes<Seen)
            {
                SessionId=Session.File;
                Seen=0;
                Start=-100.;
            }
            if(Session.Finishes>Seen)
            {
                Seen=Session.Finishes;
                Start=Now;
            }
            if(Seen>0) Age=float(Now-Start);
        }
#if !UE_BUILD_SHIPPING
        else if(FParse::Param(DrivHub::Args(),TEXT("DrivCelebrationPreview")))
        {
            static const double Origin=Now;
            double Time=CaptureTime>=0.?CaptureTime:Now-Origin;
            FParse::Value(DrivHub::Args(),TEXT("DrivCelebrationTime="),Time);
            if(FMath::IsFinite(Time)) Age=float(FMath::Fmod(FMath::Max(0.,Time),double(Duration)));
        }
#endif
        if(Age<0.f || Age>=Duration) return;
        FArt Art(P);
        Fireworks(Art,W,Age);
        const float Alpha=Rise(0.f,.23f,Age)*(1.f-Rise(5.16f,Duration,Age));
        const float Width=365.f,Height=102.f;
        const float X=(W-Width)*.5f,Y=Top-16.f*(1.f-Alpha);
        const Colour Accent=Tint(0x81efd8,Alpha);
        P.Rect(X,Y+5.f,Width,Height,Tint(0x040d20,.22f*Alpha),21.f);
        P.Rect(X,Y,Width,Height,Fade(Accent,.78f),21.f);
        P.Rect(X+1.f,Y+1.f,Width-2.f,Height-2.f,Tint(0x081c40,.98f*Alpha),20.f);
        P.Rect(X+97.f,Y+19.f,1.f,Height-38.f,Tint(0x38547f,Alpha),0.f);
        const V Icon(X+49.f,Y+Height*.5f+4.f);
        P.Rect(Icon.X-23.f,Icon.Y-27.f,46,46,Accent,23);
        const V A=Icon+V(-12,-5),B=Icon+V(-3,4),C=Icon+V(13,-12);
        const Colour Mark=Tint(0x081c40,Alpha);
        Art.Quad(A+V(0,-3),A+V(-3,0),B+V(0,3),B+V(3,0),Mark,Mark);
        Art.Quad(B+V(0,3),B+V(-3,0),C+V(-3,0),C+V(0,3),Mark,Mark);
        Art.Flush();
        P.Caption(X+119.f,Y+23.f,TEXT("RUTE FULLFØRT"),Accent,14.f,Width-137.f,false,true);
        P.Caption(X+119.f,Y+48.f,TEXT("Godt syklet!"),Fade(DrivMarine::White,Alpha),26.f,Width-137.f,false,true);
    }
}
