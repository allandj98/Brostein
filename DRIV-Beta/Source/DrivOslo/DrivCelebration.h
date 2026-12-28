#pragma once

#include "DrivWindow.h"
#include "Async/Async.h"
#include "Math/RandomStream.h"
#include "Misc/FileHelper.h"

namespace DrivCelebration
{
    constexpr float Duration=6.f;
    using V=FVector2f;
    using Colour=FLinearColor;
    using DrivMarine::Tint;

    // Read an already committed receipt. No economy, input or simulation
    // changes belong to the HUD. The worker receives only a copy of the path.
    inline FString ReadReceipt(const FString& Path)
    {
        const int64 Size=IFileManager::Get().FileSize(*Path);
        if(Size<=0 || Size>2048) return {};
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*Path,FILEREAD_Silent) || Data.Num()!=Size) return {};
        const int32 Skip=Size>=3 && Data[0]==0xef && Data[1]==0xbb && Data[2]==0xbf ? 3 : 0;
        FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Data.GetData()+Skip),Data.Num()-Skip);
        return FString(Text.Length(),Text.Get());
    }

    struct FPlayback
    {
        FString SessionId, Receipt;
        TFuture<FString> Reading;
        int32 Seen=0;
        double Start=-100., Poll=0.;
        bool Premium=false;

        float Update(const FDrivSession& Session,double Now)
        {
            if(SessionId!=Session.File)
            {
                *this=FPlayback{};
                SessionId=Session.File;
            }
            // Finishes counts whole routes, including subsequent laps. A split
            // or a turn on an incomplete ride must never trigger this sequence.
            if(Session.Finishes>Seen)
            {
                Seen=Session.Finishes;
                Start=Poll=Now;
                Reading=TFuture<FString>();
                Receipt.Reset();
                Premium=false;
            }
            const float Age=float(Now-Start);
            if(!Seen || Age>=Duration) return Duration;
            if(Reading.IsValid() && Reading.IsReady())
            {
                FString Kind, Reward;
                if(Reading.Get().Split(TEXT("\n"),&Kind,&Reward))
                {
                    Kind.TrimStartAndEndInline();
                    Reward.TrimStartAndEndInline();
                    if((Kind==TEXT("premium") || Kind==TEXT("normal")) && !Reward.IsEmpty() &&
                        !Reward.Contains(TEXT("\n")) && !Reward.Contains(TEXT("\r")))
                    {
                        Premium=Kind==TEXT("premium");
                        Receipt=MoveTemp(Reward);
                    }
                }
                Reading=TFuture<FString>();
            }
            if(Receipt.IsEmpty() && Age<3.5f && Now>=Poll && !Reading.IsValid())
            {
                Poll=Now+(Age<1.0f?.08:.2);
                const FString Path=SessionId+TEXT(".reward-")+FString::FromInt(Seen);
                Reading=Async(EAsyncExecution::ThreadPool,[Path](){return ReadReceipt(Path);});
            }
            return Age;
        }
    };

    inline float Rise(float A,float B,float T){return FMath::SmoothStep(A,B,T);}
    inline Colour Fade(Colour C,float Opacity){C.A*=Opacity;return C;}
    inline V Polar(float Angle){return V(FMath::Cos(Angle),FMath::Sin(Angle));}

    // Use one translucent triangle batch per layer. Per-vertex alpha allows
    // comet trails to taper to zero, unlike the opaque Canvas line helper.
    struct FArt
    {
        const DrivMarine::FPainter& P;
        TArray<FCanvasUVTri> Triangles;
        explicit FArt(const DrivMarine::FPainter& In):P(In){Triangles.Reserve(3000);}
        void Tri(V A,V B,V C,Colour CA,Colour CB,Colour CC)
        {
            FCanvasUVTri& T=Triangles.AddDefaulted_GetRef();
            T.V0_Pos=FVector2D(A*P.Scale); T.V1_Pos=FVector2D(B*P.Scale); T.V2_Pos=FVector2D(C*P.Scale);
            T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
            T.V0_Color=CA; T.V1_Color=CB; T.V2_Color=CC;
        }
        void Quad(V A,V B,V C,V D,Colour Top,Colour Bottom)
        {
            Tri(A,B,C,Top,Top,Bottom); Tri(C,D,A,Bottom,Bottom,Top);
        }
        void Trail(V A,V B,float Radius,Colour C)
        {
            const V Axis=(B-A).GetSafeNormal(), N(-Axis.Y*Radius,Axis.X*Radius);
            Tri(A,B+N,B-N,Fade(C,0.f),C,C);
        }
        void Glow(V Centre,float Radius,Colour C,int32 Edges=10)
        {
            V Last=Centre+V(Radius,0.f);
            for(int32 I=1;I<=Edges;++I)
            {
                const V End=Centre+Polar(6.2831853f*I/Edges)*Radius;
                Tri(Centre,Last,End,C,Fade(C,0.f),Fade(C,0.f));
                Last=End;
            }
        }
        void Star(V Centre,float Size,Colour C)
        {
            const V H(Size*.72f,0.f), D(0.f,Size);
            Quad(Centre-D,Centre+H*.25f,Centre+D,Centre-H*.25f,C,C);
            Quad(Centre-H,Centre+D*.19f,Centre+H,Centre-D*.19f,C,C);
        }
        void Flush()
        {
            if(Triangles.IsEmpty())return;
            FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1.,1.),Colour::White);
            FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,White.Texture);
            Item.BlendMode=SE_BLEND_Translucent;
            Item.TriangleList=MoveTemp(Triangles);
            P.Canvas->DrawItem(Item);
        }
    };

    inline void Fireworks(FArt& Art,float W,float T)
    {
        // Stagger the launches along the two sides of the sky. Each seed
        // defines a stable trajectory at every render rate and capture size.
        struct FShell { float At,Offset,Y,Radius; uint32 Hue; };
        static const FShell Shells[]={
            {.36f,-.211f,164,110,0xffbe49},{.64f,.203f,187,123,0x69edff},
            {1.03f,-.275f,273,73,0xff8a9f},{1.49f,.249f,112,81,0xffac70},
            {1.88f,-.197f,148,127,0x63f4e0},{2.14f,.201f,209,131,0xffba41},
            {2.68f,-.257f,238,95,0xffcf57},{3.14f,.222f,130,110,0xff8596},
            {3.52f,-.208f,187,113,0xffbf53},{3.92f,.254f,246,94,0x65e0ff},
            {4.26f,.182f,134,82,0xffd665},{4.43f,-.255f,141,91,0xff9857}
        };
        int32 Seed=341;
        for(const FShell& Shell:Shells)
        {
            Seed+=73;
            const float Age=T-Shell.At;
            if(Age<-.34f || Age>1.48f)continue;
            const V Centre(W*(.5f+Shell.Offset),Shell.Y);
            const Colour Hue=Tint(Shell.Hue);
            if(Age<0.f)
            {
                const V Launch(Shell.Offset*161.f,182.f);
                const V Head=Centre+Launch*(-Age/.34f);
                Art.Trail(Head+Launch*.46f,Head,3.f,Fade(Hue,.56f));
                Art.Trail(Head+Launch*.30f,Head,1.35f,Colour::White);
                Art.Glow(Head,9.f,Hue);
                Art.Star(Head,5.f,Colour::White);
                continue;
            }
            const float Flash=1.f-Rise(.01f,.24f,Age);
            if(Flash>0.f)
            {
                Art.Glow(Centre,39.f+Age*100.f,Fade(Hue,.7f*Flash));
                Art.Star(Centre,14.f*Flash,Fade(Colour::White,Flash));
            }
            FRandomStream Rand(Seed);
            for(int32 I=0; I<43; ++I)
            {
                const float Phi=I*2.399963f+Rand.FRand()*.12f;
                const float Size=(I%4==0?.47f:.8f)+.28f*Rand.FRand();
                const float Life=.88f+Rand.FRand()*.6f;
                const V Direction=Polar(Phi)*(Shell.Radius*Size);
                const float Gravity=42.f+Rand.FRand()*18.f;
                if(Age>=Life)continue;
                const auto At=[&](float S){
                    const float E=FMath::Max(0.f,S);
                    return Centre+Direction*(1.f-FMath::Exp(-3.2f*E))+V(E*E*6.f,Gravity*E*E);
                };
                const V Head=At(Age), Tail=At(Age-.205f), Middle=At(Age-.09f);
                const float Bright=(1.f-Rise(.42f*Life,Life,Age))*(.87f+.13f*FMath::Sin(31.f*Age+I));
                const Colour Dye=I%5==0?Tint(0xfff4cf):Hue;
                Art.Trail(Tail,Head,3.9f,Fade(Dye,.29f*Bright));
                Art.Trail(Tail,Head,1.52f,Fade(Dye,Bright));
                Art.Trail(Middle,Head,.84f,Fade(Colour::White,Bright));
                Art.Glow(Head,3.5f,Fade(Dye,Bright),6);
                if(I%4==0)Art.Star(Head,4.f,Fade(Colour::White,Bright));
                if(I%3==0 && Age>.21f)
                    Art.Glow(At(Age-.16f)+V(2.f,3.f),2.f,Fade(Colour::White,Bright),5);
            }
        }
        Art.Flush();
    }

    inline void Chest(FArt& Art,V At,float Age,float Alpha,bool Premium)
    {
        const auto& Painter=Art.P;
        const float Lift=Rise(.56f,1.04f,Age);
        const float Pop=FMath::Sin(3.14159f*Rise(.75f,1.33f,Age));
        const float Bounce=FMath::Sin(3.14159f*Rise(.12f,.54f,Age));
        At.Y-=Pop*4.f+Bounce*3.f;
        const Colour Outer=Tint(Premium?0xffb838:0x5cdfd6,Alpha);
        const Colour Light=Tint(Premium?0xffed9a:0xcafff8,Alpha);
        const Colour Edge=Tint(Premium?0x925019:0x115b76,Alpha);
        const Colour Slat=Tint(Premium?0xad4d20:0x1b5593,Alpha);
        const Colour Shine=Tint(Premium?0xf88934:0x3084b6,Alpha);
        const Colour Dark=Tint(0x121830,Alpha);
        const auto Box=[&](float X,float Y,float Width,float Height,Colour C,float R=0.f){
            Painter.Rect(At.X+X,At.Y+Y,Width,Height,C,R);
        };
        // Raised bevels, riveted bands and a moving lid seen from above.
        Box(-34.f,24.f,68.f,9.f,Tint(0x050b1c,Alpha*.55f),4.f);
        const float Lid=-16.f-21.f*Lift-4.f*Pop;
        Box(-34,Lid,68,20,Edge,7);
        Box(-34,Lid-1,68,18,Outer,7);
        Box(-31,Lid+2,62,13,Lift>.45f?Dark:Slat,5);
        Box(-27,Lid+3,54,2,Light,1);
        if(Lift<.5f)for(int32 S:{-1,1})Box(S*21.f-3.f,Lid,6,17,Outer,2);
        Box(-34,Lid+13,68,4,Outer,2);
        if(Lift>0.f)
        {
            const V Mouth=At+V(0.f,2.f);
            const Colour Beam=Fade(Light,Lift*(.66f+Pop*.33f));
            for(int32 I=-2;I<=2;++I)
            {
                const float Phase=Age*3.f+I*4.f, DX=I*17.f+4.f*FMath::Sin(Phase);
                const float DY=-42.f+7.f*FMath::Cos(Phase);
                Art.Tri(Mouth+V(I*6.f,0.f),Mouth+V(DX-9.f,DY),Mouth+V(DX+9.f,DY),
                    Beam,Fade(Beam,0.f),Fade(Beam,0.f));
            }
            Art.Glow(Mouth-V(0.f,8.f),38.f+Pop*9.f,Fade(Outer,Lift*.74f),20);
            Art.Glow(Mouth-V(0.f,11.f),23.f,Beam,16);
            Art.Star(Mouth-V(0.f,16.f+Pop*6.f),10.f+5.f*Pop,Fade(Colour::White,Alpha*Lift));
            for(int32 N=0;N<15;++N)
            {
                const float U=FMath::Frac(.54f*Age+.618f*N);
                const V Pos=Mouth+V(FMath::Sin(N*17.9f)*(24.f+21.f*U),-3.f-51.f*U);
                Art.Star(Pos,2.f+float(N%4),Fade(Light,Lift*FMath::Sin(U*3.14159f)));
            }
            Art.Flush();
        }
        Box(-33,1,66,29,Edge,5);
        Box(-33,-1,66,28,Outer,5);
        Box(-30,2,60,22,Slat,2);
        Box(-29,3,58,5,Shine,1);
        Box(-29,10,58,5,Shine,1);
        Box(-29,17,58,5,Shine,1);
        Box(-33,-1,66,3,Light,1);
        for(int32 S:{-1,1})
        {
            const float X=S*22.f;
            Box(X-4,1,8,25,Edge,1);
            Box(X-4,1,6,25,Outer,1);
            Box(X-4,2,1,22,Light);
            Box(X-2,5,2,2,Edge,1);
            Box(X-2,20,2,2,Edge,1);
        }
        Box(-9,-1,18,18,Edge,4);
        Box(-8,-2,16,16,Light,4);
        Box(-6,0,12,13,Outer,3);
        Box(-2.5f,2,5,5,Dark,2.5f);
        Box(-1,6,2,4,Dark,1);
    }

    inline void Banner(FArt& Art,float W,float Top,float Age,const FString& Receipt,bool Premium)
    {
        const auto& P=Art.P;
        const float Alpha=Rise(0.f,.23f,Age)*(1.f-Rise(5.16f,Duration,Age));
        const bool Earned=!Receipt.IsEmpty();
        FString First=Receipt, Rest;
        if(Earned && Receipt.Split(TEXT("·"),&First,&Rest))
        {
            First.TrimStartAndEndInline();
            Rest.TrimStartAndEndInline();
        }
        const bool Extended=!Rest.IsEmpty();
        const float Width=Extended ? 572.f : 382.f;
        const float Height=Extended ? 117.f : 102.f;
        const float X=(W-Width)*.5f, Y=Top-16.f*(1.f-Alpha);
        const Colour Accent=Tint(Premium?0xffd577:0x81efd8,Alpha);
        P.Rect(X,Y+5.f,Width,Height,Tint(0x040d20,.22f*Alpha),21.f);
        P.Rect(X,Y,Width,Height,Fade(Accent,.78f),21.f);
        P.Rect(X+1.f,Y+1.f,Width-2.f,Height-2.f,Tint(0x081c40,.98f*Alpha),20.f);
        P.Rect(X+111.f,Y+19.f,1.f,Height-38.f,Tint(0x38547f,Alpha),0.f);
        const V Icon(X+57.f,Y+Height*.5f+4.f);
        if(Earned)
            Chest(Art,Icon,Age,Alpha,Premium);
        else
        {
            // No receipt yet, or none was issued. Show completion only.
            P.Rect(Icon.X-23.f,Icon.Y-27.f,46,46,Accent,23);
            const V A=Icon+V(-12,-5), B=Icon+V(-3,4), C=Icon+V(13,-12);
            const Colour Mark=Tint(0x081c40,Alpha);
            Art.Quad(A+V(0,-3),A+V(-3,0),B+V(0,3),B+V(3,0),Mark,Mark);
            Art.Quad(B+V(0,3),B+V(-3,0),C+V(-3,0),C+V(0,3),Mark,Mark);
            Art.Flush();
        }
        const float Left=X+131.f, Span=Width-149.f;
        const Colour White=Fade(DrivMarine::White,Alpha);
        const float Reveal=Earned?Rise(.77f,1.12f,Age):0.f;
        const FString Heading=Premium?TEXT("RUTE FULLFØRT   ·   PREMIUMKISTE"):
            Earned?TEXT("RUTE FULLFØRT   ·   KISTE"):TEXT("RUTE FULLFØRT");
        const float HeadY=Extended?18.f:23.f;
        P.Caption(Left,Y+HeadY,Heading,Accent,14.f,Span,false,true);
        if(Reveal<1.f)P.Caption(Left,Y+HeadY+25.f,TEXT("Godt syklet!"),Fade(White,1.f-Reveal),26.f,Span,false,true);
        if(Reveal>0.f)
        {
            P.Caption(Left,Y+HeadY+23.f+8.f*(1.f-Reveal),First,Fade(White,Reveal),28.f,Span,false,true);
            if(Extended)P.Caption(Left,Y+78.f,Rest,Fade(White,Reveal),18.f,Span,false,true);
        }
    }

    inline void Draw(const DrivMarine::FPainter& P,const FDrivSession& Session,float W,float Top,double CaptureTime=-1.)
    {
        // The launcher starts a dedicated game process for each ride. Key the
        // counters to the full session path so a new ride begins from zero.
        static FPlayback Live;
        if(Session.IsOpen())
        {
            const float Age=Live.Update(Session,FPlatformTime::Seconds());
            if(Age<Duration)
            {
                FArt Art(P);
                Fireworks(Art,W,Age);
                Banner(Art,W,Top,Age,Live.Receipt,Live.Premium);
            }
            return;
        }
#if !UE_BUILD_SHIPPING
        static const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("DrivCelebrationPreview"));
        if(!Preview)return;
        static const double Origin=FPlatformTime::Seconds();
        double Time=CaptureTime>=0.?CaptureTime:FPlatformTime::Seconds()-Origin;
        FParse::Value(FCommandLine::Get(),TEXT("DrivCelebrationTime="),Time);
        if(!FMath::IsFinite(Time))return;
        const float Age=float(FMath::Fmod(FMath::Max(0.,Time),double(Duration)));
        FArt Art(P);
        Fireworks(Art,W,Age);
        Banner(Art,W,Top,Age,Age<.16f?FString():FString(TEXT("+3 pizzastykker")),true);
#endif
    }
}
