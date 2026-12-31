// The trainer and SF2 share action bindings. Only an explicit ERG request in
// a live ride can generate a watt command. Testing buttons is always passive.
void SDrivLobby::LoadControls(){
    auto& T=U2Trainer::Get();
    T=U2Trainer::Settings();
    UCOpen=UCTest=UCEdit=false;UCBind=UCLast=UCRevision=-1;
    UCFocus.Empty();UCValue.Empty();UCMessage.Empty();
    if(U2::ProfileDir().IsEmpty())return;
    const FString Path=U2::ProfileDir()/TEXT("controls-v2.txt");
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if(Size<1 || Size>512)return;
    TArray<FString> Columns;
    Read(Path).ParseIntoArrayWS(Columns);
    if(Columns.Num()!=25 || Columns[0]!=TEXT("C2"))return;
    auto V=[&](int32 J){return FCString::Atoi(*Columns[J]);};
    if(V(1)<1 || V(1)>1800 || (V(2)!=1 && V(2)!=5 && V(2)!=10))return;
    T.Target=V(1);T.Step=V(2);T.Difficulty=FMath::Clamp(V(3),0,100);T.Downhill=FMath::Clamp(V(4),0,100);
    T.Smooth=V(5)==1;T.Erg=V(6)==1;
    for(int32 N=0;N<18;++N)T.Binding[N]=FMath::Clamp(V(N+7),0,int32(U2Trainer::None));
}
bool SDrivLobby::SaveControls(){
    if(U2::ProfileDir().IsEmpty())return true;
    const auto& T=U2Trainer::Get();
    FString Body=FString::Printf(TEXT("C2 %d %d %d %d %d %d"),T.Target,T.Step,T.Difficulty,T.Downhill,int32(T.Smooth),int32(T.Erg));
    for(const int32 Binding:T.Binding)Body+=TEXT(" ")+I(Binding);
    const FString Path=U2::ProfileDir()/TEXT("controls-v2.txt");
    const FString Tmp=Path+TEXT(".tmp");
    return Write(Tmp,Body) && IFileManager::Get().Move(*Path,*Tmp,true);
}
bool SDrivLobby::ControlAction(const FString& K,const FString& V){
    auto& T=U2Trainer::Get();
    if(!UCOpen){
        if(K==TEXT("ucpick")){
            if(!Yes(Data,TEXT("login")) || !Modal.IsEmpty() || Gallery.Zoom || PendingRide || Watching || OnRoad ||
               (Current!=Page::Sensor && Current!=Page::Home && Current!=Page::Routes) ||
               (!PendingSetup.IsEmpty() && !AwaitDevice) || (V!=TEXT("0") && V!=TEXT("1")))return true;
            // Only the explicit choice on the device screen can leave read-only mode.
            const bool Device=Current==Page::Sensor;
            if(!Device && Txt(Data,TEXT("mode"))==TEXT("bluetooth") && Num(Data,TEXT("grade"),100.)<=0.){
                Note(English()?TEXT("Enable trainer control under Bluetooth first."):TEXT("Velg rullemotstand under Bluetooth først."));return true;
            }
            if(Device && !Send(TEXT("grade"),TEXT("100")))return true;
            T.Erg=V==TEXT("1");
            if(!SaveControls())Note(English()?TEXT("Could not save trainer settings."):TEXT("Kunne ikke lagre rullevalget."),true);
            else if(U2::Selected().Valid())Note(English()?TEXT("Workout steps have their own modes. Press W to switch during a ride."):TEXT("Intervallene har egne modusvalg. Bytt med W underveis."));
            else if(Yes(Data,TEXT("live")) && Num(Data,TEXT("grade"))>0. && !Yes(Data,T.Erg?TEXT("canErg"):TEXT("canSim")))
                Note(English()?TEXT("This mode is unavailable on the connected trainer."):TEXT("Valgt modus er ikke tilgjengelig på den tilkoblede rulla."),true);
            return true;
        }
        if(K!=TEXT("u2control"))return false;
        if(!Yes(Data,TEXT("login")) || !Modal.IsEmpty() || Gallery.Zoom || PendingRide || Watching)return true;
        UCOpen=true;UCEdit=UCTest=false;UCBind=UCLast=-1;UCMessage.Empty();UCFocus.Empty();
        UCTestW=T.Target;T.ResetInput();return true;
    }
    auto Commit=[&](){
        if(!UCEdit)return true;
        const int32 Watts=FCString::Atoi(*UCValue);
        if(Watts<1 || Watts>1800){UCMessage=TEXT("Skriv inn 1–1800 watt.");return false;}
        T.Target=Watts;UCEdit=false;UCMessage.Empty();return true;
    };
    const int32 N=FCString::Atoi(*V);
    UCMessage.Empty();
    if(K==TEXT("back")){
        if(UCEdit){UCEdit=false;return true;}
        if(UCTest){UCTest=false;return true;}
        if(UCBind>=0){UCBind=-1;return true;}
    }
    if(K==TEXT("ucreset")){
        T=U2Trainer::Settings();UCEdit=UCTest=false;UCBind=UCLast=-1;UCTestW=T.Target;return true;
    }
    if(!Commit())return true;
    if(K==TEXT("ucdone") || K==TEXT("back") || K==TEXT("u2control")){
        if(!SaveControls()){UCMessage=TEXT("Kunne ikke lagre oppsettet. Prøv igjen.");return true;}
        UCOpen=UCTest=false;UCBind=-1;UCFocus.Empty();T.ResetInput();return true;
    }
    if(K==TEXT("ucmode"))T.Erg=N==1;
    else if(K==TEXT("ucstep") && (N==1 || N==5 || N==10))T.Step=N;
    else if(K==TEXT("uctarget")){UCEdit=true;UCValue.Empty();}
    else if(K==TEXT("ucpower"))T.Target=FMath::Clamp(T.Target+FMath::Clamp(N,-1,1)*T.Step,1,1800);
    else if(K==TEXT("ucgrade"))T.Difficulty=N==100?100:FMath::Clamp(T.Difficulty+FMath::Clamp(N,-10,10),0,100);
    else if(K==TEXT("uclevel") && (N==0 || N==25 || N==50 || N==75 || N==100))T.Difficulty=N;
    else if(K==TEXT("ucdown"))T.Downhill=N==100?100:FMath::Clamp(T.Downhill+FMath::Clamp(N,-10,10),0,100);
    else if(K==TEXT("ucsmooth"))T.Smooth=!T.Smooth;
    else if(K==TEXT("ucbind") && N>=0 && N<18){UCBind=N;UCTest=false;UCFocus.Empty();}
    else if(K==TEXT("ucact") && UCBind>=0 && UCBind<18 && N>=0 && N<=U2Trainer::None){
        T.Binding[UCBind]=N;UCBind=-1;UCFocus.Empty();T.ResetInput();
    }
    else if(K==TEXT("uccancel")){UCBind=-1;UCFocus.Empty();}
    else if(K==TEXT("uctest")){UCTest=!UCTest;UCLast=UCBind=-1;UCTestW=T.Target;T.ResetInput();}
    else if(K==TEXT("ucsim") && UCTest && N>=0 && N<18)ControlSignal(0,1u<<N);
    return true;
}
void SDrivLobby::ControlInput(TCHAR Ch){
    if(!UCEdit)return;
    if(Ch==8 && !UCValue.IsEmpty())UCValue.LeftChopInline(1);
    if(Ch>='0' && Ch<='9' && UCValue.Len()<4)UCValue.AppendChar(Ch);
    UCMessage.Empty();
}
void SDrivLobby::ControlNavigate(int32 DX,int32 DY){
    if(!Zones.Num())return;
    const FZone* Start=Zones.FindByPredicate([this](const FZone& Z){return Z.Id==UCFocus;});
    if(!Start){UCFocus=Zones[0].Id;return;}
    const FZone* Best=nullptr;
    double BestScore=1.e20;
    for(const auto& Zone:Zones){
        if(Zone.Id.IsEmpty() || Zone.Id==UCFocus)continue;
        const float X=Zone.X-Start->X+.5f*(Zone.W-Start->W);
        const float Y=Zone.Y-Start->Y+.5f*(Zone.H-Start->H);
        const float Along=DX*X+DY*Y;
        if(Along<7.f)continue;
        const float Across=FMath::Abs(DY*X-DX*Y);
        const double Score=Along+Across*2.75+Across*Across/Along;
        if(Score<BestScore){BestScore=Score;Best=&Zone;}
    }
    if(Best)UCFocus=Best->Id;
    else if(DY && !UCOpen)Scroll(DY);
}
void SDrivLobby::ControlSelect(){
    if(UCEdit){Act(TEXT("ucapply"));return;}
    if(Zones.ContainsByPredicate([this](const FZone& Z){return Z.Id==UCFocus;})){Act(UCFocus);return;}
    if(Zones.Num())UCFocus=Zones[0].Id;
}
void SDrivLobby::ControlSignal(uint32 Raw,uint32 Taps){
    auto& T=U2Trainer::Get();
    T.Feed(Raw,Taps,FPlatformTime::Seconds());
    for(int32 N=0;N<18;++N)if(Taps&(1u<<N))UCLast=N;
    if(UCOpen && UCTest){
        if(T.Take(U2Trainer::Plus))UCTestW=FMath::Min(1800,UCTestW+T.Step);
        if(T.Take(U2Trainer::Minus))UCTestW=FMath::Max(1,UCTestW-T.Step);
        T.Pending=0;
        return;
    }
    if(T.Take(U2Trainer::Back))Act(TEXT("back"));
    else if(T.Take(U2Trainer::Confirm))ControlSelect();
    else if(T.Take(U2Trainer::Left))ControlNavigate(-1,0);
    else if(T.Take(U2Trainer::Right))ControlNavigate(1,0);
    else if(T.Take(U2Trainer::Up))ControlNavigate(0,-1);
    else if(T.Take(U2Trainer::Down))ControlNavigate(0,1);
    else if(UCOpen && T.Take(U2Trainer::Toggle))Act(T.Erg?TEXT("ucmode:0"):TEXT("ucmode:1"));
    else if(T.Take(U2Trainer::Plus)){
        if(UCOpen)Act(T.Erg?TEXT("ucpower:1"):TEXT("ucgrade:5"));else if(Current==Page::Sensor)Send(TEXT("gear"),TEXT("1"));else Scroll(1);
    }else if(T.Take(U2Trainer::Minus)){
        if(UCOpen)Act(T.Erg?TEXT("ucpower:-1"):TEXT("ucgrade:-5"));else if(Current==Page::Sensor)Send(TEXT("gear"),TEXT("-1"));else Scroll(-1);
    }
    T.Pending=0;
}
void SDrivLobby::ControlPoll(){
    if(OnRoad || !Yes(Data,TEXT("login")))return;
    const int32 Revision=int32(Num(Data,TEXT("barRevision"),-1));
    const int32 Taps=Revision!=UCRevision?int32(Num(Data,TEXT("barTaps"))):0;
    UCRevision=Revision;
    if(PendingRide || Watching || Returning || WaitingForImport || Txt(Data,TEXT("bars")).IsEmpty())return;
    ControlSignal(uint32(Num(Data,TEXT("barKeys"))),uint32(Taps));
}
bool SDrivLobby::ControlKey(const FKey& Key,bool IsRepeatKey){
    if(Key==EKeys::F4 && Current!=Page::Welcome){
        if(!IsRepeatKey)Act(TEXT("u2control"));
        return true;
    }
    if(!UCOpen)return false;
    if(Key==EKeys::Escape){if(!IsRepeatKey)Act(TEXT("back"));return true;}
    if(Key==EKeys::BackSpace){ControlInput(8);return true;}
    if(Key==EKeys::Enter){if(!IsRepeatKey)ControlSelect();return true;}
    if(UCTest){
        const FKey Tests[]={EKeys::Left,EKeys::Up,EKeys::Right,EKeys::Down,EKeys::A,EKeys::B,EKeys::Y,EKeys::Z,
            EKeys::Q,EKeys::W,EKeys::E,EKeys::Invalid,EKeys::U,EKeys::I,EKeys::O};
        for(int N=0;N<15;++N)if(Key==Tests[N]){ControlSignal(0,1u<<N);return true;}
        return true;
    }
    if(Key==EKeys::Left)ControlNavigate(-1,0);
    if(Key==EKeys::Right)ControlNavigate(1,0);
    if(Key==EKeys::Up)ControlNavigate(0,-1);
    if(Key==EKeys::Down)ControlNavigate(0,1);
    return true;
}
void SDrivLobby::ControlFocus(FInk& D)const{
    if(!UCFocus.IsEmpty()){
        for(const FZone& Z:Zones)if(Z.Id==UCFocus){
            D.Box(Z.X,Z.Y,Z.W,Z.H,Op(Mint,.13f),8);
            D.Seg(Z.X+4,Z.Y+Z.H-2,Z.X+Z.W-4,Z.Y+Z.H-2,Mint,4);
            break;
        }
    }
    if(!UCOpen && !OnRoad && !PendingRide && !Watching && !Txt(Data,TEXT("bars")).IsEmpty() &&
        FPlatformTime::Seconds()>ToastUntil && !Zones.ContainsByPredicate([](const FZone& Z){return Z.Y+Z.H>765 && Z.X<980 && Z.X+Z.W>458;})){
        const auto& T=U2Trainer::Get();
        D.Box(473,769,494,35,Op(Ink,.97f),14);
        D.Label(720,786,T.Name(U2Trainer::Confirm)+TEXT("   Velg      ")+T.Name(U2Trainer::Back)+TEXT("   Tilbake      Piler   Flytt"),16,Paper,1,464,1);
    }
}
void SDrivLobby::PaintControls(FInk& D)const{
    const auto& T=U2Trainer::Get();
    const bool En=English();
    const bool Linked=!Txt(Data,TEXT("bars")).IsEmpty();
    const int32 Cell=int32(Num(Data,TEXT("barBattery"),-1));
    D.Box(-D.X0,-D.Y0,1440+2*D.X0,810+2*D.Y0,Op(Ink,.94f));
    D.Brand(57,52);
    D.RawLabel(229,53,En?TEXT("EQUIPMENT   /   TRAINER AND CONTROLS"):TEXT("UTSTYR   /   RULLE OG STYRE"),16,Blue,1);
    D.Button(1182,27,204,51,TEXT("Ferdig"),TEXT("ucdone"),1,19);
    D.RawLabel(53,142,En?TEXT("Trainer and controls"):TEXT("Rulle og styre"),43,Paper,2);
    D.RawLabel(1384,145,Linked?FString(En?TEXT("Zwift Ride   •   Connected"):TEXT("Zwift Ride   •   Tilkoblet"))+(Cell>=0?TEXT("   •   ")+I(Cell)+TEXT(" %"):FString()):FString(En?TEXT("No handlebars   •   Test with keyboard"):TEXT("Styre frakoblet   •   Test med tastaturet")),19,Linked?Mint:Muted,1,650,2);
    D.Block(52,197,570,544);
    D.RawLabel(82,239,En?TEXT("Resistance mode"):TEXT("Rullemotstand"),24,Paper,1);
    const bool LiveTrainer=Yes(Data,TEXT("live"));
    const bool Supported=Yes(Data,T.Erg?TEXT("canErg"):TEXT("canSim"));
    const bool ReadOnly=Txt(Data,TEXT("mode"))==TEXT("bluetooth") && Num(Data,TEXT("grade"),100.)<=0.;
    D.RawLabel(592,239,ReadOnly?(En?TEXT("Read only"):TEXT("Kun målinger")):
        LiveTrainer?(Supported?(En?TEXT("FTMS   •   Ready"):TEXT("FTMS   •   Klar")):(En?TEXT("Mode unavailable"):TEXT("Modus utilgjengelig"))):
        (Txt(Data,TEXT("mode"))==TEXT("manual")?(En?TEXT("Manual test"):TEXT("Manuell test")):(En?TEXT("No trainer"):TEXT("Ingen rulle"))),
        16,LiveTrainer&&Supported?Mint:Gold,1,248,2);
    D.RawButton(82,271,248,51,En?TEXT("Natural   ·   Terrain"):TEXT("Naturlig   ·   Terreng"),TEXT("ucmode:0"),T.Erg?0:1,19);
    D.RawButton(341,271,251,51,En?TEXT("ERG   ·   Hold power"):TEXT("ERG   ·   Hold watt"),TEXT("ucmode:1"),T.Erg?1:0,19);
    if(T.Erg){
        D.RawLabel(82,353,En?TEXT("The trainer holds your target power, even on hills."):TEXT("Rulla holder målwatten uansett om veien går opp eller ned."),17,Muted,0,510);
        D.RawLabel(82,409,En?TEXT("Target power"):TEXT("Målwatt"),19,Paper,1);
        D.Button(284,382,56,54,TEXT("−"),TEXT("ucpower:-1"),0,25);
        D.RawButton(348,382,180,54,UCEdit?UCValue+TEXT(" |"):I(T.Target)+TEXT(" W"),TEXT("uctarget"),UCEdit?1:2,23);
        D.Button(536,382,56,54,TEXT("+"),TEXT("ucpower:1"),0,25);
        D.RawLabel(82,485,En?TEXT("Watts per press"):TEXT("Watt per trykk"),18,Paper,1);
        const int32 Steps[]={1,5,10};
        for(int32 N=0;N<3;++N)D.RawButton(284+106*N,462,96,46,I(Steps[N])+TEXT(" W"),TEXT("ucstep:")+I(Steps[N]),T.Step==Steps[N]?1:0,18);
        D.RawLabel(82,554,En?TEXT("Power changes"):TEXT("Wattendringer"),18,Paper,1);
        D.RawButton(284,532,308,45,T.Smooth?(En?TEXT("Gradual"):TEXT("Gradvis")):
            (En?TEXT("Direct after start"):TEXT("Direkte etter oppstart")),TEXT("ucsmooth"),2,17);
        D.Seg(82,607,592,607,Line);
        D.RawLabel(82,635,En?TEXT("Gear buttons adjust your target power."):TEXT("Girknappene justerer målwatten."),17,Blue,1,510);
        D.RawLabel(82,666,En?TEXT("Slope settings only affect Natural mode."):TEXT("Bakkefølelsen gjelder bare i naturlig modus."),16,Muted,0,510);
    }else{
        D.RawLabel(82,351,En?TEXT("Resistance follows the slope. Use gears to adjust effort."):
            TEXT("Motstanden følger terrenget. Bruk girene som på veien."),17,Muted,0,510);
        D.RawLabel(82,400,En?TEXT("Slope feel"):TEXT("Bakkefølelse"),20,Paper,1,189);
        D.Button(287,377,55,46,TEXT("−"),TEXT("ucgrade:-5"),0,24);
        D.RawLabel(439,400,I(T.Difficulty)+TEXT(" %"),27,Blue,1,160,1);
        D.Button(537,377,55,46,TEXT("+"),TEXT("ucgrade:5"),0,24);
        for(int32 J=0;J<5;++J){
            const int32 Pct=J*25;
            D.RawButton(82+104*J,438,94,39,I(Pct)+TEXT(" %"),Pct==100?FString(TEXT("ucgrade:100")):TEXT("uclevel:")+I(Pct),
                T.Difficulty==Pct?1:0,17);
        }
        D.RawLabel(82,503,En?TEXT("In gear 12, 100% gives the real grade, 50% half and 0% flat."):
            TEXT("Gir 12   ·   100 % er faktisk stigning, 50 % er halv, 0 % er flatt."),16,Blue,1,510);
        D.RawLabel(82,531,En?TEXT("The game supports −2% to +16%. Some trainers have a smaller range."):
            TEXT("Spillet støtter −2 til +16 %. Enkelte ruller har mindre spenn."),16,Muted,0,510);
        D.Seg(82,555,592,555,Line);
        D.RawLabel(82,592,En?TEXT("Downhill multiplier"):TEXT("Andel utfor"),18,Paper,1,191);
        D.Button(287,571,50,42,TEXT("−"),TEXT("ucdown:-5"),0,22);
        D.RawLabel(399,592,I(T.Downhill)+TEXT(" %"),20,Paper,1,116,1);
        D.Button(460,571,50,42,TEXT("+"),TEXT("ucdown:5"),0,22);
        D.RawButton(520,571,72,42,TEXT("100 %"),TEXT("ucdown:100"),2,15);
        const int32 Effective=FMath::RoundToInt32(T.Difficulty*T.Downhill*.01);
        const FString Values=En?FString::Printf(TEXT("Uphill  %d%%     ·     Downhill  %d%%"),T.Difficulty,Effective):
            FString::Printf(TEXT("Oppover  %d %%     ·     Nedover  %d %%"),T.Difficulty,Effective);
        D.RawLabel(82,640,Values,17,Mint,1,510);
        D.RawLabel(82,667,En?TEXT("Speed is still calculated from the actual road."):
            TEXT("Farten beregnes fortsatt ut fra den virkelige løypa."),16,Muted,0,510);
    }
    D.RawLabel(82,710,ReadOnly?(En?TEXT("To enable resistance, change the mode on the Bluetooth screen."):
        TEXT("Velg modus på Bluetooth-siden for å slå på motstand.")):
        U2::Selected().Valid()?(En?TEXT("Workout steps have their own modes. Switch with W."):
        TEXT("Intervallene har egne modusvalg. Bytt med W underveis.")):
        T.Erg?(En?TEXT("W   Switch to Natural during your ride"):TEXT("W   Bytt til naturlig modus under turen")):
        (En?TEXT("During a ride, use comma or period to change slope feel."):TEXT("Bruk komma og punktum for å justere bakkefølelsen på tur.")),
        15,ReadOnly?Gold:Muted,1,510);
    D.Block(640,197,746,544);
    D.Label(671,239,UCTest?TEXT("Knappetest"):TEXT("Knappetildeling"),24,Paper,1);
    D.Button(1028,218,154,44,UCTest?TEXT("Avslutt test"):TEXT("Test knapper"),TEXT("uctest"),UCTest?1:2,16);
    D.Button(1191,218,164,44,TEXT("Tilbakestill"),TEXT("ucreset"),0,16);
    if(UCBind>=0){
        D.Label(671,302,FString(TEXT("Velg funksjon for  "))+U2Trainer::ButtonName(UCBind),20,Mint,1,650);
        for(int32 J=0;J<=U2Trainer::None;++J){
            D.Button(671+(J%2)*347,337+(J/2)*43,337,37,U2Trainer::ActionName(J),TEXT("ucact:")+I(J),T.Binding[UCBind]==J?1:0,16);
        }
        D.Button(671,686,684,40,TEXT("Avbryt"),TEXT("uccancel"),2,16);
    }else{
        const int32 Indices[]={0,1,2,3,4,5,6,7,8,9,10,12,13,14};
        for(int32 J=0;J<14;++J){
            const int32 N=Indices[J];
            const float X=671.f+(J/7)*347.f,Y=288.f+(J%7)*48.f;
            const bool Hover=D.Hit(X,Y,337,41,(UCTest?TEXT("ucsim:"):TEXT("ucbind:"))+I(N));
            D.Box(X,Y,337,41,UCTest&&N==UCLast?Op(Mint,.24f):Hover?Line:Panel,10);
            D.Label(X+14,Y+20,U2Trainer::ButtonName(N),17,Blue,1,110);
            D.Label(X+321,Y+20,U2Trainer::ActionName(T.Binding[N]),17,Paper,1,193,2);
        }
        D.Seg(671,635,1355,635,Line);
        if(UCTest){
            D.Label(671,667,UCLast<0?FString(TEXT("Trykk en knapp")):FString(U2Trainer::ButtonName(UCLast))+TEXT("   /   ")+U2Trainer::ActionName(T.Binding[UCLast]),19,Mint,1,425);
            D.Label(1355,667,I(UCTestW)+TEXT(" W   •   test"),19,Gold,1,235,2);
            D.Label(671,707,TEXT("Piltaster, A/B/Y/Z, Q/W/E til venstre og U/I/O til høyre. Esc avslutter."),16,Muted,0,686);
        }else{
            D.Label(671,667,TEXT("Velg en knapp for å endre funksjonen."),18,Paper,1,680);
            D.Label(671,707,TEXT("Hold girknappen inne for å justere flere trinn. F4 åpner dette panelet."),16,Muted,0,686);
        }
    }
    FString Help=UCEdit?TEXT("Skriv inn 1–1800 watt og trykk Enter."):(En?TEXT("W   Change mode while riding    •    F4   Trainer guide    •    Space   Pause    •    Esc   Back"):
        TEXT("W   Bytt modus under turen    •    F4   Rullehjelp    •    Mellomrom   Pause    •    Esc   Tilbake"));
    if(!UCMessage.IsEmpty())Help=UCMessage;
    D.Label(54,775,Help,17,UCMessage.IsEmpty()?Muted:Gold,1,1315);
}
