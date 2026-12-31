#pragma once
#include "CoreMinimal.h"
#include "UpcomingGrades.h"
#include "U2Trainer.h"

// Shared by the two native riding worlds. Measurements use HUD units and
// the same painter as the pause controls so the layout survives changes in DPI.
namespace RidePanels
{
    struct FStyle
    {
        FLinearColor Ink, Rose, Blue, White, Muted, Green, Stroke, Violet, Amber;
        bool English;
    };
    inline FString Whole(double N){return FString::FromInt(FMath::RoundToInt32(N));}
    inline FString Decimal(double N,int Places=1)
    {
        return (Places==2?FString::Printf(TEXT("%.2f"),N):FString::Printf(TEXT("%.1f"),N)).Replace(TEXT("."),TEXT(","));
    }
    inline FString Clock(double Seconds)
    {
        const int32 N=FMath::Max(0,FMath::FloorToInt32(Seconds));
        return FString::Printf(TEXT("%02d:%02d:%02d"),N/3600,(N/60)%60,N%60);
    }
    inline FString Gap(double Seconds)
    {
        const int32 T=FMath::RoundToInt32(FMath::Abs(Seconds)*10.);
        return T<600?Decimal(T*.1)+TEXT(" s"):FString::Printf(TEXT("%d:%02d,%d"),T/600,T/10%60,T%10);
    }

    template<class TPainter,class TBike,class TDigits>
    void Metrics(const TPainter& P,const TBike& B,const TDigits& Digits,const FStyle& C,
                 float W,bool Minimal,const TCHAR* Region,const TCHAR* Source,bool HasSignal)
    {
        const FString Watts=HasSignal ? Whole(B.Power) : FString(TEXT("--"));
        const FString HR=B.Bpm>0. ? Whole(B.Bpm) : FString(TEXT("--"));
        const FString RPM=HasSignal ? Whole(B.Rpm) : FString(TEXT("--"));
        const FString Kmh=Decimal(B.Speed*3.6);
        // Preserve the active session's totals after an in-ride reset. Preview
        // and assisted runs without persisted samples still use the bike clock.
        const FString Km=Decimal(FMath::Max(B.Distance,B.Session.MetresEarned)*.001,2);
        const FString Elapsed=Clock(FMath::Max(B.Seconds,B.Session.MovingTime));
        if(Minimal)
        {
            const float Left=W*.5f-365.f;
            P.Rect(Left,21,730,70,C.Ink,17);
            const auto Cell=[&](float X,float Width,const FString& Value,const TCHAR* Title,FLinearColor Colour){
                if(X>0.f)P.Rect(Left+X,34,1,44,C.Stroke);
                P.Caption(Left+X+4,30,Title,C.Muted,12,Width-8,true,true);
                P.Caption(Left+X+4,48,Value,Colour,29,Width-8,true,true);
            };
            Cell(0,98,Watts,TEXT("WATT"),C.Blue);
            Cell(98,87,HR,C.English?TEXT("BPM"):TEXT("PULS"),C.Rose);
            Cell(185,83,RPM,TEXT("RPM"),C.White);
            Cell(268,98,Kmh,C.English?TEXT("KM/H"):TEXT("KM/T"),C.White);
            Cell(366,116,Km,TEXT("KM"),C.White);
            Cell(482,150,Elapsed,C.English?TEXT("TIME"):TEXT("TID"),C.White);
            Cell(632,98,Decimal(B.Grade)+TEXT("%"),C.English?TEXT("GRADE"):TEXT("HELLING"),B.Grade>6.?C.Amber:C.Green);
            return;
        }
        P.Rect(28,26,292,226,C.Ink,18);
        const auto Status=HasSignal?(B.bLive?C.Green:C.Blue):C.Rose;
        P.Brand(42,37,95.f);
        P.Rect(210,45,7,7,Status,3.5f);
        P.Caption(138,42,Region,C.Muted,12,66,true,true);
        P.Caption(219,42,Source,Status,12,87,true,true);
        Digits(43,62,Watts,C.White,Watts.Len()>=4?60.f:72.f);
        P.Caption(197,68,TEXT("WATT"),C.Blue,17.f,105,false,true);
        const FString Ratio=!HasSignal || B.Mass<=0.?FString(TEXT("--")):Decimal(B.Power/B.Mass,2);
        P.Caption(197,93,Ratio+TEXT(" W/kg"),C.White,17,108,false,true);
        if(B.bLive && B.Session.ControlsGrade() && U2Trainer::Get().Erg && U2Trainer::Get().Applied>0)
            P.Caption(197,115,FString(C.English?TEXT("Set "):TEXT("Rulle "))+FString::FromInt(U2Trainer::Get().Applied)+TEXT(" W"),C.Green,14,108);
        else if(B.bLive && !U2Trainer::Get().Erg && B.Session.ControlsGrade() && B.Session.TrainerGear>0)
            P.Caption(197,115,FString(C.English?TEXT("Gear "):TEXT("Gir "))+FString::FromInt(B.Session.TrainerGear),C.Green,14,108);
        P.Rect(46,140,256,1,C.Stroke);
        const auto Sensor=[&](float X,const FString& Data,const TCHAR* Unit,FLinearColor Colour){
            Digits(X,150,Data,Colour,28.f);
            P.Caption(X+2,178,Unit,C.Muted,12.f);
        };
        Sensor(44,HR,C.English?TEXT("BPM"):TEXT("PULS"),C.Rose);
        Sensor(129,RPM,TEXT("RPM"),C.White);
        Sensor(218,Kmh,C.English?TEXT("KM/H"):TEXT("KM/T"),C.White);
        P.Rect(46,198,256,1,C.Stroke);
        P.Caption(45,211,Km+TEXT(" km"),C.Blue,21,117,false,true);
        P.Rect(168,210,1,25,C.Stroke);
        P.Caption(178,211,Elapsed,C.White,21,127,true,true);
    }

