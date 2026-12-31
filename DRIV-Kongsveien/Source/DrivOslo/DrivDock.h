#pragma once

// One instance per riding pawn. All dimensions are in the same units as the HUD.
// Confirm is on the opposite end of the bar from Finish so a double-click is safe.
struct FDrivDock
{
    enum class EAction { None, Easier, Harder, Switch, Finish, Cancel, Confirm };
    static constexpr float Width=480.f, Height=66.f;
    // When paused, join the controls to the top edge of the shortcut panel.
    // The same bounds drive painting, pointer hover and the click on press.
    static constexpr float PauseWidth=680.f, PauseOffset=253.f;
    static constexpr float Left(float W,bool Paused=false)
    {
        if (Paused) return (W-PauseWidth)*.5f;
        return W*.5f-Width*.5f<460.f ? 460.f : W*.5f-Width*.5f;
    }
    static constexpr float Top(float H,bool Paused=false) { return Paused ? H-PauseOffset-80.f : H-27.f-Height; }
    struct FKeyArea
    {
        float X,Y,W,H;
        bool Contains(float U,float V) const { return U>=X && U<X+W && V>=Y && V<Y+H; }
        float MidX() const { return X+.5f*W; }
        float MidY() const { return Y+.5f*H; }
    };
    struct FRow
    {
        float W,H;
        FKeyArea Minus,Plus,Change,Save,Accept,Back;
    };
    static constexpr FRow Layout(bool Paused)
    {
        if (Paused) return {PauseWidth,80,
            {22,13,54,54},{153,13,54,54},{227,13,154,54},{395,13,PauseWidth-417,54},
            {22,13,223,54},{PauseWidth-178,13,156,54}};
        return {Width,Height,
            {8,8,50,50},{137,8,50,50},{198,8,109,50},{313,8,159,50},
            {8,8,180,50},{355,8,117,50}};
    }

    EAction Pending=EAction::None, Hover=EAction::None;
    bool bExiting=false, bPointer=false, bShown=false, bFailed=false;
    float LastX=0.f, LastY=0.f;
    double LastMove=-100., AskedAt=-100.;
    bool Asking() const { return Pending!=EAction::None; }

    EAction Hit(float X,float Y,const FRow& Row) const
    {
        if (Asking())
        {
            if (Row.Accept.Contains(X,Y)) return EAction::Confirm;
            if (Row.Back.Contains(X,Y)) return EAction::Cancel;
        }
        else
        {
            if (Row.Minus.Contains(X,Y)) return EAction::Easier;
            if (Row.Plus.Contains(X,Y)) return EAction::Harder;
            if (Row.Change.Contains(X,Y)) return EAction::Switch;
            if (Row.Save.Contains(X,Y)) return EAction::Finish;
        }
        return EAction::None;
    }

    EAction Update(double Now,float X,float Y,bool Valid,bool Click,bool Escape,bool Paused,bool Stopped=false)
    {
        const bool Moved=Valid && (!bPointer || X!=LastX || Y!=LastY);
        LastX=X; LastY=Y; bPointer=Valid;
        if (Moved || (Valid && Click)) LastMove=Now;
        // Cancel a confirmation before treating Escape as the old paused exit.
        if (Escape && Asking())
        {
            Pending=Hover=EAction::None;
            LastMove=Now;
            return EAction::Cancel;
        }
        if (Now-AskedAt>12.) Pending=EAction::None;
        const bool WasShown=bShown;
        const FRow Row=Layout(Paused);
        const bool Inside=Valid && X>=0 && X<Row.W && Y>=0 && Y<Row.H;
        bShown=Paused || Stopped || Asking() || bFailed || Now-LastMove<(Inside ? 8. : 4.);
        Hover=Inside && bShown ? Hit(X,Y,Row) : EAction::None;
        if (!Click || !WasShown || !bShown || bExiting) return EAction::None;
        if (Hover==EAction::Confirm)
        {
            const EAction Result=Pending;
            Pending=Hover=EAction::None;
            return Result;
        }
        if (Hover==EAction::Cancel || (Asking() && !Inside))
        {
            Pending=Hover=EAction::None;
            return EAction::Cancel;
        }
        if (Hover==EAction::Switch || Hover==EAction::Finish)
        {
            Pending=Hover;
            Hover=EAction::None;
            AskedAt=Now;
            bFailed=false;
            return EAction::None;
        }
        return Hover;
    }
};
