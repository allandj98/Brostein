// Compiled only for editor-based tests with -nullrhi and fixed manual watts.
// Exercise a real partial ride, cancel both exit paths and then confirm a switch.
{
    ResetRide(0.);
    Session.Progress.Start(0.);
    bPausedRide=false;
    for (int32 I=0;I<153;++I) MoveRide(1./60.);
    FDrivDock Test;
    const auto Move=[&](double Now,float X,bool Click=false,bool EscapeKey=false)
    {
        return Test.Update(Now,X,30.f,true,Click,EscapeKey,false);
    };
    Move(0.,-30.f);
    bool Good=Test.bShown && Session.MovingTime>2. && Session.MetresEarned>0.;
    Move(4.5,-30.f);
    Good=Good && !Test.bShown;
    Move(4.6,18.f);
    Good=Good && Test.bShown && Move(4.7,18.f,true)==EDock::Easier &&
        Move(4.8,145.f,true)==EDock::Harder && Move(5.,380.f,true)==EDock::None &&
        Test.Asking() && Move(5.1,380.f,true)==EDock::Cancel && !Test.Asking() &&
        Move(5.5,221.f,true)==EDock::None && Move(5.6,221.f,false,true)==EDock::Cancel &&
        !Test.Asking() && Move(5.7,370.f,true)==EDock::None && Move(5.8,48.f,true)==EDock::Finish &&
        Move(6.,242.f,true)==EDock::None && Test.Asking();
    Action=Move(6.3,66.f,true);
    if (!Good || Action!=EDock::Switch)
    {
        Session.Fail(TEXT("DRIV DOCK FAIL"));
        return;
    }
}
