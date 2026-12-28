#pragma once
#include "DrivGameMode.h"
#include "DrivMarine.h"
#include "Math/RandomStream.h"

namespace FtpHUD
{
    inline const FLinearColor Panel=DrivMarine::Ink, Glacier=DrivMarine::Accent, Honey=DrivMarine::Positive,
        Foam=DrivMarine::White, Steel=DrivMarine::Secondary, Lagoon=DrivMarine::Positive;

    // A fixed field of falling flakes projected towards the viewer. Each
    // particle advances on its own depth cycle. No time advances in pause.
    template<class TStroke>
    void Snowfall(const ADrivPawn& P,float W,float H,const TStroke& Stroke)
    {
        const double Up=(P.Metres-FtpHill::HillStart)/(FtpHill::Summit-FtpHill::HillStart);
        const double Down=(P.Metres-FtpHill::Summit)/(FtpHill::Coast-FtpHill::Summit);
        const float Density=float(FMath::SmoothStep(.66,.96,Up)*(1.-FMath::SmoothStep(.03,.34,Down)));
        if(Density<.001f) return;

        const float T=float(P.Seconds);
        FRandomStream Stream(18671);
        for(int32 I=0;I<260;++I)
        {
            const float U=Stream.FRand(), V=Stream.FRand(), R=Stream.FRand();
            const float Age=FMath::Frac(Stream.FRand()+T*(.16f+.21f*R));
            const float Zoom=1.f/(1.14f-.99f*Age);
            const float X=(U-.5f+.05f*Age+.012f*FMath::Sin(8.f*Age+I))*Zoom;
            const float Y=(V-.79f+.59f*Age)*Zoom;
            if(FMath::Abs(X)>.52f || FMath::Abs(Y)>.52f) continue;
            const float Size=(.80f+.77f*R)*Zoom;
            const float Opacity=Density*FMath::SmoothStep(.0f,.14f,Age)*(1.f-FMath::SmoothStep(.77f,1.f,Age));
            const float PX=W*(.5f+X), PY=H*(.5f+Y);
            const float DX=Size*(X+.12f), DY=Size*(Y+.68f);
            // The closest flakes fall out of focus just as they pass the camera.
            if(Size>2.3f) Stroke(PX-DX,PY-DY,DX*3.2f,DY*3.2f,Size*2.f,.11f*Opacity);
            Stroke(PX,PY,DX,DY,Size,.71f*Opacity);
        }
        // A few short-lived, soft crystals catch on the outer part of the lens.
        for(int32 I=0;I<8;++I)
        {
            const float Side=.04f+.19f*Stream.FRand();
            const float X=W*(I%2 ? Side : 1.f-Side), Y=H*(.28f+Stream.FRand()*.58f);
            const float Age=FMath::Frac(T*(.10f+.08f*Stream.FRand())+Stream.FRand());
            if(Age>.48f) continue;
            const float Fade=FMath::SmoothStep(.0f,.04f,Age)*(1.f-FMath::SmoothStep(.08f,.48f,Age));
            const float A=Density*Fade, Radius=(5.f+I*.7f)*(1.f-Age);
            for(int32 J=0;J<3;++J)
            {
                const float Phi=I+J*float(UE_PI/3.);
                const float DX=Radius*FMath::Cos(Phi), DY=Radius*FMath::Sin(Phi);
                Stroke(X-DX,Y-DY,DX*2.f,DY*2.f,3.5f,A*.08f);
                Stroke(X-DX,Y-DY,DX*2.f,DY*2.f,1.3f,A*.27f);
            }
        }
    }

    template<class TBox,class TLabel>
    void Choice(float X,float Y,bool Selected,const TBox& Box,const TLabel& Label)
    {
        Box(X,Y,949,68,Selected?DrivMarine::Hot:DrivMarine::Soft);
        Box(X+5,Y+12,3,44,Glacier,1.5f);
        Box(X+14,Y+14,40,40,Glacier);
        Label(X+27,Y+22,TEXT("F"),Panel,24.f);
        Label(X+72,Y+11,TEXT("FTP Hill"),Foam,22.f);
        Label(X+72,Y+39,TEXT("CA. 60 MIN"),Glacier,14.f);
        Label(X+244,Y+11,TEXT("20 min FTP-test i 6 % stigning"),Foam,21.f);
        Label(X+244,Y+39,TEXT("Fra kysten til snøen og ned på den andre siden"),Steel,15.f);
        // Schematic route silhouette. The live chart samples the road itself.
        for(int32 I=0;I<96;++I)
        {
            const double M=FtpHill::Finish*I/95.;
            const float Profile=float(FMath::Clamp((M-FtpHill::WarmEnd)/(FtpHill::RiseEnd-FtpHill::WarmEnd),0.,1.)*.16
                +FMath::Clamp((M-FtpHill::HillStart)/(FtpHill::Summit-FtpHill::HillStart),0.,1.)*.84
                -FMath::Clamp((M-FtpHill::Summit)/(FtpHill::Coast-FtpHill::Summit),0.,1.));
            Box(X+735+I*2,Y+52-Profile*38,2,2+Profile*38,
                M>=FtpHill::HillStart && M<FtpHill::Summit?Glacier:Lagoon);
        }
    }

