static bool CanRide(const Obj& State){
    return Txt(State,TEXT("mode"))==TEXT("manual")||Yes(State,TEXT("live"));
}
static const TCHAR* Device(const FString& Type){
    return Type==TEXT("trainer")?TEXT("Rulle"):Type==TEXT("heart")?TEXT("Pulsbelte"):TEXT("Styre");
}
void SDrivLobby::Scroll(int Steps){
    if(PendingRide || Watching)return;
    auto Shift=[Steps](int& Index,int Count,int Limit){ Index=FMath::Clamp(Index+Steps,0,FMath::Max(0,Count-Limit)); };
    if(Current==Page::Routes){
        int Count=0;for(const auto& It:Items(Data,TEXT("routes")))if(Txt(It->AsObject(),TEXT("region"))==Region)++Count;
        Shift(Offset,Count,RoutesPerPage());
    }else if(Current==Page::Sensor)Shift(Offset,Items(Data,TEXT("devices")).Num(),5);
    else if(Current==Page::Groups)Shift(Offset,Items(Data,TEXT("groups")).Num(),5);
    else if(Current==Page::Journal)Shift(JournalOffset,Items(Data,TEXT("diary")).Num(),7);
    else if(Current==Page::Career)Shift(Offset,Items(Data,TEXT("records")).Num(),7);
    else if(Current==Page::Garage){
        int Count=0,Limit=7;TArray<FString> Cat;
        for(const auto& It:Items(Data,TEXT("equipment"))){
            if(!Wearable(It->AsObject()))continue;
            FString Type=Txt(It->AsObject(),TEXT("category"));
            if(Cat.AddUnique(Type)==Category){++Count;if(Type==TEXT("Trøyer")||Type==TEXT("Hjelmer")||Type==TEXT("Bukser"))Limit=6;}
        }
        Shift(GearOffset,Count,Limit);
    }
}
void SDrivLobby::Input(TCHAR Ch){
    if(PendingRide || Watching)return;
    FString* Value=Field==TEXT("pin")?&Pin:Field==TEXT("watts")?&Watt:Field.Len()?&Entry:nullptr;
    if(!Value)return;
    if(Ch==8){if(ResetText)Value->Empty();else if(Value->Len()) Value->LeftChopInline(1);ResetText=false;return;}
    if(Field==TEXT("pin") && Yes(Data,TEXT("standalone"))){
        Ch=FChar::ToUpper(Ch);
        if((Ch>='A' && Ch<='Z' && Ch!='I' && Ch!='O') || (Ch>='2' && Ch<='9')){
            if(Pin.Len()<16)Pin.AppendChar(Ch);
        }
        return;
    }
    bool Free=Field==TEXT("title") || Field==TEXT("note");
    if(!Free && !FChar::IsDigit(Ch) && !(Field==TEXT("kg")&&(Ch==','||Ch=='.')))return;
    if(ResetText){Value->Empty();ResetText=false;}
    int Limit=Field==TEXT("pin")?6:Free?(Field==TEXT("note")?240:42):Field==TEXT("kg")?5:4;
    if(Value->Len()<Limit && Ch!='|' && Ch!='\n' && Ch!='\r')Value->AppendChar(Ch);
}
void SDrivLobby::Enter(){
    if(!Modal.IsEmpty() && Modal!=TEXT("edit"))return;
    if(!Field.IsEmpty() && Field!=TEXT("pin") && Field!=TEXT("watts")){Act(TEXT("accept"));return;}
    if(Current==Page::Welcome)Act(TEXT("login"));
    else if(Current==Page::Home)Act(Mode?TEXT("manual"):TEXT("bluetooth"));
    else if(Current==Page::Routes)Act(TEXT("start"));
    else if(Current==Page::Sensor && Yes(Data,TEXT("live")))Go(Page::Routes);
}
void SDrivLobby::Act(FString Id){
    if(Id.IsEmpty())return;
    FString K=Id,V;int32 Colon=0;
    if(Id.FindChar(':',Colon)){K=Id.Left(Colon);V=Id.Mid(Colon+1);}
    if(K==TEXT("photo") && Current==Page::Routes){
        Gallery.Zoom=FMath::Clamp(FCString::Atoi(*V),0,2);return;
    }
    if(Gallery.Zoom && K==TEXT("back")){Gallery.Zoom=0;return;}
    if(K==TEXT("size")){if(GEngine && GEngine->GameViewport)GEngine->GameViewport->HandleToggleFullscreenCommand();return;}
    if(K==TEXT("language")){ToggleLanguage();return;}
    if(K==TEXT("skip")){SkipFilm=true;return;}
    if(K==TEXT("whole")){if(FilmTime>1.65)FilmStart=FPlatformTime::Seconds();FullFilm=true;return;}
    if(PendingRide || Watching)return;
    if(K==TEXT("sort") && Current==Page::Routes && !Gallery.Zoom){
        if(V!=TEXT("length") && V!=TEXT("ascent") && V!=TEXT("done"))return;
        if(RouteSort!=V){RouteSort=V;ReverseSort=false;}
        else if(!ReverseSort)ReverseSort=true;
        else{RouteSort.Empty();ReverseSort=false;}
        RevealRoute();
        return;
    }
    if(K==TEXT("workshop")){StartFilm(true);return;}
    if(K==TEXT("exit")){
        if(!Service.IsValid() || !FPlatformProcess::IsProcRunning(Service) ||
           CanExit(FPaths::FileExists(Root/TEXT("command.json"))))FPlatformMisc::RequestExit(false);
        return;
    }
    if(K==TEXT("back")){
        if(OsloOptions && Current==Page::Routes){OsloOptions=false;return;}
        if(!Modal.IsEmpty()){Modal.Empty();Field.Empty();return;}
        if(Current==Page::Stats){Go(Page::Journal);return;}
        if(Current==Page::Welcome || Current==Page::Home){Modal=TEXT("exit");return;}
        Go(Page::Home);return;
    }
    if(K==TEXT("quit")){Modal=TEXT("exit");return;}
    if(K==TEXT("website")){
        FPlatformProcess::LaunchURL(TEXT("https://driv-allan.lovable.app/konto"),nullptr,nullptr);return;
    }
    if(K==TEXT("paste") && !Authorizing){
        FString Clipboard;
        FPlatformApplicationMisc::ClipboardPaste(Clipboard);
        Clipboard=Clipboard.TrimStartAndEnd().ToUpper().Replace(TEXT("-"),TEXT("")).Replace(TEXT(" "),TEXT(""));
        if(Clipboard.Len()==16){
            Field=TEXT("pin");Pin.Empty();
            for(TCHAR C:Clipboard)Input(C);
            if(Pin.Len()==16)return;
            Pin.Empty();
        }
        Note(English()?TEXT("Copy your 16-character code from My account."):TEXT("Kopier koden på 16 tegn fra Min konto."),true);return;
    }
    if(K==TEXT("guest")){
        if(!Authorizing && Yes(Data,TEXT("ready")) && Send(K)){Authorizing=true;Pin.Empty();Keep=false;}
        return;
    }
    if(K==TEXT("login")){
        if(!Yes(Data,TEXT("ready"))||Authorizing)return;
        if(Yes(Data,TEXT("standalone")) && Pin.Len()!=16){
            Note(English()?TEXT("Enter the 16-character code from My account."):TEXT("Skriv inn koden på 16 tegn fra Min konto."),true);return;
        }
        if(Send(TEXT("login"),Pin+(Keep?TEXT("|1"):TEXT("|0")))){Authorizing=true;Pin.Empty();}
        return;
    }
    if(K==TEXT("keep")){Keep=!Keep;return;}
    if(K==TEXT("pin")){Pin.Empty();Field=K;return;}
    if(K==TEXT("home")){Go(Page::Home);return;}
    if(K==TEXT("watts")){Mode=1;Field=K;ResetText=true;return;}
    if(K==TEXT("change")){Watt=I(FMath::Clamp(FCString::Atoi(*Watt)+FCString::Atoi(*V),0,1800));Field=TEXT("watts");ResetText=true;return;}
    if(K==TEXT("manual")){Send(K,Watt);return;}
    if(K==TEXT("bluetooth")){
        if(Send(Txt(Data,TEXT("mode"))==TEXT("bluetooth")?TEXT("scan"):TEXT("bluetooth"))){Mode=0;Go(Page::Sensor);}
        return;
    }
    if(K==TEXT("routes")){Go(Page::Routes);return;}
    if(K==TEXT("journal")){Go(Page::Journal);return;}
    if(K==TEXT("account")){Go(Page::Account);return;}
    if(K==TEXT("surface") && Current==Page::Routes && CanChooseSurface(Route)){
        Gravel=V==TEXT("gravel");return;
    }
    if(K==TEXT("bikes")){
        Go(Page::Garage);Category=1;GearOffset=0;return;
    }
    if(K==TEXT("garage")){
        Go(Page::Garage);Category=GearOffset=0;return;
    }
    if(K==TEXT("career")){Go(Page::Career);return;}
    if(K==TEXT("community")){if(Route!=TEXT("tryvann")&&Route!=TEXT("kongsveien"))Route=TEXT("tryvann");Region=TEXT("Norge");Go(Page::Groups);return;}
    if(K==TEXT("scroll")){Scroll(FCString::Atoi(*V));return;}
    if(K==TEXT("region")){
        if(V!=TEXT("Norge"))return;
        Region=V;Offset=0;
        for(const auto& It:Items(Data,TEXT("routes")))if(Txt(It->AsObject(),TEXT("region"))==Region){Route=Txt(It->AsObject(),TEXT("id"));break;}
        return;
    }
    if(K==TEXT("route")){
        if(V==TEXT("oslo-free"))return;
        Route=V;Outing=0;OsloOptions=false;return;
    }
    if(K==TEXT("music") || K==TEXT("sound")){AudioChange(K==TEXT("music"));return;}
    if(K==TEXT("oslo")){OsloOptions=!OsloOptions;return;}
    if(K==TEXT("event")){
        if(V==TEXT("5"))return;
        Outing=FMath::Clamp(FCString::Atoi(*V),0,4);
        const TCHAR* Which[]={TEXT(""),TEXT("dawn-patrol"),TEXT("maridalen"),TEXT("tryvann"),TEXT("sorkedalen")};
        if(Outing)Route=Which[Outing];
        RevealRoute();return;
    }
    if(K==TEXT("place")){Origin=FMath::Clamp(FCString::Atoi(*V),0,5);return;}
    if(K==TEXT("season")){Season=FMath::Clamp(FCString::Atoi(*V),0,3);return;}
    if(K==TEXT("sky")){Sky=FMath::Clamp(FCString::Atoi(*V),0,3);return;}
    if(K==TEXT("pace")){if(Route!=TEXT("enebakk"))Pace=1-Pace;return;}
    if(K==TEXT("drone")){Drone=!Drone;return;}
    if(K==TEXT("ghost")){if(Route!=TEXT("enebakk"))ShowGhost=!ShowGhost;return;}
    if(K==TEXT("riders")){if(Route!=TEXT("enebakk"))Riders=!Riders;return;}
    if(K==TEXT("start")){if(CanRide(Data))Send(TEXT("ride"),CourseRequest(Route));else Go(Page::Home);return;}
    if(K==TEXT("delay")){GroupDelay=FMath::Clamp(GroupDelay+FCString::Atoi(*V),1,1440);return;}
    if(K==TEXT("capacity")){GroupCapacity=FMath::Clamp(GroupCapacity+FCString::Atoi(*V),2,100);return;}
    if(K==TEXT("cancelask")){Product=V;Modal=K;return;}
    if(K==TEXT("confirm") && Modal==TEXT("cancelask")){if(Send(TEXT("cancel"),Product))Modal.Empty();return;}
    if(K==TEXT("equip") || K==TEXT("locked")){
        Obj O=Find(Items(Data,TEXT("equipment")),V);
        if(Current!=Page::Garage || !Wearable(O))return;
        if(Yes(O,TEXT("owned")))Send(TEXT("equip"),V);
        else Note(Txt(O,TEXT("detail")),true);
        return;
    }
    if(K==TEXT("preview")){if(V!=TEXT("oslo-free"))Send(K,CourseRequest(V));return;}
    if(K==TEXT("edit")){
        if(V!=TEXT("kg") && V!=TEXT("height") && V!=TEXT("title") && V!=TEXT("note"))return;
        Field=V;Entry=V==TEXT("title")?Filter:V==TEXT("note")?Txt(Data,TEXT("note")):Txt(Data,V==TEXT("height")?TEXT("cm"):TEXT("kg"));
        Rpe=FCString::Atoi(*Txt(Data,TEXT("rpe")));ResetText=V!=TEXT("note");Modal=TEXT("edit");return;
    }
    if(K==TEXT("rpe")){Rpe=FCString::Atoi(*V);return;}
    if(K==TEXT("statpage")){StatsPage=FCString::Atoi(*V);return;}
    if(K==TEXT("accept")){
        if(Field==TEXT("title")) Filter=Entry;
        else if(Field==TEXT("note")){if(!Send(Field,I(Rpe)+TEXT("|")+Entry))return;}
        else if(!Field.IsEmpty() && !Send(Field,Entry))return;
        Field.Empty();Modal.Empty();return;
    }
    if(K==TEXT("create")){Send(K,Route+TEXT("|")+Filter+TEXT("|")+I(GroupDelay)+TEXT("|")+I(GroupCapacity));return;}
    if(K==TEXT("detail")){OpenRide(V);return;}
    if(K==TEXT("rotate")){GarageAngle+=FCString::Atof(*V);return;}
    if(K==TEXT("lens")){Lens=(Lens+1)%3;return;}
    if(K==TEXT("metric")){Metric=FCString::Atoi(*V);return;}
    if(K==TEXT("category")){Category=FCString::Atoi(*V);GearOffset=0;return;}
    if(K==TEXT("color") && (V.StartsWith(TEXT("1:")) || V.StartsWith(TEXT("3:")) || V.StartsWith(TEXT("4:"))))Send(K,V);
    else if(K==TEXT("profile") || K==TEXT("logout") || K==TEXT("fit") ||
            K==TEXT("scan") || K==TEXT("connect") || K==TEXT("disconnect") || K==TEXT("grade") ||
            K==TEXT("gear") || K==TEXT("learn") || K==TEXT("groups") || K==TEXT("join") ||
            K==TEXT("leave") || K==TEXT("signup") || K==TEXT("open") || K==TEXT("sync"))Send(K,V);
}
// Offscreen regression tests enter by the same actions as the visible widgets.
void SDrivLobby::Test(double Now){
    if(Now-StartTime>330){Write(QA/TEXT("timeout.txt"),I(Step)); FPlatformMisc::RequestExit(false);return;}
    if(Now<NextTest || FScreenshotRequest::IsScreenshotRequested() || Outbox.Num() || FPaths::FileExists(Root/TEXT("command.json")))return;
    if(Step>=QAPlan.Num()){Write(QA/TEXT("done.txt"),I(Step));FPlatformMisc::RequestExit(false);return;}
    const FString A=QAPlan[Step];
    if(A==TEXT("ready")&&!Yes(Data,TEXT("ready")))return;
    if(A==TEXT("in")&&!Yes(Data,TEXT("login")))return;
    if(A==TEXT("wait")&&(PendingRide||OnRoad||Returning||WaitingForImport||Watching))return;
    if(A==TEXT("road")&&(!OnRoad||!Ready||IsPaused||RideMetres<3. || !Yes(Data,TEXT("playing"))))return;
    if(A.StartsWith(TEXT("play "))){
        if(!OnRoad || !Ready || IsPaused || Txt(Data,TEXT("mode"))!=TEXT("manual") || QAChoice)return;
        QAChoice=FCString::Atoi(*A.Mid(5));
    }
    if(A.StartsWith(TEXT("rate "))){
        TArray<FString> Fields;A.ParseIntoArrayWS(Fields);
        if(Fields.Num()!=4 || QAChoice || QARate!=FCString::Atoi(*Fields[1]) ||
           QAPending!=FCString::Atoi(*Fields[2]) || int32(QAAssisted)!=FCString::Atoi(*Fields[3]))return;
        Write(QA/(TEXT("rate-")+I(Step)+TEXT(".txt")),A+TEXT(" ")+Decimal(QARideSeconds)+TEXT(" s ")+Decimal(RideMetres)+TEXT(" m ")+Decimal(RidePower)+TEXT(" W"));
    }
    if(A.StartsWith(TEXT("audio "))){
        if(!QAKey.IsEmpty())return;
        const FString Actual=I(int(MusicOn))+TEXT(" ")+I(int(MasterOff));
        if(A.Mid(6)!=Actual){Write(QA/TEXT("missing.txt"),A+TEXT(" got ")+Actual);FPlatformMisc::RequestExit(false);return;}
        Write(QA/(TEXT("audio-")+I(Step)+TEXT(".txt")),Actual+TEXT(" ")+I(TrackCursor)+TEXT(" ")+I(TrackBytes.Num()));
    }
    if(A.StartsWith(TEXT("key ")) && OnRoad && Ready) QAKey=A.Mid(4);
    if(A.StartsWith(TEXT("pedal "))){
        if(!OnRoad || !Ready || IsPaused || Txt(Data,TEXT("mode"))!=TEXT("manual"))return;
        QATarget=FCString::Atod(*A.Mid(6));
    }
    if(A==TEXT("enebakk-stop")){
        if(!OnRoad || !Ready || !IsPaused || Route!=TEXT("enebakk"))return;
        Write(QA/TEXT("enebakk-stop.txt"),FString::Printf(TEXT("%.1f"),RideMetres));
    }
    if(A.StartsWith(TEXT("race "))){
        if(!OnRoad || !Ready || Route!=TEXT("enebakk") || RaceCount!=FCString::Atoi(*A.Mid(5)))return;
        Write(QA/(TEXT("pack-")+I(Step)+TEXT(".txt")),I(RaceCount));
    }
    if(A==TEXT("museum-stop")){
        if(!OnRoad || !Ready || !IsPaused || Route!=TEXT("ring3"))return;
        Write(QA/TEXT("museum-stop.txt"),FString::Printf(TEXT("%.1f"),RideMetres));
    }
    if(A==TEXT("oslo-stop")){
        if(!OnRoad || !Ready || !IsPaused || (Route!=TEXT("oslo-3-kings") && Route!=TEXT("oslo-spesial")))return;
        Write(QA/TEXT("oslo-stop.txt"),FString::Printf(TEXT("%.1f"),RideMetres));
    }
    if(A==TEXT("valley-stop")){
        if(!OnRoad || !Ready || !IsPaused || Route!=TEXT("sorkedalen"))return;
        Write(QA/TEXT("valley-stop.txt"),FString::Printf(TEXT("%.1f"),RideMetres));
    }
    if(A.StartsWith(TEXT("station "))){
        TArray<FString> Fields;A.ParseIntoArrayWS(Fields);
        if(Fields.Num()!=3 || !OnRoad || !Ready || IsPaused ||
           RideMetres<FCString::Atod(*Fields[1]) || RideMetres>FCString::Atod(*Fields[2]))return;
    }
    if(A==TEXT("road")){
        Write(QA/(TEXT("ride-")+I(Step)+TEXT(".txt")),WorldMode+TEXT(" ")+Decimal(RideMetres)+TEXT(" m ")+Decimal(RidePower)+TEXT(" W"));
    }else if(A==TEXT("route-order")){
        if(Current!=Page::Routes || Gallery.Zoom)return;
        // Use actual hit targets, not the sorting helper, to check rendered order.
        FString Rows=Route;
        for(const auto& Zone:Zones)if(Zone.Id.StartsWith(TEXT("route:")))Rows+=TEXT("\n")+Zone.Id.Mid(6);
        Write(QA/(TEXT("order-")+I(Step)+TEXT(".txt")),Rows);
    }else if(A==TEXT("finish")){
        if(!OnRoad || !Ready)return;
        Leave();
    }else if(A.StartsWith(TEXT("seek "))){
        ClockOffset=FCString::Atod(*A.Mid(5))-Now+FilmStart;
    }else if(A.StartsWith(TEXT("shot "))){
        const FString File=FPaths::GetCleanFilename(A.Mid(5))+TEXT(".png");
        FScreenshotRequest::RequestScreenshot(QA/File,true,false);
    }else if(A.StartsWith(TEXT("click "))){
        const FString Id=A.Mid(6);
        const auto* Found=Zones.FindByPredicate([Id](const FZone& Z){return Z.Id==Id;});
        if(!Found){Write(QA/TEXT("missing.txt"),Id);FPlatformMisc::RequestExit(false);return;}
        Mouse=FVector2f(Found->X+2,Found->Y+2);
        Act(Under());Mouse=FVector2f(-1,-1);
    }else if(A.StartsWith(TEXT("act ")))Act(A.Mid(4));
    else if(A.StartsWith(TEXT("input ")))for(auto Ch:A.Mid(6))Input(Ch);
    else if(A==TEXT("probe")){if(Send(TEXT("probe"),Route))PendingRide=true;}
    Write(QA/TEXT("last.txt"),I(Step)+TEXT(" ")+A+TEXT(" ")+Toast);
    ++Step;NextTest=Now+(A.StartsWith(TEXT("click "))||A.StartsWith(TEXT("act "))?1.:.24);
}
