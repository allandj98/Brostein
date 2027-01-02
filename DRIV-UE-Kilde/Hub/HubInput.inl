static bool CanRide(const Obj& State){
    return Txt(State,TEXT("mode"))==TEXT("manual")||Yes(State,TEXT("live"));
}
static const TCHAR* Device(const FString& Type){
    return Type==TEXT("trainer")?TEXT("Rulle"):Type==TEXT("heart")?TEXT("Pulsbelte"):TEXT("Styre");
}
void SDrivLobby::Scroll(int Steps){
    if(PendingRide || Watching || !Modal.IsEmpty())return;
    if(Current==Page::Training){ScrollWorkouts(Steps);return;}
    auto Shift=[Steps](int& Index,int Count,int Limit){ Index=FMath::Clamp(Index+Steps,0,FMath::Max(0,Count-Limit)); };
    if(Current==Page::Routes){
        Shift(Offset,RouteList().Num(),RoutesPerPage());
    }else if(Current==Page::Sensor)Shift(Offset,Items(Data,TEXT("devices")).Num(),5);
    else if(Current==Page::Groups)Shift(Offset,Items(Data,TEXT("groups")).Num(),5);
    else if(Current==Page::Journal)Shift(JournalOffset,Items(Data,DiarySource==1?TEXT("diaryTrainer"):DiarySource==2?TEXT("diaryManual"):TEXT("diary")).Num(),7);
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
    if(UCOpen){ControlInput(Ch);return;}
    if(PendingRide || Watching)return;
    if(Current==Page::Routes && Field==TEXT("query") && Modal.IsEmpty()){
        if(Ch!=8 && (Ch<32 || Ch==127))return;
        if(ResetText)Query.Empty();
        ResetText=false;
        if(Ch==8){if(!Query.IsEmpty())Query.LeftChopInline(1);}
        else if(Query.Len()<60)Query.AppendChar(Ch);
        Offset=0;return;
    }
    if(Current==Page::Welcome && (Authorizing || !Modal.IsEmpty()))return;
    if(HasLocal() && !UseCode){
        if(Ch!=8 && (Ch<32 || Ch==127))return;
        if(Field==TEXT("password")){
            if(ResetText)ClearPassword();
            if(Ch==8){if(SecretLength)LocalPassword[--SecretLength]=0;}
            else if(SecretLength<UE_ARRAY_COUNT(LocalPassword))LocalPassword[SecretLength++]=Ch;
        }else if(Field==TEXT("username")){
            if(ResetText)LocalUser.Empty();
            if(Ch==8){if(!LocalUser.IsEmpty())LocalUser.LeftChopInline(1);}
            else if(LocalUser.Len()<64)LocalUser.AppendChar(Ch);
        }
        ResetText=false;return;
    }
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
    bool Free=Field==TEXT("title") || Field==TEXT("note") || Field==TEXT("wp-name") || Field==TEXT("wp-description");
    if(!Free && !FChar::IsDigit(Ch) && !(Field==TEXT("kg")&&(Ch==','||Ch=='.')))return;
    if(ResetText){Value->Empty();ResetText=false;}
    int Limit=Field==TEXT("pin")?6:Free?(Field==TEXT("note")?240:42):Field==TEXT("kg")?5:4;
    if(Field.StartsWith(TEXT("wp-")))Limit=Field==TEXT("wp-description")?220:Field==TEXT("wp-name")?64:6;
    if(Value->Len()<Limit && Ch!='|' && Ch!='\n' && Ch!='\r')Value->AppendChar(Ch);
}
void SDrivLobby::Enter(){
    if(Current==Page::Training && Modal.IsEmpty()){Act(WEdit?TEXT("wp:save"):TEXT("wp:use"));return;}
    if(Modal==TEXT("rival")){Act(TEXT("rivaldone"));return;}
    if(!Modal.IsEmpty() && Modal!=TEXT("edit"))return;
    if(HasLocal() && !UseCode){
        Act(Field==TEXT("username")?TEXT("password"):TEXT("localLogin"));return;
    }
    if(!Field.IsEmpty() && Field!=TEXT("pin") && Field!=TEXT("watts")){Act(TEXT("accept"));return;}
    if(Current==Page::Welcome)Act(TEXT("login"));
    else if(Current==Page::Home)Act(Mode?TEXT("manual"):TEXT("bluetooth"));
    else if(Current==Page::Routes)Act(TEXT("start"));
    else if(Current==Page::Sensor && Yes(Data,TEXT("live"))){if(AwaitDevice)Act(TEXT("readysetup"));else Go(Page::Routes);}
}
void SDrivLobby::Act(FString Id){
    if(Id.IsEmpty())return;
    FString K=Id,V;int32 Colon=0;
    if(Id.FindChar(':',Colon)){K=Id.Left(Colon);V=Id.Mid(Colon+1);}
    if(ControlAction(K,V))return;
    if(K==TEXT("photo") && Current==Page::Routes){
        Gallery.Zoom=FMath::Clamp(FCString::Atoi(*V),0,2);return;
    }
    if(Gallery.Zoom && K==TEXT("back")){Gallery.Zoom=0;return;}
    if(K==TEXT("size")){if(GEngine && GEngine->GameViewport)GEngine->GameViewport->HandleToggleFullscreenCommand();return;}
    if(K==TEXT("language")){ToggleLanguage();return;}
    if(K==TEXT("skip")){SkipFilm=true;return;}
    if(K==TEXT("whole")){if(FilmTime>1.65)FilmStart=FPlatformTime::Seconds();FullFilm=true;return;}
    if(PendingRide || Watching)return;
    if(!PendingSetup.IsEmpty() && !AwaitDevice)return;
    if(K==TEXT("diaryfilter")){DiarySource=FCString::Atoi(*V);JournalOffset=0;return;}
    if(ActU2Profile(K,V))return;
    if(ActWorkout(K,V))return;
    if(K==TEXT("diaryftp")){Send(TEXT("diaryftp"),V);return;}
    if(K==TEXT("readysetup") && AwaitDevice && Yes(Data,TEXT("live"))){AwaitDevice=false;return;}
    if(K==TEXT("resume")){Recall(true);return;}
    if(K==TEXT("saveInterrupted")){Modal.Empty();Send(K);return;}
    if(Yes(Data,TEXT("login")) && FilterAction(K,V))return;
    if(Current==Page::Routes && (K==TEXT("start") || K==TEXT("preview")) && SelectionIndex(RouteList())<0)return;
    if((K==TEXT("quickstart") || K==TEXT("start") || K==TEXT("preview")) && !Txt(Data,TEXT("resumeRoute")).IsEmpty()){
        Modal=TEXT("interrupted");return;
    }
    const FString GroupCourse51=FPlatformMisc::GetEnvironmentVariable(TEXT("DRIV_5A_ROUTE"));
    if(!GroupCourse51.IsEmpty() && (K==TEXT("quickstart") || (K==TEXT("start") && Route!=GroupCourse51))){
        if(Find(Items(Data,TEXT("routes")),GroupCourse51).IsValid()){
            SelectCourse(GroupCourse51);Region=CountryOf(Find(Items(Data,TEXT("routes")),Route));
            ClearFilters();Collection.Empty();Go(Page::Routes);RevealRoute(true);
        }
        Note(English()?TEXT("Group ride selected. Start the shared route."):TEXT("Fellestur valgt. Start den felles ruten."),false);
        return;
    }
    if(K==TEXT("quickstart")){Recall(false);return;}
    if(K==TEXT("map")){Modal=K;return;}
    if(K==TEXT("rival")){Modal=K;Field.Empty();return;}
    if(K==TEXT("rivalmode") && Modal==TEXT("rival")){
        const int Choice=FMath::Clamp(FCString::Atoi(*V),0,5);
        if(Choice!=5 || !PersonalTimesOnly())Rival=Choice;
        return;
    }
    if(K==TEXT("rivaldone")){Modal.Empty();return;}
    if(K==TEXT("rivalwatts") && PersonalTimesOnly())return;
    if(K==TEXT("rivalwatts") || K==TEXT("planwatts")){
        Modal=TEXT("edit");Field=K;
        Entry=I(K==TEXT("rivalwatts")?RivalW:PlanningWatts());ResetText=true;return;
    }
    if(K==TEXT("workshop")){StartFilm(true);return;}
    if(K==TEXT("exit")){
        if(!Service.IsValid() || !FPlatformProcess::IsProcRunning(Service) ||
           CanExit(FPaths::FileExists(Root/TEXT("command.json"))))RequestDrivExit();
        return;
    }
    if(K==TEXT("back")){
        if(Modal==TEXT("edit") && Field==TEXT("rivalwatts")){Modal=TEXT("rival");Field.Empty();return;}
        if(!Modal.IsEmpty()){Modal.Empty();if(Current!=Page::Welcome)Field.Empty();return;}
        if(OsloOptions && Current==Page::Routes){OsloOptions=false;return;}
        if(Previous==Page::Routes && (Current==Page::Garage || Current==Page::Training || Current==Page::Account || Current==Page::Sensor)){Go(Page::Routes);return;}
        if(Current==Page::Stats){Go(Page::Journal);return;}
        if(Current==Page::Welcome || Current==Page::Home){Modal=TEXT("exit");return;}
        Go(Page::Home);return;
    }
    if(K==TEXT("quit")){Modal=TEXT("exit");return;}
    if(K==TEXT("website")){
        FPlatformProcess::LaunchURL(TEXT("https://brostein.lovable.app/konto"),nullptr,nullptr);return;
    }
    if(HasLocal() && !Authorizing && Modal.IsEmpty()){
        if(K==TEXT("switchLogin")){
            ClearPassword();Pin.Empty();ResetText=false;UseCode=!UseCode;
            Field=UseCode?TEXT("pin"):(LocalUser.IsEmpty()?TEXT("username"):TEXT("password"));
            ToastUntil=0.;return;
        }
        if(!UseCode){
            if(K==TEXT("username")||K==TEXT("password")){
                Field=K;ResetText=K==TEXT("username");return;
            }
            if(K==TEXT("paste")){
                FString Text;
                FPlatformApplicationMisc::ClipboardPaste(Text);
                if(!Text.IsEmpty() && Text.Len()<=(Field==TEXT("password")?128:64) &&
                   !Text.Contains(TEXT("\n")) && !Text.Contains(TEXT("\r"))){
                    ResetText=true;
                    for(TCHAR Ch:Text)Input(Ch);
                }
                if(!Text.IsEmpty())ClearInput(Text.GetCharArray().GetData(),Text.Len()*sizeof(TCHAR));
                return;
            }
            if(K==TEXT("localLogin") && Yes(Data,TEXT("ready"))){
                LocalUser.TrimStartAndEndInline();
                if(LocalUser.IsEmpty() || !SecretLength){
                    Field=LocalUser.IsEmpty()?TEXT("username"):TEXT("password");
                    Note(English()?TEXT("Enter your username and password."):TEXT("Skriv inn brukernavn og passord."),true);
                    return;
                }
                FString Protected=ProtectLogin(LocalUser,LocalPassword,SecretLength,Keep);
                ClearPassword();Field=TEXT("password");ResetText=false;
                if(Protected.IsEmpty()){
                    Note(English()?TEXT("Windows could not protect your login."):TEXT("Windows kunne ikke beskytte innloggingen."),true);
                    return;
                }
                Authorizing=true;ToastUntil=0.;Send(K,MoveTemp(Protected));return;
            }
        }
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
        if(!Authorizing && Yes(Data,TEXT("ready")) && Send(K)){Authorizing=true;ClearPassword();Pin.Empty();Keep=false;}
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
    if(K==TEXT("manual")){PlanW=-1;Send(K,Watt);return;}
    if(K==TEXT("bluetooth")){
        if(Send(Txt(Data,TEXT("mode"))==TEXT("bluetooth")?TEXT("scan"):TEXT("bluetooth"))){Mode=0;Go(Page::Sensor);}
        return;
    }
    if(K==TEXT("routes")){Go(Page::Routes);return;}
    if(K==TEXT("journal")){Go(Page::Journal);return;}
    if(K==TEXT("account")){Go(Page::Account);return;}
    if(K==TEXT("surface") && Current==Page::Routes && CanChooseSurface(Route)){
        Gravel=V==TEXT("gravel");RevealRoute();return;
    }
    if(K==TEXT("outfit")){
        TArray<FString> Categories;
        for(const auto& Value:Items(Data,TEXT("equipment"))){
            const Obj Item=Value->AsObject();
            if(!Wearable(Item))continue;
            const int32 Index=Categories.AddUnique(Txt(Item,TEXT("category")));
            if(Txt(Item,TEXT("id")).StartsWith(TEXT("set:"))){
                Go(Page::Garage);Category=Index;GearOffset=0;Lens=1;return;
            }
        }
        Go(Page::Garage);Category=GearOffset=0;return;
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
    if(K==TEXT("music") || K==TEXT("sound")){AudioChange(K==TEXT("music"));return;}
    if(K==TEXT("oslo")){OsloOptions=!OsloOptions;return;}
    if(K==TEXT("event")){
        if(V==TEXT("5"))return;
        Outing=FMath::Clamp(FCString::Atoi(*V),0,4);
        const TCHAR* Which[]={TEXT(""),TEXT("dawn-patrol"),TEXT("maridalen"),TEXT("tryvann"),TEXT("sorkedalen")};
        if(Outing){ClearFilters();Collection.Empty();Region=TEXT("Norge");SelectCourse(Which[Outing]);Outing=FMath::Clamp(FCString::Atoi(*V),0,4);OsloOptions=true;}
        RevealRoute();return;
    }
    if(K==TEXT("place")){Origin=FMath::Clamp(FCString::Atoi(*V),0,5);return;}
    if(K==TEXT("season")){Season=FMath::Clamp(FCString::Atoi(*V),0,3);return;}
    if(K==TEXT("sky")){Sky=FMath::Clamp(FCString::Atoi(*V),0,3);return;}
    if(K==TEXT("drone")){Drone=!Drone;return;}
    if(K==TEXT("ghost")){Modal=TEXT("rival");return;}
    if((K==TEXT("start") || K==TEXT("preview")) && !Yes(Find(Items(Data,TEXT("routes")),Route),TEXT("installed"))){
        Note(English()?TEXT("Open Settings, then Manage downloads in the launcher."):TEXT("Gå til Innstillinger og velg Administrer nedlastinger i startprogrammet."),true);return;
    }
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
        if(Field==TEXT("rivalwatts") || Field==TEXT("planwatts")){
            const int Value=FCString::Atoi(*Entry);
            if(Value<1 || Value>1800){Note(English()?TEXT("Enter 1 to 1800 watts."):TEXT("Velg mellom 1 og 1800 watt."),true);return;}
            if(Field==TEXT("rivalwatts")){RivalW=Value;Rival=5;Modal=TEXT("rival");}
            else{PlanW=Value;Modal.Empty();RevealRoute();}
            Field.Empty();ToastUntil=0.;return;
        }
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
    if(Now-StartTime>(QAPlan.Contains(TEXT("endurance"))?5400.:2400.)){Write(QA/TEXT("timeout.txt"),I(Step)); RequestDrivExit();return;}
    if(Now<NextTest || FScreenshotRequest::IsScreenshotRequested() || (Output50!=Step && (Outbox.Num() || FPaths::FileExists(Root/TEXT("command.json")))))return;
    if(Step>=QAPlan.Num()){Write(QA/TEXT("done.txt"),I(Step));RequestDrivExit();return;}
    const FString A=QAPlan[Step];
    if(A==TEXT("lock50"))Hold50=true;
    if(A==TEXT("free50")){Hold50=false;QATarget=0.;}
    if(A.StartsWith(TEXT("clip50 "))){
        if(!OnRoad || !Ready || IsPaused)return;
        const int32 Total=FMath::Clamp(FCString::Atoi(*A.Mid(7)),1,2700);
        if(Output50!=Step){
            Output50=Step;Frame50=0;Frames50.Reset();
            FApp::SetFixedDeltaTime(1./30.);FApp::SetUseFixedTimeStep(true);
            IFileManager::Get().MakeDirectory(*(QA/(TEXT("video-")+I(Step))),true);return;
        }
        if(Frame50<Total){
            Frames50+=FString::Printf(TEXT("%d,%.4f,%.2f,%.3f\n"),Frame50,RideMetres,RidePower,QARideSeconds);
            FScreenshotRequest::RequestScreenshot(QA/(TEXT("video-")+I(Step))/FString::Printf(TEXT("DRIV-Clip-%04d.png"),Frame50),true,false);
            ++Frame50;return;
        }
        FApp::SetUseFixedTimeStep(false);
        Write(QA/(TEXT("frames-")+I(Step)+TEXT(".csv")),Frames50);
        Frames50.Reset();
    }
    if(A==TEXT("coast50")){Coasting50=true;QATarget=0.;}
    if(A==TEXT("drive50"))Coasting50=false;
    if(A.StartsWith(TEXT("sky50 "))){
        TArray<FString> P; A.ParseIntoArrayWS(P);
        if(P.Num()==4){
            auto& V=U3::Get();V.Hour=FCString::Atoi(*P[1]);V.TimeMode=0; V.Weather=FCString::Atoi(*P[2]);V.Camera=FCString::Atoi(*P[3]);
        }
    }
    if(A.StartsWith(TEXT("sample "))){
        if(!OnRoad || !Ready || IsPaused)return;
        const double Time=FPlatformTime::Seconds();
        if(Sample47==0.){
            GEngine->SetMaxFPS(60.f);
            Frames50.Reset();
            Sample47=Time;Count47=Miss47=0;Previous47=Slow47=0.;
            return;
        }
        if(Time-Sample47<FCString::Atod(*A.Mid(7)))return;
        Write(QA/(TEXT("fps-")+I(Step)+TEXT(".txt")),FString::Printf(TEXT("%s|%.1f|%d|%.3f|%.2f|%.2f|%d"),*Route,RideMetres,Count47,Time-Sample47,Count47/(Time-Sample47),Slow47*1000.,Miss47));
        Write(QA/(TEXT("times-")+I(Step)+TEXT(".csv")),Frames50);
        const auto Val50=[](const TCHAR* Name) {auto* C=IConsoleManager::Get().FindConsoleVariable(Name);return C?C->GetFloat():-1.f;};
        const FIntPoint Size50=GEngine->GameViewport->Viewport->GetSizeXY();
        const auto& Style50=U3::Get();
        Write(QA/(TEXT("device-")+I(Step)+TEXT(".txt")),FString::Printf(TEXT("%s %s SM6=%d %dx%d screen=%.2f AA=%.0f cap=%.0f dynamic=%.0f GI=%.0f VSM=%.0f hour=%d sky=%d camera=%d"),
            *GRHIAdapterName,GDynamicRHI->GetName(),int32(GMaxRHIFeatureLevel>=ERHIFeatureLevel::SM6),Size50.X,Size50.Y,Val50(TEXT("r.ScreenPercentage")),Val50(TEXT("r.AntiAliasingMethod")),Val50(TEXT("t.MaxFPS")),Val50(TEXT("r.DynamicRes.OperationMode")),Val50(TEXT("r.DynamicGlobalIlluminationMethod")),Val50(TEXT("r.Shadow.Virtual.Enable")),Style50.Hour,Style50.Weather,Style50.Camera));
        Write(QA/(TEXT("quality-")+I(Step)+TEXT(".txt")),FString::Printf(TEXT("%d|%d|%d|%llu"),Style50.Profile,Style50.Texture,Style50.Screen,(unsigned long long)(GRHIGlobals.GpuInfo.DedicatedVideoMemory/(1024ull*1024ull))));
        Sample47=0.;GEngine->SetMaxFPS(30.f);
    }
    if(A.StartsWith(TEXT("take "))){
        if(!Watching || QA.IsEmpty())return;
        if(CaptureStep!=Step){
            const bool First=CaptureStep<0;
            CaptureStep=Step;
            const double T=FMath::Clamp(FCString::Atod(*A.Mid(5)),0.,FilmLength-.001);
            const bool Cut=First || FMath::Abs(T-ExportTime)>.14;
            ExportTime=T;
            NextTest=Now+(First?.85:Cut?.35:.055);
            return;
        }
        const FString Frame=FString::Printf(TEXT("garage-%04d.png"),Step);
        FScreenshotRequest::RequestScreenshot(QA/Frame,true,false);
        ++Step;NextTest=Now;return;
    }
    if(A.StartsWith(TEXT("coach "))){
        if(!OnRoad || !Ready)return;
        const auto& Run=U2::Coach();
        auto& Tr=U2Trainer::Get();
        const int32 Need=FCString::Atoi(*A.Mid(6));
        if(Need>=0 && Run.Index<Need)return;
        Write(QA/(TEXT("coach-")+I(Step)+TEXT(".txt")),FString::Printf(TEXT("%s|%d|%d|%.4f|%.6f|%d|%d|%d|%.3f|%d|%d|%d"),*Run.Plan.Id,Run.Plan.Steps.Num(),Run.Index,Run.Percent(),Run.Age,int32(Tr.Erg),Tr.Target,Run.Goal,RidePower,int32(IsPaused),Run.Intensity,Run.Extension));
    }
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
        if(A.Mid(6)!=Actual){Write(QA/TEXT("missing.txt"),A+TEXT(" got ")+Actual);RequestDrivExit();return;}
        Write(QA/(TEXT("audio-")+I(Step)+TEXT(".txt")),Actual+TEXT(" ")+I(TrackCursor)+TEXT(" ")+I(TrackBytes.Num()));
    }
    if(A==TEXT("paused") && (!OnRoad || !Ready || !IsPaused || !Yes(Data,TEXT("playing"))))return;
    if(A==TEXT("hold"))return;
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
    if(A.StartsWith(TEXT("station "))){
        Write(QA/(TEXT("km-")+I(Step)+TEXT(".txt")),Route+TEXT("|")+FString::Printf(TEXT("%.2f"),RideMetres)+TEXT("|")+I(int(RidePower)));
    }
    if(A==TEXT("road")){
        Write(QA/(TEXT("ride-")+I(Step)+TEXT(".txt")),WorldMode+TEXT(" ")+Decimal(RideMetres)+TEXT(" m ")+Decimal(RidePower)+TEXT(" W"));
    }else if(A==TEXT("route-plan")){
        if(Current!=Page::Routes || Gallery.Zoom || !Modal.IsEmpty())return;
        const Obj Course=Find(Items(Data,TEXT("routes")),Route);
        Write(QA/(TEXT("menu-")+I(Step)+TEXT(".txt")),
            Route+TEXT("|")+I(PlanningWatts())+TEXT("|")+Estimate(Course)+TEXT("|")+I(GhostMode())+TEXT("|")+I(RivalW)+
            TEXT("|")+I(Items(Course,TEXT("routeMap")).Num())+TEXT("|")+I(Items(Course,TEXT("profile")).Num()));
    }else if(A==TEXT("ride-plan")){
        if(!OnRoad || !Ready || !RideRemembered)return;
        int32 Ghost=-1,Watts=-1,Bike=-1;
        FString Id;
        FParse::Value(Args(),TEXT("-DrivRoute="),Id);
        FParse::Value(Args(),TEXT("-DrivGhost="),Ghost);
        FParse::Value(Args(),TEXT("-DrivGhostWatts="),Watts);
        FParse::Value(Args(),TEXT("-KitBike="),Bike);
        Write(QA/(TEXT("plan-")+I(Step)+TEXT(".txt")),Id+TEXT("|")+I(int(RidePower))+TEXT("|")+I(Ghost)+TEXT("|")+I(Watts)+TEXT("|")+I(Bike));
    }else if(A==TEXT("route-index")){
        if(Current!=Page::Routes || Gallery.Zoom)return;
        FString Rows=Route;
        for(const Obj& Item:RouteList())Rows+=TEXT("\n")+Txt(Item,TEXT("id"))+TEXT("|")+I(FMath::RoundToInt32(TimeOf(Item)))+TEXT("|")+AreaOf(Item);
        Write(QA/(TEXT("index-")+I(Step)+TEXT(".txt")),Rows);
        const Obj CurrentCard=Find(Items(Data,TEXT("routes")),Route);
        Write(QA/(TEXT("card-")+I(Step)+TEXT(".txt")),Route+TEXT("|")+Family(CurrentCard)+TEXT("|")+Gallery.Id+
            TEXT("|")+I(VentouxProgress())+TEXT("|")+I(Items(CurrentCard,TEXT("routeMap")).Num())+
            TEXT("|")+I(Items(CurrentCard,TEXT("profile")).Num())+TEXT("|")+I(int(Num(CurrentCard,TEXT("concrete")))));
        const auto& Trainer=U2Trainer::Get();
        Write(QA/(TEXT("filter-")+I(Step)+TEXT(".txt")),Route+TEXT("|")+I(PlanningWatts())+TEXT("|")+
            I(int(Num(Data,TEXT("watts"))))+TEXT("|")+I(Trainer.Target)+TEXT("|")+I(int(Trainer.Erg))+TEXT("|")+
            OrderValue()+TEXT("|")+I(Offset)+TEXT("|")+I(int(Gallery.Texture[0].IsValid()))+TEXT("|")+I(int(Gallery.Texture[1].IsValid())));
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
        if(!Found && Current==Page::Routes && Id.StartsWith(TEXT("route:")) && Modal.IsEmpty()){
            // Scroll a requested row through the real list. Variants require a
            // second click on a real route-card button before continuing.
            const FString WantedId=Id.Mid(6);
            const FString Main=Family(Find(Items(Data,TEXT("routes")),WantedId));
            const auto List=RouteList();
            const int32 Index=List.IndexOfByPredicate([&](const Obj& Item){return Family(Item)==Main;});
            if(Index>=0){
                const FString RowId=Txt(List[Index],TEXT("id"));
                const FString RowAction=TEXT("route:")+RowId;
                if(Index<Offset || Index>=Offset+RoutesPerPage()){
                    Scroll(Index-Offset);NextTest=Now+.18;return;
                }
                if(Route!=RowId){
                    if(const auto* Hit=Zones.FindByPredicate([&](const FZone& Z){return Z.Id==RowAction;})){
                        Mouse=FVector2f(Hit->X+2,Hit->Y+2);Act(Under());Mouse=FVector2f(-1,-1);NextTest=Now+.18;return;
                    }
                }
                Found=Zones.FindByPredicate([&](const FZone& Z){return Z.Id==TEXT("variant:")+WantedId;});
            }
        }
        if(!Found){Write(QA/TEXT("missing.txt"),Id);RequestDrivExit();return;}
        Mouse=FVector2f(Found->X+2,Found->Y+2);
        Act(Under());Mouse=FVector2f(-1,-1);
    }else if(A.StartsWith(TEXT("act ")))Act(A.Mid(4));
    else if(A.StartsWith(TEXT("input ")))for(auto Ch:A.Mid(6))Input(Ch);
    else if(A==TEXT("probe")){if(Send(TEXT("probe"),Route))PendingRide=true;}
    const FString StepLabel=A.StartsWith(TEXT("input "))?FString(TEXT("input")):A;
    Write(QA/TEXT("last.txt"),I(Step)+TEXT(" ")+StepLabel+TEXT(" ")+Toast);
    ++Step;NextTest=Now+(A.StartsWith(TEXT("click "))||A.StartsWith(TEXT("act "))?.43:.105);
}
