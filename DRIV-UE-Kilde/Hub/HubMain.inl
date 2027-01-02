void SDrivLobby::Paint(FInk& D)const{
    double T=FPlatformTime::Seconds();
    if(ExportTime>=0. && !QA.IsEmpty())return;
    if(PendingRide || Watching){
        // Only the cinematic and its playback controls should intercept input.
        D.Zones.Reset();
        D.Fade(-D.X0,-D.Y0,1440+2*D.X0,175+D.Y0,Op(Ink,.84f),Op(Ink,0),false);
        D.Fade(-D.X0,558,1440+2*D.X0,252+D.Y0,Op(Ink,0),Op(Ink,.96f),false);
        D.Brand(39,53,181.f);
        D.RawLabel(242,54,English()?TEXT("WORKSHOP"):TEXT("VERKSTED"),15,Paper,1);
        const FString Where=Txt(Find(Items(Data,TEXT("routes")),Txt(Data,TEXT("route"))),TEXT("title"));
        D.Label(1380,54,Watching?Txt(Data,TEXT("avatar")):Where,20,Paper,1,720,2);
        if(FilmTime>=0.){
            const TCHAR* Shot[]={TEXT("Justerer setet"),TEXT("Strammer styret"),TEXT("Tar på sykkelskoene"),
                TEXT("Renser kjedet"),TEXT("Pumper opp dekket"),TEXT("Sjekker dekktrykket")};
            const int32 Index=FMath::Clamp(int32(ClipTime/4.),0,5);
            D.Label(60,677,Watching?TEXT("I GARASJEN"):TEXT("GJØR KLAR TUREN"),15,Blue,1);
            D.Label(58,726,Shot[Index],36,Paper,2,710);
            if(!FullFilm)D.Button(927,683,226,56,TEXT("Se hele filmen"),TEXT("whole"),2,17);
            D.Button(1168,683,214,56,Watching?TEXT("Til garasjen"):TEXT("Hopp over"),TEXT("skip"),1,18);
            D.Box(60,768,1320,4,Op(Paper,.28f),2);
            if(FullFilm)D.Box(60,768,1320*FMath::Clamp(FilmTime/FilmLength,0.,1.),4,Blue,2);
            else{
                // The loading sequence ends on readiness, not at the end of a fixed timer.
                const float Slide=float(.5-.5*FMath::Cos(FilmTime*2.5));
                D.Box(60+1120*Slide,768,200,4,Blue,2);
            }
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
    D.Brand(39,52,Signing?191.f:158.f);
    if(Signing){
        D.Label(250,53,English()?TEXT("CLOSED BETA    /    0.5.2"):TEXT("LUKKET BETA    /    0.5.2"),14,Paper,1);

        D.RawButton(1160,30,105,44,English()?TEXT("Norsk"):TEXT("English"),TEXT("language"),2,16);
        const bool Standalone=!Yes(Data,TEXT("ready"))||Yes(Data,TEXT("standalone"));
        const bool Ok=Yes(Data,TEXT("ready"))&&!Authorizing;
        D.Box(74,162,8,8,Mint,4);
        D.Label(93,166,TEXT("VELKOMMEN TIL BROSTEIN"),18,Blue,1);
        D.Label(70,226,English()?TEXT("READY TO RIDE?"):TEXT("KLAR FOR TUR?"),61,Paper,2);
        if(Standalone){
            const bool PasswordLogin=HasLocal()&&!UseCode;
            if(PasswordLogin){
                auto LoginBox=[&](float Y,const TCHAR* Id,const TCHAR* Caption,const FString& Text){
                    const bool Focus=Field==Id && Ok;
                    D.Label(75,Y,Caption,16,Focus?Blue:Muted,1);
                    if(Ok)D.Hit(74,Y+16,462,53,Id);
                    D.Box(74,Y+16,462,53,Focus?Blue:Line,13);
                    D.Box(76,Y+18,458,49,Panel,11);
                    if(Focus && ResetText && !Text.IsEmpty())D.Box(85,Y+24,440,37,Op(Blue,.25f),8);
                    D.RawLabel(92,Y+42,Text.Right(32)+(Focus?TEXT("|"):TEXT("")),20,Paper,0,425);
                };
                LoginBox(300,TEXT("username"),English()?TEXT("Username"):TEXT("Brukernavn"),LocalUser);
                LoginBox(392,TEXT("password"),English()?TEXT("Password"):TEXT("Passord"),
                    FString::ChrN(FMath::Min(SecretLength,32),TCHAR(0x2022)));
            }else{
                D.Label(74,305,English()?TEXT("Create an account or get a sign-in code."):TEXT("Opprett konto eller hent en engangskode."),20,Paper);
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
            }
            D.Box(74,487,24,24,Keep?Blue:Line,6);
            if(Keep)D.TickMark(86,499,Ink);
            D.RawLabel(112,499,English()?TEXT("Remember me on this PC"):TEXT("Husk meg på denne PC-en"),18,Paper,0);
            D.Hit(74,473,409,52,TEXT("keep"));
            D.Label(74,534,English()?TEXT("Leave this off on a shared PC."):TEXT("La valget stå av på en delt PC."),15,Muted);
            D.Button(74,565,462,60,Ok?TEXT("Logg inn"):Authorizing?(English()?TEXT("Connecting…"):TEXT("Kobler til…")):TEXT("Starter Brostein ."),Ok?(PasswordLogin?TEXT("localLogin"):TEXT("login")):TEXT(""),1,21);
            if(HasLocal()){
                const TCHAR* Other=UseCode?(English()?TEXT("Use password"):TEXT("Bruk passord")):
                    (English()?TEXT("Use one-time code"):TEXT("Bruk engangskode"));
                D.Button(74,640,226,55,Other,Ok?TEXT("switchLogin"):TEXT(""),2,17);
                D.Button(310,640,226,55,English()?TEXT("Ride as guest"):TEXT("Sykle som gjest"),Ok?TEXT("guest"):TEXT(""),2,17);
            }else D.Button(74,640,462,55,English()?TEXT("Ride as guest"):TEXT("Sykle som gjest"),Ok?TEXT("guest"):TEXT(""),2,19);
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
        if(Solo){Tabs[2]=TEXT("Trening");Ids[2]=TEXT("training");Pages[2]=Page::Training;}
        const float TabWidth=150.f;
        float X=222.f;
        for(int j=0;j<6;++j){
            if(Solo && Pages[j]==Page::Groups)continue;
            bool Sel=Current==Pages[j]||(j==0&&Current==Page::Sensor)||(j==4&&Current==Page::Stats);
            bool Over=D.Hit(X,25,TabWidth-1,54,Ids[j]);
            if(Over)D.Box(X,29,TabWidth-1,46,Panel,13);
            if(Sel)D.Box(X+.5f*TabWidth-26,72,52,3,Mint,1.5f);
            D.Label(X+TabWidth*.5f,52,Tabs[j],18,Sel?Paper:Muted,1,TabWidth-9,1);
            X+=TabWidth;
        }
        D.Hit(34,20,167,60,TEXT("home"));
        D.RawButton(1157,30,119,44,Yes(Data,TEXT("guest"))&&English()?FString(TEXT("Guest")):Txt(Data,TEXT("name"),TEXT("Profil")),TEXT("account"),Current==Page::Account?1:0,17);
        switch(Current){
            case Page::Home: PaintHome(D);break;
            case Page::Sensor: PaintDevices(D);break;
            case Page::Routes: PaintRoutes(D);break;
            case Page::Groups: PaintGroups(D);break;
            case Page::Garage: PaintKit(D);break;
            case Page::Journal: PaintHistory(D);break;
            case Page::Stats: PaintStats(D);break;
            case Page::TrainingProfile: PaintU2Profile(D);break;
            case Page::Training: PaintWorkouts(D);break;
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
        const bool Quit=Modal==TEXT("exit");
        if(Modal!=TEXT("filters") && Modal!=TEXT("areas") && Modal!=TEXT("countries") && Modal!=TEXT("rival") && Modal!=TEXT("map") && Modal!=TEXT("interrupted"))D.Block(411,277,618,256);
        if(Modal==TEXT("filters") || Modal==TEXT("areas") || Modal==TEXT("countries"))PaintFilters(D);
        else if(Modal==TEXT("rival"))PaintRival(D);
        else if(Modal==TEXT("interrupted"))PaintRecovery(D,true);
        else if(Modal==TEXT("map")){
            const Obj Course=Find(Items(Data,TEXT("routes")),Route);
            D.Block(112,44,1216,704,1.f);
            D.Label(149,96,Txt(Course,TEXT("title")),35,Paper,2,663);
            D.RawLabel(927,100,TEXT("Start"),16,Mint,1);
            D.RawLabel(1016,100,English()?TEXT("Finish"):TEXT("Mål"),16,Gold,1);
            D.Button(1134,72,158,46,TEXT("Lukk"),TEXT("back"),2);
            PaintMap(D,Course,148,143,1144,438,true);
            D.Graph(148,607,1144,76,Items(Course,TEXT("profile")),Blue);
            D.RawLabel(148,713,TEXT("0 km"),16,Muted,1);
            D.RawLabel(720,713,I(int(Num(Course,TEXT("ascent"))))+(English()?TEXT(" m gain"):TEXT(" høydemeter")),16,Muted,1,560,1);
            D.RawLabel(1292,713,Txt(Course,TEXT("km"))+TEXT(" km"),16,Muted,1,200,2);
        }else if(Modal==TEXT("cancelask")){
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
            if(Field==TEXT("u2ftp"))Prompt=TEXT("FTP i watt");
            if(Field.StartsWith(TEXT("wp-")))Prompt=WorkoutPrompt;
            if(Field==TEXT("u2max"))Prompt=TEXT("Makspuls");
            if(Field==TEXT("u2rest"))Prompt=TEXT("Hvilepuls");
            if(Field==TEXT("u2threshold"))Prompt=TEXT("Terskelpuls");
            if(Field.StartsWith(TEXT("u2wzone")))Prompt=TEXT("Øvre grense i watt");
            if(Field.StartsWith(TEXT("u2hzone")))Prompt=TEXT("Øvre grense i slag/min");
            if(Field==TEXT("rivalwatts"))Prompt=English()?TEXT("Pacer power in watts"):TEXT("Fartsholder i watt");
            if(Field==TEXT("planwatts"))Prompt=English()?TEXT("Expected watts for time estimate"):TEXT("Forventet watt for tidsanslaget");
            D.Label(446,326,Quit?TEXT("Avslutte Brostein?"):Prompt,29,Paper,1);
            if(!Quit){D.Box(446,363,548,54,Panel,12);D.RawLabel(463,390,(Field==TEXT("wp-description")?Entry.Right(41):Entry)+TEXT("|"),20,Paper,0,510);}
            else D.Label(446,389,Yes(Data,TEXT("guest"))?(English()?TEXT("Guest progress will be lost."):TEXT("Fremdriften for gjesten blir slettet.")):TEXT("Profilen din lagres automatisk."),18,Muted);
            D.Button(446,447,260,55,TEXT("Avbryt"),TEXT("back"));
            D.Button(734,447,260,55,Quit?TEXT("Avslutt"):TEXT("Lagre"),Quit?TEXT("exit"):TEXT("accept"),1);
        }
    }
    if(T<ToastUntil && !Toast.IsEmpty()){
        // Keep the two trainer choices visible while a profile confirmation is shown.
        if(Current==Page::Routes && !Bad && Toast.Len()<=26 && !Gallery.Zoom && Modal.IsEmpty() && Field.IsEmpty()){
            D.Box(326,709,289,31,Ink,12);
            D.Label(470,724,Toast,16,Mint,1,275,1);
        }else{
            D.Box(234,749,972,50,Ink,14);
            D.Label(720,774,Toast,17,Bad?Pink:Mint,1,933,1);
        }
    }
}
void SDrivLobby::PaintHome(FInk& D)const{
    const bool En=English(),Guest=Yes(Data,TEXT("guest")),Live=Yes(Data,TEXT("live"));
    D.RawLabel(62,156,En?TEXT("NEW RIDE"):TEXT("NY TUR"),16,Blue,1);
    D.RawLabel(58,215,Guest?(En?FString(TEXT("Guest ride")):FString(TEXT("Gjestetur"))):
        FString(En?TEXT("Hi, "):TEXT("Hei, "))+Txt(Data,TEXT("name"))+TEXT("!"),60,Paper,2,642);
    D.RawLabel(63,283,En?TEXT("Choose your power source"):TEXT("Velg hvordan du vil sykle"),22,Paper,1);
    auto ModeTile=[&](float X,bool BLE){
        const bool Active=BLE?Mode==0:Mode==1;
        const bool Hover=D.Hit(X,319,251,115,BLE?TEXT("bluetooth"):TEXT("watts"));
        D.Box(X,319,251,115,Active||Hover?Blue:Line,17);
        D.Box(X+1,320,249,113,Active?Panel:Op(Card,.96f),16);
        const Col Tone=Active?Blue:Muted;
        if(BLE)D.Path({{X+25,351},{X+45,371},{X+35,380},{X+35,340},{X+45,350},{X+25,370}},Tone,2.6f);
        else D.Path({{X+44,341},{X+22,364},{X+35,364},{X+28,381},{X+50,357},{X+37,357},{X+44,341}},Tone,2.4f);
        D.Label(X+65,360,BLE?TEXT("Bluetooth"):TEXT("Manuelt"),22,Active?Blue:Paper,1,167);
        D.RawLabel(X+22,404,BLE?(Live?(En?TEXT("Trainer connected"):TEXT("Rulla er tilkoblet")):
            (En?TEXT("Trainer and sensors"):TEXT("Rulle og sensorer"))):(En?TEXT("Test with fixed power"):TEXT("Test med fast watt")),
            16,BLE&&Live?Mint:Muted,0,215);
    };
    ModeTile(60,true);ModeTile(323,false);
    if(Mode){
        D.Button(60,456,61,56,TEXT("−10"),TEXT("change:-10"));
        D.RawButton(130,456,126,56,Watt+((Field==TEXT("watts") && !ResetText)?TEXT("| W"):TEXT(" W")),TEXT("watts"),2,22);
        D.Button(265,456,61,56,TEXT("+10"),TEXT("change:10"));
        D.Button(338,456,236,56,TEXT("Velg rute"),TEXT("manual"),1,20);
        D.RawLabel(61,543,En?TEXT("0–1800 W. Tests are kept separate from trainer records."):TEXT("0–1800 W. Tester holdes utenfor rullerekordene."),16,Muted,0,513);
    }else{
        D.Button(60,456,514,56,Live?TEXT("Velg rute"):TEXT("Koble til rulle"),Live?TEXT("routes"):TEXT("bluetooth"),1,21);
        D.RawLabel(61,543,Live?Txt(Data,TEXT("trainer")):(En?TEXT("Pedal a few seconds to wake your trainer."):TEXT("Tråkk noen sekunder for å vekke rulla.")),16,Live?Mint:Muted,0,513);
    }
    const auto& TrainerMode=U2Trainer::Get();
    const bool ReadOnly=Txt(Data,TEXT("mode"))==TEXT("bluetooth") && Num(Data,TEXT("grade"),100.)<=0.;
    if(ReadOnly){
        D.RawButton(60,565,514,42,En?TEXT("Read only   ·   Change trainer mode"):TEXT("Kun målinger   ·   Endre rullemotstand"),TEXT("bluetooth"),2,17);
    }else{
        D.RawLabel(60,586,Mode?(En?TEXT("TEST MODE"):TEXT("TESTMODUS")):(En?TEXT("RESISTANCE"):TEXT("MOTSTAND")),15,Muted,1,119);
        D.RawButton(185,565,195,42,FString(En?TEXT("Natural   "):TEXT("Naturlig   "))+I(TrainerMode.Difficulty)+TEXT(" %"),
            TEXT("ucpick:0"),TrainerMode.Erg?0:1,18);
        D.RawButton(390,565,184,42,TEXT("ERG   ")+I(TrainerMode.Target)+TEXT(" W"),TEXT("ucpick:1"),TrainerMode.Erg?1:0,18);
    }
    D.RawButton(60,733,251,47,En?TEXT("F4   Trainer settings"):TEXT("F4   Bakker, watt og styre"),TEXT("u2control"),2,17);
    D.RawButton(323,733,251,47,En?TEXT("Zones and display"):TEXT("Soner og visning"),TEXT("u2profile"),2,17);
    if(U2::Selected().Valid())D.RawButton(813,475,575,48,TEXT("Trening    /    ")+U2::Selected().Name,TEXT("training"),2,17);
    if(!ReadOnly){
        const TCHAR* Hint=Mode
            ?(En?TEXT("Manual test only. Trainer resistance is off."):TEXT("Manuell test uten styring av rulla."))
            :TrainerMode.Erg
            ?(En?TEXT("ERG holds the target power. Shift to change watts."):TEXT("ERG holder valgt watt. Bruk girknappene for å justere."))
            :(En?TEXT("Gear 12 · 100% follows the real slope within trainer limits."):TEXT("Gir 12 · 100 % følger faktisk stigning så langt rulla klarer."));
        D.RawLabel(61,624,Hint,15,Muted,0,513);
    }
    D.Seg(61,644,574,644,Op(Muted,.31f));
    D.RawLabel(61,660,En?TEXT("YOUR ROUTES"):TEXT("DINE RUTER"),15,Muted,1);
    D.RawButton(60,676,251,44,(En?TEXT("Favorites   "):TEXT("Favoritter   "))+I(Favorites.Num()),TEXT("filter:favorites"),0,18);
    D.RawButton(323,676,251,44,(En?TEXT("Recent   "):TEXT("Nylig kjørt   "))+I(Recent.Num()),TEXT("filter:recent"),0,18);
    DrawFavorite(D,94,698,11,Gold,Favorites.Num()>0);
    if(!Txt(Data,TEXT("resumeRoute")).IsEmpty()){PaintRecovery(D,false);return;}
    const FString Id=HomeRoute();
    const Obj Course=Find(Items(Data,TEXT("routes")),Id);
    if(!Course)return;
    const bool HasSetup=LastSetup.IsValid();
    const bool Manual=HasSetup?Yes(LastSetup,TEXT("manual")):Mode==1;
    const bool SameMode=Mode?(Txt(Data,TEXT("mode"))==TEXT("manual") && Watt==I(int(Num(Data,TEXT("watts"))))):Live;
    D.Block(813,540,575,183,.96f);
    D.RawLabel(840,571,HasSetup?(En?TEXT("LAST SETUP"):TEXT("FORRIGE OPPSETT")):(En?TEXT("SELECTED ROUTE"):TEXT("VALGT RUTE")),14,Blue,1);
    D.Label(839,606,Txt(Course,TEXT("title")),26,Paper,2,344);
    const FString Selection=Manual?(I(int(Num(HasSetup?LastSetup:Data,TEXT("watts"),250.)))+TEXT(" W test")):(En?FString(TEXT("Trainer")):FString(TEXT("Rulle")));
    D.RawLabel(840,635,Txt(Course,TEXT("km"))+TEXT(" km   /   ")+I(int(Num(Course,TEXT("ascent"))))+TEXT(" m   /   ")+
        (HasSetup?Selection:Txt(Course,TEXT("type"))),16,Muted,0,345);
    if(Gallery.Id==Family(Course) || Gallery.Id==Txt(Course,TEXT("id")))Gallery.Draw(D,0,1201,565,162);
    if(HasSetup)
        D.RawButton(839,659,524,47,En?TEXT("Quick start"):TEXT("Hurtigstart"),TEXT("quickstart"),1,19);
    else D.Button(839,659,524,47,SameMode?TEXT("Start tur"):TEXT("Velg rute"),SameMode?TEXT("start"):TEXT("routes"),1,19);
}