    template<class TPainter,class TGhost>
    void Rival(const TPainter& P,const TGhost& G,const FStyle& C,float W,float Y)
    {
        const FString Name=G.Label();
        if(Name.IsEmpty())return;
        const float Width=G.Active?470.f:352.f;
        const float X=(W-Width)*.5f;
        P.Rect(X,Y,Width,G.Active?64.f:41.f,C.Ink,15);
        P.Rect(X+16,Y+(G.Active?14.f:12.f),4,G.Active?36.f:17.f,C.Violet,2);
        if(!G.Active)
        {
            P.Caption(X+31,Y+11,Name,C.Violet,17,Width-47,false,true);
            return;
        }
        const bool Even=FMath::Abs(G.AheadSeconds)<.05 && FMath::Abs(G.AheadMetres)<.5;
        const bool Leading=FMath::Abs(G.AheadSeconds)<.05 ? G.AheadMetres>0. : G.AheadSeconds>0.;
        const FLinearColor Accent=Even?C.White:Leading?C.Green:C.Rose;
        P.Caption(X+32,Y+10,TEXT("GHOST RIDER"),C.Violet,12,176,false,true);
        P.Caption(X+32,Y+30,Name,C.White,17,177,false,true);
        P.Rect(X+221,Y+11,1,42,C.Stroke);
        const TCHAR* State=Even?(C.English?TEXT("LEVEL"):TEXT("LIKT")):
            Leading?(C.English?TEXT("AHEAD"):TEXT("FORAN")):(C.English?TEXT("BEHIND"):TEXT("BAK"));
        P.Caption(X+234,Y+9,State,Accent,13,115,true,true);
        P.Caption(X+230,Y+27,Gap(G.AheadSeconds),Accent,23,124,true,true);
        P.Caption(X+354,Y+9,C.English?TEXT("GAP"):TEXT("AVSTAND"),C.Muted,13,105,true,true);
        const double Apart=FMath::Abs(G.AheadMetres);
        P.Caption(X+354,Y+27,Apart<1000.?Whole(Apart)+TEXT(" m"):Decimal(Apart*.001,2)+TEXT(" km"),C.White,22,105,true,true);
    }

