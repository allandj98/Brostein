// HUD units match FDrivDock's mouse coordinates. The header row is above
// the controls and the keyboard legend begins below their touch targets.
{
    const float Left=FDrivDock::Left(W,true), Top=H-FDrivDock::PauseOffset;
    const float Wide=FDrivDock::PauseWidth, Head=Top-134.f;
    const bool Started=Bike->Seconds>0.;
    const bool Lost=Bike->bDropped;
    const bool NeedsWatt=Bike->bSensorOnly && !Bike->bLive;
    const bool Complete=Bike->Session.bCompleted;
    const bool Manual=!Bike->bSensorOnly && DrivManualWatts()>=0;
    const bool CanStart=!Lost && !WaitingForGroup && !NeedsWatt && !Finished;
    const float Bottom=Top+121.f;
    Box(Left,Head+4,Wide,Bottom-Head,DrivMarine::Tint(0x020b1f,.24f),23.f);
    Box(Left,Head,Wide,Bottom-Head,DrivMarine::Card,23.f);
    const float IconY=Head+16;
    Box(Left+22,IconY,30,30,DrivMarine::Face,10.f);
    const FLinearColor Status=(Lost || LinkPending)?Rose:Gold;
    if (Started && !Finished)
    {
        Box(Left+31,IconY+8,4,14,Status,1.5f);
        Box(Left+39,IconY+8,4,14,Status,1.5f);
    }
    else
        for(int32 I=0;I<6;++I) Box(Left+33+I*1.7f,IconY+8+I,1.8f,14-2*I,Status);
    const TCHAR* Title=Bike->Journal.Coffee?TEXT("Kaffestopp ved mål"):LinkPending ? TEXT("Venter på fellesturen") :
        WaitingForGroup && !NeedsWatt ? TEXT("Turen starter automatisk") :
        Lost ? TEXT("Mistet kontakten med rulla") : NeedsWatt ? TEXT("Venter på watt fra rulla") :
        Finished ? (Complete?TEXT("Rute fullført"):TEXT("I mål uten rutemerke")) :
        Started ? TEXT("Turen er på pause") : TEXT("Klar til å sykle");
    Label(Left+64,Head+17,Title,Ice,25.f,355.f,false,true);
    const double Metres=Bike->Session.MetresEarned;
    const FString Length=Metres>=1000.?FString::Printf(TEXT("%.2f km"),Metres*.001).Replace(TEXT("."),TEXT(",")):
        FString::Printf(TEXT("%.0f m"),Metres);
    const FString Duration=Time>=3600?FString::Printf(TEXT("%d:%02d:%02d"),Time/3600,Time/60%60,Time%60):
        FString::Printf(TEXT("%02d:%02d"),Time/60,Time%60);
    if(Started)
    {
        Label(Left+Wide-226,Head+21,Length,Gold,18.f,97.f,true,true);
        Box(Left+Wide-122,Head+22,1,17,DrivMarine::Stroke);
        Label(Left+Wide-115,Head+21,Duration,Ice,18.f,94.f,true,true);
    }
    else Label(Left+Wide-202,Head+21,Manual?TEXT("Manuell tur"):Bike->Session.TrainerLabel(),Gold,16.f,180.f,true,true);
    Box(Left+22,Top+2,Wide-44,1,DrivMarine::Stroke);
    const auto Hint=[&](float X,float Y,float KeyW,const TCHAR* Key,const FString& Caption,float Span)
    {
        Box(Left+X,Top+Y,KeyW,24,DrivMarine::Face,6.f);
        Label(Left+X+2,Top+Y+4,Key,Ice,15.f,KeyW-4,true,true);
        Label(Left+X+KeyW+8,Top+Y+3,Caption,Ash,16.f,Span-KeyW-10);
    };
    if ((Lost || NeedsWatt) && Bike->bSensorOnly)
        Hint(22,15,39,TEXT("F6"),TEXT("Koble til rulla"),195);
    else if (CanStart)
        Hint(22,15,94,TEXT("Mellomrom"),Started?TEXT("Fortsett"):TEXT("Start tur"),195);
    else if (Finished) Label(Left+22,Top+18,TEXT("Slutt på ruta"),Green,16.f,178.f,false,true);
    else Label(Left+22,Top+18,WaitingForGroup ? TEXT("Felles start") : TEXT("Sjekk Bluetooth"),Status,16.f,178.f,false,true);
    Hint(225,15,28,TEXT("C"),TEXT("Kamera"),133);
    Hint(366,15,28,TEXT("M"),TEXT("Lyd"),130);
    Hint(503,15,42,TEXT("Esc"),TEXT("Avslutt"),Wide-521);
    if(Bike->bSensorOnly && !NeedsWatt && !Lost) Hint(22,49,39,TEXT("F6"),TEXT("Koble til igjen"),194);
    else if(InGroup) Hint(22,49,28,TEXT("P"),TEXT("Stopp ved veien"),194);
    else Hint(22,49,28,TEXT("R"),TEXT("Start på nytt"),194);
    Hint(225,49,28,TEXT("V"),TEXT("Visning"),133);
#if __has_include("DrivHub.h")
    Hint(366,49,32,TEXT("F7"),TEXT("Ghost"),133);
#else
    Hint(366,49,28,TEXT("H"),Bike->bHideHUD?TEXT("Vis tall"):TEXT("Skjul tall"),133);
#endif
    if(U2Trainer::Get().Erg) Hint(503,49,52,TEXT("↑ ↓"),FString::Printf(TEXT("±%d W"),U2Trainer::Get().Step),Wide-520);
    else if(Manual) Hint(503,49,52,TEXT("↑ ↓"),TEXT("±10 W"),Wide-520);
    else if(Bike->Session.ControlsGrade()) Hint(503,49,52,TEXT("↑ ↓"),TEXT("Gir"),Wide-520);
    else Label(Left+503,Top+52,TEXT("Kun målinger"),Ash,16.f,Wide-520);
    Box(Left+22,Top+84,Wide-44,1,DrivMarine::Stroke);
    const FString Weight=FString::Printf(TEXT("%.1f kg"),Bike->Mass).Replace(TEXT("."),TEXT(","));
    FString Details;
    if(InGroup) Details=TEXT("Pausen gjelder bare din rytter. De andre fortsetter å sykle.");
    else if(OnTest) Details=TEXT("FTP Hill  ·  Fullfør testen uten pause for å få et FTP-estimat.");
    else if(Bike->bTrack) Details=TEXT("Ghettodromen    ·    Valle Hovin    ·    250 m per runde    ·    Fri sykling");
    else if(Bike->Tour.Active) Details=Bike->bReturning && Bike->Metres<=Bike->Tour.Stop() ?
        TEXT("Tilbake ved Olaf Bulls vei. Avslutt og lagre turen.") : Bike->Tour.Special ?
        TEXT("Oslo spesial    ·    Mål på toppen av Olaf Bulls vei") :
        TEXT("Oslo 3 kings    ·    Mål på Grefsenkollen og valgfri retur via Ring 3");
    else if(Bike->bEnebakk) Details=Bike->Metres>=Bike->RouteLength() ?
        TEXT("I mål på Skullerud. Avslutt og lagre turen.") :
        Manual ? TEXT("1–6   Delmål       J   10 km igjen       T   Siste 300 m       B   Fototur") :
        TEXT("Enebakk Rundt    ·    Mål på Skullerud");
    else if(Bike->bRing3) Details=Bike->Metres>=Bike->RouteLength() ?
        TEXT("Fremme ved Teknisk museum. Avslutt og lagre turen.") :
        Manual ? TEXT("1–6   Delmål       J   Smestadtunnelen       T   Siste 300 m       B   Fototur") :
        TEXT("Gressbanen til Teknisk museum    ·    Ring 3 er en spilltrasé");
    else if(Bike->bDawn) Details=Manual?TEXT("1–6   Delmål       J   Svartskog       T   Siste 300 m       B   Fototur"):
        TEXT("Oslo Dawn Patrol    ·    Ny runde ved Dildonissen");
    else if(Bike->bMaridalen) Details=Manual?TEXT("1–6   Delmål       J   Skar       T   Siste 300 m       B   Fototur"):
        TEXT("Maridalen    ·    Ny runde ved Teknisk museum");
    else if(Bike->bValley) Details=Bike->bReturning && Bike->Metres<=Bike->Valley.Return ?
        TEXT("Tilbake ved Olaf Bulls vei. Avslutt og lagre turen.") :
        Manual ? TEXT("1–6   Delmål       J   Gressbanen       T   Siste 300 m       B   Fototur") :
        TEXT("Mål på Tryvann    ·    Retur til Olaf Bulls vei");
    else if(Bike->bKopparen) Details=Manual ? TEXT("1–6   Hopp i løypa       J   20 m før grus       T   Siste 300 m")
        : TEXT("Kopparen    ·    Fra Fosenhallen via Botngård    ·    Grus fra 4,67 km");
    else if(Bike->bLyse) Details=Manual ? TEXT("1–6   Hopp i løypa       J   Halvveis       T   Siste 300 m       B   Fototur")
        : TEXT("S   Endre tråkk       V   Bytt datafelt");
    else if(Manual) Details=TEXT("1–6   Hopp i løypa       J   Bakke       T   Siste 300 m       B   Fototur");
    else Details=FString::Printf(TEXT("← →   Vekt %s       S   Tråkk %s       P   Stopp ved veien"),
        *Weight,*Pedalling);
    if(Gasbu && !Finished)Details=TEXT("E    Ta ett drag til før rundkjøringa     ·     F7    Velg Ghost Rider");
    else if(Bike->Journal.Coffee)Details=TEXT("Y   Se høydepunktene      ·      Fortsett eller lagre turen");
    else if(Bike->bFree)Details=TEXT("← →   Velg vei     Tab   Kart     Y   Se høydepunktene");
    Label(Left+22,Top+93,Details,Ash,15.f,Wide-44,true);
}

