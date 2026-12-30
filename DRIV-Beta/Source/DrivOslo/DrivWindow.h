#pragma once

#include "DrivGameMode.h"
#include "U2Trainer.h"
#include "DrivMarine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "HAL/PlatformTime.h"

// These are Canvas controls. Use the same viewport pixels for drawing and hit
// testing, including when Windows changes DPI as the game moves between screens.
namespace DrivWindow
{
    inline void FreeCursor(APlayerController* PC)
    {
        if (!PC || !PC->IsLocalController() || !IsRunningGame()) return;
        PC->SetShowMouseCursor(true);
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Mode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(Mode);
    }

    enum class EButton { None, Ride, Display };

    inline float ScaleFor(float Width, float Height)
    {
        return FMath::Max(.25f,FMath::Min(Width/1460.f,Height/821.25f));
    }

    #include "DrivDockUI.inl"

    inline bool Visible(const ADrivPawn& P)
    {
        return P.bDataReady && !P.bShowcase && !P.IsPhotoTour() &&
            (P.bPausedRide || (!P.bHideHUD && (!InRide(P) || P.Dock.bShown
#if __has_include("DrivHub.h")
                || P.Session.PendingRate!=0 || P.Session.PlaybackRate>1
#endif
            )));
    }

    inline bool AtEnd(const ADrivPawn& P)
    {
        return ((P.bHamar || P.bRing3 || P.bEnebakk) && P.Metres>=P.RouteLength()) ||
            (P.bReturning && ((P.Tour.Active && P.Metres<=P.Tour.Stop()) ||
            (P.bValley && P.Metres<=P.Valley.Return)));
    }

    inline bool CanRide(const ADrivPawn& P)
    {
        return !AtEnd(P) && !P.GroupRide.Waiting() && !P.bDropped && (!P.bSensorOnly || P.bLive);
    }

    // Fixed to the right edge, below both the gradient and split panels.
    static constexpr float Top=592.f, Height=44.f, RideWidth=119.f, DisplayLeft=124.f, Width=304.f;
    inline EButton Hit(float X, float Y)
    {
        if (Y<0.f || Y>=Height || X<0.f || X>=Width) return EButton::None;
        if (X<RideWidth) return EButton::Ride;
        return X>=DisplayLeft ? EButton::Display : EButton::None;
    }

    inline EButton Hover(APlayerController* PC)
    {
        float X,Y;
        if (!PC || !PC->GetMousePosition(X,Y)) return EButton::None;
        int32 W,H;
        PC->GetViewportSize(W,H);
        if (W<=0 || H<=0) return EButton::None;
        const float Scale=ScaleFor(float(W),float(H));
        return Hit((X-float(W))/Scale+332.f,Y/Scale-Top);
    }

    // Run once on the input edge, never during Canvas drawing or on key repeat.
    // UE handles F11 and Alt+Enter through this same current-monitor command.
    inline bool Click(APlayerController* PC,const ADrivPawn& P)
    {
        if (!Visible(P) || !PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) return false;
        const EButton Button=Hover(PC);
        if (Button==EButton::Display)
        {
            if (UGameViewportClient* View=PC->GetWorld()->GetGameViewport())
                View->HandleToggleFullscreenCommand();
        }
        return Button==EButton::Ride && CanRide(P);
    }

    template<class TBox, class TLabel>
    void Draw(APlayerController* PC,const ADrivPawn& P,float W,const TBox& Box,const TLabel& Label)
    {
        if (!PC || !Visible(P)) return;
        const UGameViewportClient* View=PC->GetWorld()->GetGameViewport();
        const bool Full=View && View->IsFullScreenViewport();
        const bool Ready=CanRide(P);
        const EButton Over=Hover(PC);
        const float X=W-332.f, A=X+DisplayLeft;
        const auto& Panel=DrivMarine::Ink;
        const auto& Lit=DrivMarine::Hot;
        const auto& White=DrivMarine::White;
        const auto& Dim=DrivMarine::Secondary;
        const auto& Sky=DrivMarine::Accent;
        const FLinearColor Accent=Over==EButton::Display ? Sky : White;
        Box(X,Top,RideWidth,Height,Ready && Over==EButton::Ride ? Lit : Panel);
        Box(A,Top,Width-DisplayLeft,Height,Over==EButton::Display ? Lit : Panel);
        const FLinearColor Mark=Ready ? Sky : Dim;
        if(AtEnd(P)) {
            Box(X+15,Top+13,2,18,Sky);
            Box(X+17,Top+13,12,9,Sky);
        }
        else if (P.bPausedRide)
        {
            for (int32 I=0;I<6;++I) Box(X+16+2*I,Top+15+I,2,14-2*I,Mark);
        }
        else
        {
            Box(X+16,Top+15,4,14,Mark);
            Box(X+24,Top+15,4,14,Mark);
        }
        Label(X+40,Top+13,AtEnd(P)?TEXT("I mål"):!Ready ? TEXT("Venter") : !P.bPausedRide ? TEXT("Pause") :
            P.Seconds>0. ? TEXT("Fortsett") : TEXT("Start"),Ready ? White : Dim,17.f,73.f,false,true);
        for (int32 I=0;I<4;++I)
        {
            const float DX=(I&1) ? 1.f : -1.f, DY=(I&2) ? 1.f : -1.f;
            const float U=A+24.f+DX*(Full ? 3.f : 9.f), V=Top+22.f+DY*(Full ? 2.f : 7.f);
            Box(U-1.f+(Full ? DX : -DX)*2.f,V-1.f,6,2,Accent);
            Box(U-1.f,V-1.f+(Full ? DY : -DY)*2.f,2,6,Accent);
        }
        Label(A+44,Top+13,Full ? TEXT("Vindu") : TEXT("Fullskjerm"),Accent,17.f,90.f,false,true);
        Label(A+139,Top+15,TEXT("F11"),Dim,13.f);
    }
}