    template<class TPainter>
    void Keys(const TPainter& P,const FStyle& C,float W,bool RoadStop,bool Gasbu,bool Sensor)
    {
        constexpr float Width=610;
        const float L=(W-Width)*.5f;
        P.Rect(L,26,Width,37,C.Ink.CopyWithNewOpacity(.86f),12);
        const auto Key=[&](float X,float Span,float KeyW,const TCHAR* K,const TCHAR* Meaning){
            P.Rect(L+X,34,KeyW,21,C.Stroke,5);
            P.Caption(L+X+1,38,K,C.White,13,KeyW-2,true,true);
            P.Caption(L+X+KeyW+7,37,Meaning,C.Muted,14,Span-KeyW-12);
        };
        Key(13,144,81,C.English?TEXT("Space"):TEXT("Mellomrom"),TEXT("Pause"));
        Key(162,99,23,TEXT("C"),C.English?TEXT("Camera"):TEXT("Kamera"));
        Key(262,108,23,TEXT("V"),C.English?TEXT("Display"):TEXT("Visning"));
        Key(370,97,32,TEXT("F7"),TEXT("Ghost"));
        if(RoadStop)Key(467,138,23,TEXT("P"),C.English?TEXT("Road stop"):TEXT("Pissestopp"));
        else if(Gasbu)Key(467,138,23,TEXT("E"),C.English?TEXT("Repeat climb"):TEXT("Nytt drag"));
        else if(Sensor)Key(467,138,32,TEXT("F6"),C.English?TEXT("Pair in pause"):TEXT("Koble i pause"));
        else Key(467,138,35,TEXT("Tab"),C.English?TEXT("Map"):TEXT("Kart"));
    }

    template<class TPainter,class TLine>
    void Terrain(const TPainter& P,const RideAhead::Profile& Road,const FStyle& C,float Y,const TLine& Line)
    {
        if(Road.Span<1.)return;
        P.Rect(28,Y,422,98,C.Ink,15);
        const FString Range=Road.Span<1000.?Whole(Road.Span)+TEXT(" m"):Decimal(Road.Span*.001)+TEXT(" km");
        const FString Prefix=C.English?TEXT("NEXT "):TEXT("NESTE ");
        P.Caption(45,Y+11,Prefix+Range+TEXT("    +")+Whole(Road.Gain)+TEXT(" m"),C.White,15,195,false,true);
        FString Advisory;
        if(Road.Steepest>=2.)
        {
            Advisory=Decimal(Road.Steepest)+TEXT(" %");
            Advisory+=Road.At<10. ? (C.English?TEXT(" now"):TEXT(" nå")) :
                FString(C.English?TEXT(" in "):TEXT(" om "))+Whole(Road.At)+TEXT(" m");
        }
        else Advisory=C.English?TEXT("No steep climbs"):TEXT("Ingen bratte bakker");
        const auto Tint=[&](double Grade){return Grade>=8.?C.Rose:Grade>=5.?C.Amber:Grade>=2.?C.Green:C.Blue;};
        P.Caption(241,Y+11,Advisory,Tint(Road.Steepest),15,195,true,true);
        constexpr int Count=RideAhead::Sections;
        const double Span=FMath::Max(8.,Road.High-Road.Low);
        const auto X=[](int I){return 47.f+3.84f*I;};
        const auto Z=[&](int I){return Y+82.f-42.f*float((Road.Z[I]-Road.Low)/Span);};
        for(int I=0;I<=Count;I+=25)P.Rect(X(I),Y+36,1,49,C.Stroke.CopyWithNewOpacity(.7f));
        for(int I=0;I<Count;++I)
        {
            const auto Colour=Tint(Road.Grade(I));
            const float Top=Z(I);
            P.Rect(X(I),Top,3.9f,Y+86.f-Top,Colour.CopyWithNewOpacity(.28f),0);
            Line(X(I),Top,X(I+1),Z(I+1),Colour,2.7f);
        }
        P.Rect(42,Z(0)-5,10,10,C.White,5);
        if(Road.Steepest>=2. && Road.At>=10.)
        {
            const int N=FMath::Clamp(FMath::RoundToInt32(Count*Road.At/Road.Span),0,Count);
            P.Rect(X(N)-4,Z(N)-4,8,8,Tint(Road.Steepest),4);
        }
    }
}
