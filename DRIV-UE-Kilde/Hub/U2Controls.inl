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
        if(UCOpen)Act(TEXT("ucpower:1"));else if(Current==Page::Sensor)Send(TEXT("gear"),TEXT("1"));else Scroll(1);
    }else if(T.Take(U2Trainer::Minus)){
        if(UCOpen)Act(TEXT("ucpower:-1"));else if(Current==Page::Sensor)Send(TEXT("gear"),TEXT("-1"));else Scroll(-1);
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
    const bool Linked=!Txt(Data,TEXT("bars")).IsEmpty();
    const int32 Cell=int32(Num(Data,TEXT("barBattery"),-1));
    D.Box(-D.X0,-D.Y0,1440+2*D.X0,810+2*D.Y0,Op(Ink,.94f));
    D.Brand(57,52);
    D.Label(229,53,TEXT("UTSTYR   /   RULLE OG STYRE"),16,Blue,1);
    D.Button(1182,27,204,51,TEXT("Ferdig"),TEXT("ucdone"),1,19);
    D.Label(53,142,TEXT("Rulle og styre"),43,Paper,2);
    D.Label(1384,145,Linked?FString(TEXT("Zwift Ride   •   Tilkoblet"))+(Cell>=0?TEXT("   •   ")+I(Cell)+TEXT(" %"):FString()):FString(TEXT("Styre frakoblet   •   Test med tastaturet")),19,Linked?Mint:Muted,1,650,2);
    D.Block(52,197,570,544);
    D.Label(82,239,TEXT("Rullemotstand"),24,Paper,1);
    const bool LiveTrainer=Yes(Data,TEXT("live"));
    const bool Supported=Yes(Data,T.Erg?TEXT("canErg"):TEXT("canSim"));
    D.Label(592,239,LiveTrainer?(Supported?TEXT("FTMS   •   Klar"):TEXT("Kun målinger")):
        (Txt(Data,TEXT("mode"))==TEXT("manual")?TEXT("Manuell test"):TEXT("Ingen rulle")),16,LiveTrainer&&Supported?Mint:Gold,1,225,2);
    D.Button(82,273,248,51,TEXT("SIM   /   Følg løypa"),TEXT("ucmode:0"),T.Erg?0:1,19);
    D.Button(341,273,251,51,TEXT("ERG   /   Hold watt"),TEXT("ucmode:1"),T.Erg?1:0,19);
    D.Label(82,371,TEXT("Målwatt"),19,Paper,1);
    D.Button(284,344,56,54,TEXT("−"),TEXT("ucpower:-1"),0,25);
    D.Button(348,344,180,54,UCEdit?UCValue+TEXT(" |"):I(T.Target)+TEXT(" W"),TEXT("uctarget"),UCEdit?1:2,23);
    D.Button(536,344,56,54,TEXT("+"),TEXT("ucpower:1"),0,25);
    D.Label(82,442,TEXT("Watt per trykk"),18,Paper,1);
    const int32 Steps[]={1,5,10};
    for(int32 N=0;N<3;++N)D.Button(284+106*N,419,96,46,I(Steps[N])+TEXT(" W"),TEXT("ucstep:")+I(Steps[N]),T.Step==Steps[N]?1:0,18);
    D.Label(82,509,TEXT("Overgang i ERG"),18,Paper,1);
    D.Button(284,487,308,45,T.Smooth?TEXT("Gradvis"):TEXT("Direkte etter oppstart"),TEXT("ucsmooth"),2,17);
    D.Seg(82,552,592,552,Line);
    for(int32 N=0;N<2;++N){
        const FString Change=N?TEXT("ucdown:"):TEXT("ucgrade:");
        const int32 Pct=N?T.Downhill:T.Difficulty;
        const float Y=592.f+N*65.f;
        D.Label(82,Y,N?TEXT("Utforkjøring"):TEXT("Stigning i SIM"),18,Paper,1);
        D.Button(255,Y-21,51,42,TEXT("−"),Change+TEXT("-5"),0,22);
        D.Label(390,Y-6,I(Pct)+TEXT(" %"),20,Blue,1,124,1);
        D.Box(326,Y+14,128,5,Line,2);
        D.Box(326,Y+14,1.28f*Pct,5,Blue,2);
        D.Button(473,Y-21,51,42,TEXT("+"),Change+TEXT("5"),0,22);
        D.Button(534,Y-21,58,42,TEXT("100"),Change+TEXT("100"),2,15);
    }
    D.Label(82,710,TEXT("0 % utfor gir flat motstand. Farten følger fortsatt terrenget."),15,Muted,0,512);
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
    FString Help=UCEdit?TEXT("Skriv inn 1–1800 watt og trykk Enter."):TEXT("W   Bytt SIM / ERG under turen     •     Mellomrom   Pause     •     Esc   Tilbake");
    if(!UCMessage.IsEmpty())Help=UCMessage;
    D.Label(54,775,Help,17,UCMessage.IsEmpty()?Muted:Gold,1,1315);
}