    template<class TBox,class TLabel,class TDigits,class TWhole,class TDecimal>
    void Ride(const ADrivPawn& P,float W,float H,const TBox& Box,const TLabel& Label,
        const TDigits& Digits,const TWhole& Whole,const TDecimal& Decimal)
    {
        using namespace FtpHill;
        const double Gates[]={0.,WarmEnd,RiseEnd,HillStart,Summit,Coast,Finish};
        const FLinearColor Accents[]={Lagoon,Honey,Lagoon,Glacier,Steel,Lagoon};
        const TCHAR* Stages[]={TEXT("OPPVARMING"),TEXT("KORT BAKKE"),TEXT("FLATT"),
            TEXT("FTP HILL"),TEXT("UTFOR"),TEXT("KYSTEN")};
        const auto StageAt=[&](double M)
        {
            int32 Index=0;
            while(Index<5 && M>=Gates[Index+1]) ++Index;
            return Index;
        };
        const bool FreeRide=P.Lap>1;
        const int32 Stage=StageAt(P.Metres);
        const FLinearColor Accent=Accents[Stage];
        const double Left=FMath::Max(0.,Gates[Stage+1]-P.Metres);
        const float Progress=FreeRide?float(P.Metres/P.CourseLength()):Stage==3?float(P.Ftp.Elapsed/TestSeconds):
            Stage==0?float(P.Seconds/WarmSeconds):float(1.-Left/(Gates[Stage+1]-Gates[Stage]));
        const bool Timed=!FreeRide && (Stage==0 || Stage==3);
        const bool ValidResult=P.Ftp.bComplete && P.Ftp.bValid;
        const bool Invalid=Stage>=3 && !P.Ftp.bValid;

        // The rider marker and all six colours map to the same distance
        // coordinate as the mesh, even through the two fixed-time sectors.
        const float Chart=W-314;
        for(int32 I=0;I<134;++I)
        {
            const double M=P.CourseLength()*I/133.;
            const float Height=float((P.ElevationAt(M)-P.MinHeight)/(P.MaxHeight-P.MinHeight))*34.f;
            const FLinearColor Colour=Accents[StageAt(M)];
            Box(Chart+2*I,153-Height,2,Height+5,Colour.CopyWithNewOpacity(M<P.Metres?.93f:.36f));
            Box(Chart+2*I,152-Height,2,2,Colour);
        }
        const float Marker=Chart+float(266.*P.Metres/P.CourseLength());
        const float Peak=152.f-float((P.ElevationAt(P.Metres)-P.MinHeight)/(P.MaxHeight-P.MinHeight))*34.f;
        Box(Marker,Peak-7,2,167-Peak,Foam);
        Box(Marker-3,Peak-7,8,8,Foam);

        // Countdown for timed stages, otherwise distance remaining in this stage.
        const float A=W*.5f-218.f;
        Box(A,26,436,104,Panel);
        Box(A+209,42,1,69,FLinearColor(.15f,.25f,.31f,.7f));
        Label(A+20,39,FreeRide?FString(TEXT("FRI SYKLING")):FString::Printf(TEXT("%02d   /   %s"),Stage+1,Stages[Stage]),Accent,16.f);
        if(FreeRide)
        {
            Digits(A+16,61,Decimal((P.CourseLength()-P.Metres)*.001),Foam,48);
            Label(A+133,81,TEXT("km igjen"),Steel,15.f);
        }
        else if(Timed)
        {
            const double Remaining=Stage==3?TestSeconds-P.Ftp.Elapsed:WarmSeconds-P.Seconds;
            const int32 Sec=FMath::Max(0,FMath::CeilToInt32(Remaining));
            Digits(A+16,60,FString::Printf(TEXT("%02d:%02d"),Sec/60,Sec%60),Sec<=10?Honey:Foam,55);
        }
        else
        {
            const bool Km=Left>=1000.;
            Digits(A+16,61,Km?Decimal(Left*.001):Whole(Left),Foam,48);
            Label(A+133,81,Km?TEXT("km igjen"):TEXT("m igjen"),Steel,15.f);
        }
        if(FreeRide)
        {
            Label(A+232,39,TEXT("RUNDE"),Accent,16.f);
            Digits(A+228,60,Whole(P.Lap),Foam,55);
        }
        else if(Stage==3 && !Invalid)
        {
            Label(A+232,39,TEXT("TESTSNITT   /   W"),Accent,16.f);
            Digits(A+228,60,P.Ftp.Elapsed>0.?Whole(P.Ftp.Average()):FString(TEXT("--")),Foam,55);
        }
        else
        {
            const TCHAR* Titles[]={TEXT("NESTE   /   5 %"),TEXT("NESTE   /   FLATT"),TEXT("NESTE   /   6 %"),
                TEXT("FTP HILL"),TEXT("NESTE   /   KYSTEN"),TEXT("TILBAKE TIL START")};
            const TCHAR* Hints[]={TEXT("3 min ved 400 W"),TEXT("7 min ved 200 W"),TEXT("20 min FTP-test"),
                TEXT("Ufullstendig test"),TEXT("Ned til havet"),TEXT("Siste etappe")};
            Label(A+232,46,P.bFinished?TEXT("TUR FULLFØRT"):Titles[Stage],Accent,15.f);
            Label(A+232,77,P.bFinished?TEXT("I mål"):Hints[Stage],Foam,20.f);
        }
        Box(A+14,121,408,4,FLinearColor(.055f,.119f,.154f));
        Box(A+14,121,408*FMath::Clamp(Progress,0.f,1.f),4,Accent);
        if(Timed)
            for(int32 I=1;I<(Stage==3?20:10);++I)
                Box(A+14+408.f*I/(Stage==3?20.f:10.f),121,1,4,Panel);

        if(ValidResult || Invalid)
        {
            const float X=W-411,Y=H-120;
            Box(X,Y,383,93,Panel);
            Box(X+7,Y+15,3,63,ValidResult?Glacier:Honey,1.5f);
            if(ValidResult)
            {
                Label(X+19,Y+13,P.Ftp.bFromTrainer?TEXT("ESTIMERT FTP   /   W"):TEXT("FTP   /   DEMO   /   W"),Glacier,15.f);
                Digits(X+15,Y+35,Decimal(P.Ftp.Estimate()),Foam,46);
                Label(X+199,Y+17,Whole(P.Ftp.Average())+TEXT(" W i 20 min"),Foam,18.f);
                Label(X+199,Y+52,TEXT("95 % av snittet"),Steel,16.f);
            }
            else
            {
                Label(X+20,Y+17,TEXT("UFULLSTENDIG TEST"),Honey,17.f);
                Label(X+20,Y+49,TEXT("Kjør hele FTP Hill uten pause for å få et estimat."),Foam,16.f);
            }
        }
        if(!P.bPausedRide || P.Session.IsOpen()) return;
        const float X=FDrivDock::Left(W,true),Y=H-FDrivDock::PauseOffset;
        Box(X,Y,712,145,Panel);
        Box(X+17,Y,678,3,Accent,1.5f);
        Label(X+22,Y+14,P.bDropped?TEXT("Signal mistet. Koble til rulla på nytt."):
            P.bSensorOnly && !P.bLive?TEXT("Venter på watt fra rulla"):
            P.bFinished?(P.Session.IsOpen()?
                (P.Session.bCompleted?TEXT("RUTE FULLFØRT"):TEXT("I MÅL   /   Ingen medalje etter hopp")):
                TEXT("I MÅL     /     G   Velg ny rute")):P.Seconds>0.?
            TEXT("MELLOMROM    /    Fortsett turen"):TEXT("MELLOMROM    /    Start turen"),Foam,23.f);
        if (P.bSensorOnly)
            Label(X+22,Y+51,FString::Printf(TEXT("%.1f kg [venstre / høyre]     %s     Test uten pause     C   Kamera     M   Lyd"),
                P.Mass,P.Session.ControlsGrade()?TEXT("Løypestyring    Gir [opp / ned]"):TEXT("Kun målinger")),Steel,15.f);
        else Label(X+22,Y+51,FString::Printf(TEXT("Vekt  %.1f kg  [venstre / høyre]       Test uten pause       C   Kamera       M   Lyd"),
            P.Mass),Steel,15.f);
        Label(X+22,Y+82,P.Session.IsOpen()?TEXT("ESC   Hovedmeny      R   Til start      V   Datafelt      H   Skjul målinger"):TEXT("G   Ruter      K   Utstyr      R   Til start      V   Datafelt      H   Skjul målinger"),Glacier,15.f);
        Label(X+22,Y+112,P.bSensorOnly || P.bLive || P.bDropped?
            TEXT("10 min flatt    /    5 %    /    flatt    /    20 min på 6 %    /    utfor og langs kysten"):
            TEXT("DEMO     1   Bakke     2   Flatt     3   FTP Hill     4   Snø     5   Topp     6   Kyst"),Honey,15.f);
    }
}
