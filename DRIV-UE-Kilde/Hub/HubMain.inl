void SDrivLobby::Paint(FInk& D)const{
    double T=FPlatformTime::Seconds();
    if(PendingRide || Watching){
        // Only the cinematic and its playback controls should intercept input.
        D.Zones.Reset();
        D.Fade(-D.X0,-D.Y0,1440+2*D.X0,175+D.Y0,Op(Ink,.84f),Op(Ink,0),false);
        D.Fade(-D.X0,558,1440+2*D.X0,252+D.Y0,Op(Ink,0),Op(Ink,.96f),false);
        D.Brand(58,53);
        D.Label(212,54,TEXT("VERKSTED"),15,Paper,1);
        const FString Where=Txt(Find(Items(Data,TEXT("routes")),Txt(Data,TEXT("route"))),TEXT("title"));
        D.Label(1380,54,Watching?Txt(Data,TEXT("avatar")):Where,20,Paper,1,720,2);
        if(FilmTime>=0.){
            const TCHAR* Shot[]={TEXT("Justerer setet"),TEXT("Strammer styret"),TEXT("Sjekker forhjulet"),
                TEXT("Renser kjedet"),TEXT("Pumper opp dekket"),TEXT("Sjekker dekktrykket")};
            const int32 Index=FMath::Clamp(int32(ClipTime/4.),0,5);
            D.Label(60,677,Watching?TEXT("I GARASJEN"):TEXT("GJØR KLAR TUREN"),15,Blue,1);
            D.Label(58,726,Shot[Index],36,Paper,2,710);
            if(!FullFilm)D.Button(927,683,226,56,TEXT("Se hele filmen"),TEXT("whole"),2,17);
            D.Button(1168,683,214,56,Watching?TEXT("Til garasjen"):TEXT("Hopp over"),TEXT("skip"),1,18);
            D.Box(60,768,1320,4,Op(Paper,.28f),2);
            D.Box(60,768,1320*FMath::Clamp(FilmTime/(FullFilm?FilmLength:4.),0.,1.),4,Blue,2);
        }else{
            D.Label(60,726,WaitingForImport?TEXT("Avslutter turen"):TEXT("Laster ruten"),36,Paper,2);
        }
        return;
    }
    bool Signing=Current==Page::Welcome;
    bool Open=Signing || Current==Page::Home || Current==Page::Garage;
    D.Fade(-D.X0,-D.Y0,D.X0+1440,810+2*D.Y0,Op(Ink,Open?.95f:.91f),Op(Ink,Open?.04f:.64f));
    D.Fade(-D.X0,425,1440+2*D.X0,385+D.Y0,Op(Ink,0),Op(Ink,.8f),false);
    D.Fade(-D.X0,-D.Y0,1440+2*D.X0,154+D.Y0,Op(Ink,.86f),Op(Ink,0),false);
    D.Brand(58,52);
    if(Signing){
        D.Label(209,53,TEXT("INNENDØRSSYKLING"),14,Paper,1);

        D.RawButton(1160,30,105,44,English()?TEXT("Norsk"):TEXT("English"),TEXT("language"),2,16);
        const bool Standalone=!Yes(Data,TEXT("ready"))||Yes(Data,TEXT("standalone"));
        const bool Ok=Yes(Data,TEXT("ready"))&&!Authorizing;
        D.Label(73,166,TEXT("VELKOMMEN TIL DRIV"),18,Blue,1);
        D.Label(70,226,TEXT("Klar for tur?"),65,Paper,2);
        if(Standalone){
            D.Label(74,305,English()?TEXT("Get a one-time code from My account."):TEXT("Hent en engangskode fra Min konto."),20,Paper);
            D.Button(74,337,290,49,English()?TEXT("Open My account"):TEXT("Åpne Min konto"),TEXT("website"),2,17);
            D.Button(374,337,162,49,English()?TEXT("Paste code"):TEXT("Lim inn kode"),TEXT("paste"),0,17);
            D.Box(74,401,462,65,Op(Panel,.94f),15);
            for(int j=0;j<4;++j){
                FString Group=Pin.Mid(j*4,4);
                while(Group.Len()<4)Group+=TEXT("–");
                D.RawLabel(132+115*j,434,Group,24,Pin.Len()>j*4?Paper:Muted,1,102,1);
                if(j)D.Seg(74+115*j,417,74+115*j,450,Line);
            }
            D.Hit(74,401,462,65,TEXT("pin"));
            D.Box(74,487,24,24,Keep?Blue:Line,6);
            if(Keep)D.TickMark(86,499,Ink);
            D.Label(112,499,TEXT("Husk meg på denne PC-en"),18,Paper,0);
            D.Hit(74,473,409,52,TEXT("keep"));
            D.Label(74,534,English()?TEXT("Leave this off on a shared PC."):TEXT("La valget stå av på en delt PC."),15,Muted);
            D.Button(74,565,462,60,Ok?TEXT("Logg inn"):Authorizing?(English()?TEXT("Connecting…"):TEXT("Kobler til…")):TEXT("Starter DRIV ."),Ok?TEXT("login"):TEXT(""),1,21);
            D.Button(74,640,462,55,English()?TEXT("Ride as guest"):TEXT("Sykle som gjest"),Ok?TEXT("guest"):TEXT(""),2,19);
            D.Label(74,722,English()?TEXT("Guest progress ends when you leave."):TEXT("Som gjest mister du fremdriften når du avslutter."),16,Muted);
        }else{
            D.Label(74,360,TEXT("Lokal utviklingsprofil"),22,Paper,1);
            D.Button(74,405,410,66,TEXT("Logg inn"),Ok?TEXT("login"):TEXT(""),1,22);
        }
        D.Label(1367,728,TEXT("NORGE    /    TRYVANN"),17,Paper,1,320,2);
    }else{
        D.Box(217,23,909,58,Op(Ink,.74f),18);
        const bool Solo=Yes(Data,TEXT("standalone"));
        const TCHAR* Tabs[]={TEXT("Sykle"),TEXT("Ruter"),TEXT("Fellesturer"),TEXT("Garasje"),TEXT("Dagbok"),TEXT("Karriere")};
        const TCHAR* Ids[]={TEXT("home"),TEXT("routes"),TEXT("community"),TEXT("garage"),TEXT("journal"),TEXT("career")};
        Page Pages[]={Page::Home,Page::Routes,Page::Groups,Page::Garage,Page::Journal,Page::Career};
        const float TabWidth=Solo?180.f:150.f;
        float X=222.f;
        for(int j=0;j<6;++j){
            if(Solo && Pages[j]==Page::Groups)continue;
            bool Sel=Current==Pages[j]||(j==0&&Current==Page::Sensor)||(j==4&&Current==Page::Stats);
            bool Over=D.Hit(X,25,TabWidth-1,54,Ids[j]);
            if(Sel||Over)D.Box(X,29,TabWidth-1,46,Sel?Op(Blue,.19f):Panel,13);
            D.Label(X+TabWidth*.5f,52,Tabs[j],18,Sel?Blue:Paper,1,TabWidth-9,1);
            X+=TabWidth;
        }
        D.Hit(40,20,148,60,TEXT("home"));
        D.RawButton(1157,30,119,44,Yes(Data,TEXT("guest"))&&English()?FString(TEXT("Guest")):Txt(Data,TEXT("name"),TEXT("Profil")),TEXT("account"),Current==Page::Account?1:0,17);
        switch(Current){
            case Page::Home: PaintHome(D);break;
            case Page::Sensor: PaintDevices(D);break;
            case Page::Routes: PaintRoutes(D);break;
            case Page::Groups: PaintGroups(D);break;
            case Page::Garage: PaintKit(D);break;
            case Page::Journal: PaintHistory(D);break;
            case Page::Stats: PaintStats(D);break;
            case Page::Career: PaintCareer(D);break;
            case Page::Account: PaintAccount(D);break;
            default: break;
        }
    }
    D.Button(1287,30,54,44,TEXT("F11"),TEXT("size"),0,15);
    D.Button(1352,30,44,44,TEXT("×"),TEXT("quit"),0,27);
    if(!Modal.IsEmpty()){
        D.Zones.Reset();
        D.Box(-D.X0,-D.Y0,1440+2*D.X0,810+2*D.Y0,Op(Ink,.78f));
        D.Block(411,277,618,256);
        bool Quit=Modal==TEXT("exit");
        if(Modal==TEXT("cancelask")){
            Obj O=Find(Items(Data,TEXT("groups")),Product);
            D.Label(446,326,TEXT("Avlyse fellesturen?"),28,Paper,1);
            D.RawLabel(446,389,Txt(O,TEXT("title")),19,Muted,0,542);
            D.Button(446,447,260,55,TEXT("Tilbake"),TEXT("back"));
            D.Button(734,447,260,55,TEXT("Avlys tur"),TEXT("confirm"),1);
        }else if(Field==TEXT("note") && !Quit){
            D.Block(386,219,668,370);
            D.Label(421,267,TEXT("Notat til turen"),26,Paper,1);
            D.Box(421,304,596,52,Panel,12);D.RawLabel(439,330,Entry.Right(58)+TEXT("|"),17,Paper,0,559);
            D.Label(421,395,TEXT("Opplevd anstrengelse   ·   0 betyr ingen vurdering"),17,Muted);
            for(int j=0;j<=10;++j)D.Button(421+55*j,423,46,42,I(j),TEXT("rpe:")+I(j),Rpe==j?1:0,16);
            D.Button(421,502,283,52,TEXT("Avbryt"),TEXT("back"));
            D.Button(731,502,286,52,TEXT("Lagre"),TEXT("accept"),1);
        }else{
            FString Prompt=Field==TEXT("title")?TEXT("Navn på fellesturen"):Field==TEXT("kg")?TEXT("Vekt i kg"):Field==TEXT("height")?TEXT("Høyde i cm"):Field==TEXT("note")?TEXT("Notat til turen"):TEXT("Ny verdi");
            D.Label(446,326,Quit?TEXT("Avslutte DRIV?"):Prompt,29,Paper,1);
            if(!Quit){D.Box(446,363,548,54,Panel,12);D.RawLabel(463,390,Entry+TEXT("|"),20,Paper,0,510);}
            else D.Label(446,389,Yes(Data,TEXT("guest"))?(English()?TEXT("Guest progress will be lost."):TEXT("Fremdriften for gjesten blir slettet.")):TEXT("Profilen din lagres automatisk."),18,Muted);
            D.Button(446,447,260,55,TEXT("Avbryt"),TEXT("back"));
            D.Button(734,447,260,55,Quit?TEXT("Avslutt"):TEXT("Lagre"),Quit?TEXT("exit"):TEXT("accept"),1);
        }
    }
    if(T<ToastUntil && !Toast.IsEmpty()){
        D.Box(234,749,972,50,Ink,14);
        D.Label(720,774,Toast,17,Bad?Pink:Mint,1,933,1);
    }
}
void SDrivLobby::PaintHome(FInk& D)const{
    D.Label(73,192,TEXT("NY TUR"),17,Blue,1);
    D.RawLabel(70,250,Yes(Data,TEXT("guest"))?(English()?FString(TEXT("Guest ride")):FString(TEXT("Gjestetur"))):FString(English()?TEXT("Hi, "):TEXT("Hei, "))+Txt(Data,TEXT("name"))+TEXT("!"),63,Paper,2,616);
    D.Label(74,316,TEXT("Hvordan vil du sykle?"),24,Paper);
    auto Tile=[&](float Y,bool BLE){
        bool Active=BLE?Mode==0:Mode==1;
        bool Hover=D.Hit(72,Y,500,102,BLE?TEXT("bluetooth"):TEXT("watts"));
        D.Box(72,Y,500,102,Active||Hover?Blue:Line,18);
        D.Box(73,Y+1,498,100,Active||Hover?Panel:Card,17);
        if(BLE)D.Path({{104,Y+39},{130,Y+65},{117,Y+76},{117,Y+26},{130,Y+38},{104,Y+64}},Blue,3);
        else D.Path({{130,Y+30},{103,Y+55},{117,Y+55},{110,Y+74},{135,Y+46},{120,Y+46},{130,Y+30}},Blue,2.8f);
        D.Label(161,Y+35,BLE?TEXT("Bluetooth"):TEXT("Manuelt"),23,Paper,1);
        D.Label(161,Y+69,BLE?TEXT("Rulle, pulsbelte og girknapper"):TEXT("Test med fast watt uten rulle"),17,Muted);
        D.Arrow(540,Y+51,Blue);
    };
    Tile(361,true);Tile(477,false);
    if(Mode){
        D.Button(72,605,70,61,TEXT("−10"),TEXT("change:-10"));
        D.Button(150,605,132,61,Watt+TEXT(" W"),TEXT("watts"),2,22);
        D.Button(290,605,70,61,TEXT("+10"),TEXT("change:10"));
        D.Button(371,605,201,61,TEXT("Velg rute"),TEXT("manual"),1,19);
        D.Label(74,703,TEXT("Skriv inn 0–1800 watt eller bruk knappene."),16,Muted);
    }else{
        D.Button(72,605,500,61,Yes(Data,TEXT("live"))?TEXT("Velg rute"):TEXT("Koble til rulle"),Yes(Data,TEXT("live"))?TEXT("routes"):TEXT("bluetooth"),1,20);
    }
    if(CanRide(Data) && (Mode?(Txt(Data,TEXT("mode"))==TEXT("manual") && Watt==I(int(Num(Data,TEXT("watts"))))):(Yes(Data,TEXT("live")) && Txt(Data,TEXT("mode"))==TEXT("bluetooth")))){
        auto RouteObj=Find(Items(Data,TEXT("routes")),Route);
    const TCHAR* Surface=Route==TEXT("sorkedalen")?TEXT("Asfalt"):Route==TEXT("kopparen")?TEXT("Asfalt + grus"):Route==TEXT("ghettodromen")?TEXT("Trebane"):Gravel?TEXT("Grus"):TEXT("Asfalt");
        D.Button(981,606,390,44,Txt(Data,TEXT("equipmentName"))+TEXT(" · ")+Surface,TEXT("bikes"),0,17);
        D.Button(981,663,390,64,TEXT("Start   ·   ")+Txt(RouteObj,TEXT("title"),Route),TEXT("start"),1,20);
    }
}
