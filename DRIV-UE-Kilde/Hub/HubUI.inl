#include "HubCatalogue.inl"
enum class EScreen { Welcome, TrainingProfile, Home, Sensor, Routes, Groups, Garage, Journal, Stats, Career, Account, Exit, Training };
using Page=EScreen;
class SDrivLobby final : public SLeafWidget {
    bool UCOpen=false,UCTest=false,UCEdit=false;
    int32 UCBind=-1,UCLast=-1,UCRevision=-1,UCTestW=250;
    FString UCFocus,UCValue,UCMessage;
    void LoadControls();
    bool SaveControls();
    bool ControlAction(const FString& K,const FString& V);
    void ControlInput(TCHAR Ch);
    void ControlNavigate(int32 DX,int32 DY);
    void ControlSelect();
    void ControlSignal(uint32 Raw,uint32 Taps);
    void ControlPoll();
    bool ControlKey(const FKey& Key,bool IsRepeatKey);
    void ControlFocus(FInk& D)const;
    void PaintControls(FInk& D)const;
    Obj Data;
    FRouteGallery Gallery;
    TStrongObjectPtr<UTexture2D> Wordmark;
    FSlateBrush Tempo;
    void LoadWordmark(){
        TArray<uint8> Pixels;
        const FString File=FPaths::ProjectContentDir()/TEXT("Rides/Tempo.bgra");
        if(!FFileHelper::LoadFileToArray(Pixels,*File) || Pixels.Num()!=840*178*4)return;
        Wordmark.Reset(UTexture2D::CreateTransient(840,178,PF_B8G8R8A8));
        if(!Wordmark.IsValid() || !Wordmark->GetPlatformData())return;
        FTexture2DMipMap& Level=Wordmark->GetPlatformData()->Mips[0];
        void* Dest=Level.BulkData.Lock(LOCK_READ_WRITE);
        FMemory::Memcpy(Dest,Pixels.GetData(),Pixels.Num());
        Level.BulkData.Unlock();
        Wordmark->Filter=TF_Bilinear;
        Wordmark->UpdateResource();
        Tempo.SetResourceObject(Wordmark.Get());
        Tempo.DrawAs=ESlateBrushDrawType::Image;
    }
    mutable TArray<FZone> Zones;
    FVector2f Mouse=FVector2f(-1,-1);
    FString Pressed, Watt=TEXT("250"), Route=TEXT("tryvann"), Field, Entry, Toast, LastNotice, Filter, SelectedRide, Modal, Pin;
    TMap<FString,FString> RegionRoute;
    FString LastAction,ActionValue, LastFinished;
    FString LocalUser;
    TCHAR LocalPassword[128]={};
    int32 SecretLength=0;
    bool UseCode=false;
    bool HasLocal()const{
#if PLATFORM_WINDOWS
        return Current==Page::Welcome && Yes(Data,TEXT("standalone")) && Yes(Data,TEXT("localAvailable"));
#else
        return false;
#endif
    }
    void ClearPassword(){ClearInput(LocalPassword,sizeof(LocalPassword));SecretLength=0;}
    int Rpe=0, StatsPage=0, DiarySource=0; FString Product;
    int Offset=0, Category=0, Metric=0, GroupDelay=5, GroupCapacity=12, Mode=0, GearOffset=0, JournalOffset=0;
    bool Gravel=false;
    FString OpenCourse;
    int RoutesPerPage() const {return 7;}
    bool OsloOptions=false;
    int Sky=0,Season=0,Outing=0,Origin=0;
    bool Drone=true;
    bool FrRace=true,FrNight=false,FrSteady=false;
    int FrWarmup=0,FrWarmupW=160;
    TArray<FString> Favorites, Recent;
    FString PendingSetup;
    Obj LastSetup;
    int Rival=-1, RivalW=350, PlanW=-1;
    bool AwaitDevice=false, RideRemembered=false;
    FString HomeRoute()const;
    int BikeIndex()const;
    bool PersonalTimesOnly()const{return FrenchRoad(Find(Items(Data,TEXT("routes")),Route));}
    int GhostMode()const{return Rival<0 || (Rival==5 && PersonalTimesOnly())?0:Rival;}
    FString RivalName(int Choice)const;
    void ReadRoutePrefs();
    void WriteRoutePrefs();
    void RememberRide();
    void UpdateRecent();
    void Recall(bool Recover);
    void ContinueSetup();
    void SelectCourse(const FString& Id);
    void PaintRival(FInk& D)const;
    void PaintRecovery(FInk& D,bool Expanded)const;
    void PaintMap(FInk& D,const Obj& O,float X,float Y,float W,float H,bool Large)const;
    int PlanningWatts()const;
    FString Estimate(const Obj& O)const;
    bool IsOslo()const{
        return Route==TEXT("tryvann") || Route==TEXT("sorkedalen") || Route==TEXT("maridalen") || Route==TEXT("ring3") || Route==TEXT("oslo-3-kings") || Route==TEXT("oslo-spesial") || Route==TEXT("enebakk") || Route==TEXT("dawn-patrol");
    }
    FString ExtraOptions()const{
        if(FrenchRoad(Find(Items(Data,TEXT("routes")),Route))){
            // A recovery must continue at its saved metre. A preview has no
            // training clock and must not wait for an indoor warm-up.
            const int IndoorSeconds=CanWarmUpIndoors(Route) && !Yes(Data,TEXT("preview")) &&
                !Txt(Data,TEXT("rideArgs")).Contains(TEXT("-DrivResume"))?FrWarmup:0;
            const bool Night=FrNight && AreaOf(Find(Items(Data,TEXT("routes")),Route))==TEXT("paris");
            const int WeatherCode[]={0,3,5,1};
            return FString::Printf(TEXT(" -CityEvent=0 -CityWeather=%d -CitySeason=%d -CityDrone=%d -FrRace=%d -FrNight=%d -FrSteady=%d -FrWarmup=%d -FrWarmupW=%d -U3Weather=%d -U3Hour=5 -U3Clock=0"),
                Sky,Season,int(Drone),int(FrRace),int(Night),int(FrSteady),IndoorSeconds,FrWarmupW,WeatherCode[FMath::Clamp(Sky,0,3)])+(Sky==0?TEXT(" -DrivDusk"):TEXT(""));
        }
        if(NorwayExtension(Route))return FString::Printf(TEXT(" -CityEvent=0 -CityWeather=%d -CitySeason=%d -CityDrone=%d"),Sky,Season,int(Drone))+(Sky==0?TEXT(" -DrivDusk"):TEXT(""));
        if(!IsOslo())return Route==TEXT("ghettodromen")?FString():FString(TEXT(" -DrivDusk"));
        const bool Solo=Route==TEXT("enebakk");
        // Dry rides hold the same low evening sun. Dawn Patrol has its own sunrise.
        const bool Evening=Sky==0 && Route!=TEXT("dawn-patrol") && (Solo || Outing!=1);
        return FString::Printf(TEXT(" -CityEvent=%d -CityWeather=%d -CitySeason=%d -CityOrigin=%d -CityDrone=%d"),
            Solo?0:Outing,Sky,Season,Origin,int(Drone))+
            (Evening?TEXT(" -DrivDusk"):TEXT(""));
    }
#include "HubFilter.inl"
    bool Keep=false, PendingRide=false, ResetText=false, Seen=false, AutoFocus=true, Authorizing=false;
    bool FullFilm=false, SkipFilm=false, Watching=false;
    // A private event per launch. Only signal after Slate draws the actual
    // menu with a service response. A failed login must expose the sign-in UI.
    mutable int32 LaunchFrames=0;
    void ReportMenu()const{
#if PLATFORM_WINDOWS
        if(LaunchFrames>=2 || !(Yes(Data,TEXT("ready")) || Yes(Data,TEXT("login")) || Bad))return;
        if(++LaunchFrames!=2)return;
        const FString Token=FPlatformMisc::GetEnvironmentVariable(TEXT("DRIV_MENU_TICKET"));
        FGuid Id;
        if(FGuid::ParseExact(Token,EGuidFormats::Digits,Id)){
            const FString Channel=TEXT("Local\\DRIV.Menu.")+Token;
            if(auto Handle=::OpenEventW(EVENT_MODIFY_STATE,0,*Channel)){
                ::SetEvent(Handle);
                ::CloseHandle(Handle);
            }
        }
#endif
    }
    // Frame-accurate, UI-free movie export is available in offscreen QA only.
    double ExportTime=-1.;
    int32 CaptureStep=-1;
    double FilmStart=0., LoadStart=0.;
    void StartFilm(bool OnlyFilm){
        Watching=OnlyFilm;
        FullFilm=OnlyFilm;SkipFilm=false;
        ClockOffset=0.;FilmTime=ClipTime=0.;
        FilmStart=FPlatformTime::Seconds();
        ToastUntil=0.;Pressed.Empty();
    }
    Page Current=Page::Welcome, Previous=Page::Home;
    double Next=0., StartTime=0., ToastUntil=0., GoalYaw=0., FrameTime=0.;
    FDateTime Stamp;
    TArray<FString> QAPlan;
    int32 Step=0;
    double NextTest=0;
    bool Bad=false;
    void Note(const FString& S,bool Error=false){
        Toast=S;Bad=Error;ToastUntil=FPlatformTime::Seconds()+(Error?8.:4.5);
    }
    static bool Wearable(const Obj& Item){
        const FString Key=Txt(Item,TEXT("id"));
        return Key.StartsWith(TEXT("avatar:")) || Key.StartsWith(TEXT("set:")) ||
            (Key.Len()>2 && Key[0]>='0' && Key[0]<='7' && Key[1]==':');
    }
    static bool ModelledCircuit(const FString& Id){
        return Id==TEXT("calpecosta") || Id==TEXT("calpevall") || Id==TEXT("calperates") || Id==TEXT("hamar-gasbu") || Id==TEXT("hamar-tangen") || Id==TEXT("torrox-frigiliana") ||
               Id==TEXT("torrox-competa") || Id==TEXT("torrox-gran-vuelta");
    }
    static bool FixedAsphalt(const FString& Id){
        return ModelledCircuit(Id) || Id==TEXT("sorkedalen") || Id==TEXT("enebakk") || Id==TEXT("dawn-patrol") || Id==TEXT("maridalen") || Id==TEXT("ring3") || Id==TEXT("oslo-3-kings") || Id==TEXT("oslo-spesial");
    }
    static bool BelgianLoop(const FString& Id){
        return Id==TEXT("rvvblue") || Id==TEXT("rvvyellow") || Id==TEXT("rvvred");
    }
    static Col LoopColour(const FString& Id){
        return Id==TEXT("rvvyellow")?Col(1.f,.68f,.025f):Id==TEXT("rvvred")?Col(1.f,.075f,.065f):Col(.04f,.34f,1.f);
    }
    static bool CanChooseSurface(const FString& Id){
        return !Id.StartsWith(TEXT("fr-")) && !NorwayExtension(Id) && !Id.StartsWith(TEXT("custom-")) && Id!=TEXT("ghettodromen") && Id!=TEXT("kopparen") && !FixedAsphalt(Id) && !BelgianLoop(Id);
    }
    FString CourseRequest(const FString& Id) const {
        return Gravel && CanChooseSurface(Id) ? Id+TEXT("|gravel") : Id;
    }
    void IPC(){
        if(Closed)return;
        const FString Cmd=Root/TEXT("command.json"), Status=Root/TEXT("state.json");
        auto& Files=IFileManager::Get();
        const FDateTime Changed=Files.GetTimeStamp(*Status);
        // The service publishes a command result before removing command.json. Read the
        // acknowledgement first, even when two writes share a filesystem timestamp.
        const bool AwaitAck=!LastAction.IsEmpty();
        if((AwaitAck?!Files.FileExists(*Cmd):Changed!=Stamp) && Files.FileSize(*Status)>0){
            Obj State;
            auto Parser=TJsonReaderFactory<>::Create(Read(Status));
            if(FJsonSerializer::Deserialize(Parser,State) && State.IsValid()){
                Stamp=Changed;
                Refresh(State);
            }
        }
        if(!Service.IsValid()||!FPlatformProcess::IsProcRunning(Service)){
            if(OnRoad)Leave(true);
            if(!Bad || ToastUntil<FPlatformTime::Seconds()){
                FString Problem=Txt(Data,TEXT("error"));
                Note(Problem.IsEmpty()?TEXT("Testtjenesten stoppet. Lukk andre Brostein-vinduer og start på nytt."):Problem,true);
            }
            if(PendingRide || WaitingForImport || Watching)Reveal();
            Watching=Authorizing=false;
            Outbox.Reset();
            return;
        }
        if(Outbox.Num() && LastAction.IsEmpty() && !Files.FileExists(*Cmd)){
            auto M=Outbox[0];
            Obj Packet=MakeShared<FJsonObject>();
            Packet->SetStringField(TEXT("action"),M.Kind);Packet->SetStringField(TEXT("value"),M.Value);
            FString Body;
            auto Writer=TJsonWriterFactory<>::Create(&Body);
            FJsonSerializer::Serialize(Packet.ToSharedRef(),Writer);
            FString Tmp=Root/TEXT("pending.txt");
            if(Write(Tmp,Body) && Files.Move(*Cmd,*Tmp,false,false,false,true)){
                LastAction=M.Kind;ActionValue=(M.Kind==TEXT("login")||M.Kind==TEXT("localLogin"))?FString():M.Value;
                Outbox.RemoveAt(0);
            }
        }
    }
    void Reveal(){
        PendingRide=WaitingForImport=false;
        FilmTime=-1.;AutoFocus=true;
    }
    void Refresh(const Obj& State){
        const bool WasIn=Yes(Data,TEXT("login")),In=Yes(State,TEXT("login"));
        const bool WasRiding=Yes(Data,TEXT("riding"));
        const bool PreviouslyLocal=HasLocal();
        Data=State;
        if(In!=WasIn){
            const FString Prefs=Txt(Data,TEXT("routePrefs"));
            U2::LoadProfile(In&&!Yes(Data,TEXT("guest"))&&FPaths::GetCleanFilename(Prefs)==TEXT("routes-v1.json")?FPaths::GetPath(Prefs):FString());
            U2ProfileTab=U2Slot=0;
            ResetWorkouts(U2::ProfileDir());
            LoadControls();
        }
        const FString Error=Txt(Data,TEXT("error"));
        const FString Message=Error.IsEmpty()?Txt(Data,TEXT("message")):Error;
        if(Message.Len() && (Message!=LastNotice || !LastAction.IsEmpty()))Note(Message,!Error.IsEmpty());
        LastNotice=Message;
        if(In || !Error.IsEmpty())Authorizing=false;
        if(!In){
            Favorites.Reset();Recent.Reset();Collection.Empty();LastSetup.Reset();PendingSetup.Empty();
            DiarySource=0;AwaitDevice=false;PlanW=Rival=-1;RivalW=350;
            if(WasIn){Reveal();Current=Page::Welcome;ResetText=false;Keep=false;Pin.Empty();Modal.Empty();Category=0;GearOffset=0;JournalOffset=0;Mode=0;Gravel=false;Watt=TEXT("250");Route=TEXT("tryvann");Region=TEXT("Norge");}
            if(!Seen || WasIn || PreviouslyLocal!=HasLocal()){
                Seen=true; UseCode=false; ClearPassword(); Pin.Empty();
                LocalUser=HasLocal()?Txt(Data,TEXT("localUser")).Left(64):FString();
                Field=HasLocal()?(LocalUser.IsEmpty()?TEXT("username"):TEXT("password")):TEXT("pin");
            }
            if(WasIn){Filter.Empty();SelectedRide.Empty();Product.Empty();Entry.Empty();LastFinished.Empty();Toast.Empty();ToastUntil=0.;Outbox.Reset();Parameters.Empty();FilmKit.Empty();Rpe=0;}
        }else if(!WasIn){
            ResetRouteOrder();RegionRoute.Empty();OsloOptions=false;Outing=0;Origin=0;Sky=0;Season=0;Drone=true;
            FrRace=true;FrNight=false;FrSteady=false;FrWarmup=0;FrWarmupW=160;
            ReadRoutePrefs();UpdateRecent();
            Pin.Empty();Keep=false;ClearPassword();LocalUser.Empty();
            Route=LastPick.IsEmpty()?Txt(Data,TEXT("route"),TEXT("tryvann")):LastPick;
            if(Route==TEXT("oslo-free") || !Find(Items(Data,TEXT("routes")),Route).IsValid())Route=TEXT("tryvann");
            Region=CountryOf(Find(Items(Data,TEXT("routes")),Route));SelectCourse(Route);
            if(Txt(Data,TEXT("resumeRoute")).IsEmpty() && !OpenCourse.IsEmpty() && Find(Items(Data,TEXT("routes")),OpenCourse).IsValid()){
                SelectCourse(OpenCourse);Region=CountryOf(Find(Items(Data,TEXT("routes")),Route));OsloOptions=false;RevealRoute(true);SavedOffset=Offset;
                if(FParse::Param(FCommandLine::Get(),TEXT("DrivQuick")) && Txt(LastSetup,TEXT("route"))==Route){
                    Go(Page::Home);Recall(false);
                }else Go((Txt(Data,TEXT("mode"))==TEXT("manual")||Yes(Data,TEXT("live")))?Page::Routes:Page::Home);
            }else Go(Page::Home);
            OpenCourse.Empty();
        }
        FString Look=In?Txt(Data,TEXT("appearance")):TEXT(" -DrivPersona=0 -RiderHeight=175 -RiderBuild=1 -KitBike=0");
        if(!Look.IsEmpty() && Look!=KitString){KitString=Look;ChangeKit=true;}
        if(Yes(Data,TEXT("riding"))){
            PendingRide=true;
            if(!WasRiding && !OnRoad && !WaitingForImport && !Txt(Data,TEXT("rideArgs")).IsEmpty()){
                const FString Course=Txt(Data,TEXT("route"),Route);
                Parameters=Txt(Data,TEXT("rideArgs"))+ExtraOptions()+
                    (Yes(Data,TEXT("guest"))?TEXT(" -DrivGuest"):TEXT(""))+TEXT(" -DrivRoute=")+Course+
                    TEXT(" -DrivGhost=")+I(Yes(Data,TEXT("preview"))?0:GhostMode())+TEXT(" -DrivGhostWatts=")+I(RivalW);
                // The local 5A bridge is opt-in for exactly one course and process.
                const FString RoomRoute=FPlatformMisc::GetEnvironmentVariable(TEXT("DRIV_5A_ROUTE"));
                const FString PortText=FPlatformMisc::GetEnvironmentVariable(TEXT("DRIV_5A_UDP"));
                if(!Yes(Data,TEXT("preview")) && (Course==TEXT("tryvann") || Course==TEXT("kongsveien") || Course==TEXT("calperates")) &&
                   RoomRoute==Course && !Parameters.Contains(TEXT("-DrivResume")) && PortText.IsNumeric() && PortText.Len()<=5 && !Parameters.Contains(TEXT("-DrivGroupPort="))){
                    const int32 GroupPort=FCString::Atoi(*PortText);
                    if(GroupPort>=1024 && GroupPort<=65535)
                        Parameters+=FString::Printf(TEXT(" -DrivGroupPort=%d -DrivPrivate5A"),GroupPort);
                }
                // The service adds -DrivResume only after validating a checkpoint.
                const FString World=Txt(Data,TEXT("world"));
                WorldMode=World==TEXT("DRIV-Kongsveien")?TEXT("KongDrivGameMode"):TEXT("DrivGameMode");
                Preload(World);
            }
        }else if(WasRiding || WaitingForImport){
            Reveal();UpdateRecent();
            FString Completed=Txt(Data,TEXT("finished"));
            if(!Completed.IsEmpty() && Completed!=LastFinished){
                LastFinished=Completed;OpenRide(Completed);
            }else Go(Page::Routes);
            if(!Error.IsEmpty() || (Completed.IsEmpty() && !Message.IsEmpty()))Note(Message,!Error.IsEmpty());
        }else if(!Error.IsEmpty() && PendingRide){Reveal();}
        if(!Error.IsEmpty()){PendingSetup.Empty();AwaitDevice=false;}
        if(In && Error.IsEmpty() && LastAction==TEXT("saveInterrupted")){
            UpdateRecent();Modal.Empty();Go(Page::Journal);DiarySource=JournalOffset=0;
        }
        if(Error.IsEmpty() && In && LastAction==TEXT("manual") && PendingSetup.IsEmpty() && Txt(Data,TEXT("mode"))==TEXT("manual"))Go(Page::Routes);
        LastAction.Empty();
    }
    void Go(Page Target){
        if(Target!=Page::Sensor){AwaitDevice=false;PendingSetup.Empty();}
        if(Current==Page::Routes)SavedOffset=Offset;
        if(Current!=Target){Previous=Current;Category=GearOffset=0;}
        Current=Target;Field.Empty();Modal.Empty();Offset=0;ToastUntil=0.;
        if(Target==Page::Routes){Offset=SavedOffset;Scroll(0);}
        if(Target==Page::Groups)Send(TEXT("groups"));
        if(Target==Page::Garage){GarageAngle=1.58;Lens=0;}
    }
    void OpenRide(const FString& Id){
        if(!Send(TEXT("stats"),Id))return;
        SelectedRide=Id;Metric=0;StatsPage=0;Go(Page::Stats);
    }
    void Camera(double Dt){
        bool Work=Current==Page::Garage;
        double W=FMath::Clamp(Dt*7.,0.,1.);
        double Target=Work?GarageAngle:(Current==Page::Home||Current==Page::Sensor?2.45:.58);
        double Delta=FMath::UnwindRadians(Target-CameraYaw);
        CameraYaw+=Delta*W;
        Zoom+=((Work?(Lens==1?183.:Lens==2?123.:-100.):Current==Page::Welcome?4.: -35.)-Zoom)*W;
        Bias+=((Work?.21:Current==Page::Welcome?.19:.205)-Bias)*W;
        Vertical+=((Work?(Lens==1?52.:Lens==2?-31.:0.):0.)-Vertical)*W;
    }
    void Scroll(int Steps);
    void Act(FString Id);
    void Input(TCHAR Ch);
    void Enter();
    void Paint(FInk& D)const;
    void PaintHome(FInk& D)const;
    void PaintDevices(FInk& D)const;
    void PaintRoutes(FInk& D)const;
    void PaintGroups(FInk& D)const;
    void PaintKit(FInk& D)const;
    void PaintStats(FInk& D)const;
    void PaintHistory(FInk& D)const;
    void PaintCareer(FInk& D)const;
    void PaintAccount(FInk& D)const;
    int U2ProfileTab=0,U2Slot=0;
    void PaintU2Profile(FInk& D)const;
    bool ActU2Profile(const FString& K,const FString& V);
    void Test(double Now);
    FString Under()const{
        for(int i=Zones.Num()-1;i>=0;--i) if(Zones[i].Contains(Mouse))return Zones[i].Id;
        return FString();
    }
    void MoveCursor(const FGeometry& G,const FPointerEvent& E){
        FVector2f P(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
        FVector2f WH(G.GetLocalSize());
        float Scale=FMath::Max(.01f,FMath::Min(WH.X/1440.f,WH.Y/810.f));
        Mouse=(P-WH*.5f)/Scale+FVector2f(720,405);
    }
#include "U2Workout.inl"
public:
    SLATE_BEGIN_ARGS(SDrivLobby){} SLATE_END_ARGS()
    void Construct(const FArguments&){
        LoadWordmark();
        StartTime=FPlatformTime::Seconds();
        if(FParse::Value(FCommandLine::Get(),TEXT("-DrivSelect="),OpenCourse)){}
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivFreeOslo")))OpenCourse=TEXT("tryvann");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivHamarGasbu")))OpenCourse=TEXT("hamar-gasbu");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivHamarTangen")))OpenCourse=TEXT("hamar-tangen");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivTorroxFrigiliana")))OpenCourse=TEXT("torrox-frigiliana");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivTorroxCompeta")))OpenCourse=TEXT("torrox-competa");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivTorroxGranVuelta")))OpenCourse=TEXT("torrox-gran-vuelta");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivCalpeCosta")))OpenCourse=TEXT("calpecosta");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivCalpeVall")))OpenCourse=TEXT("calpevall");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivCalpeRates")))OpenCourse=TEXT("calperates");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivRvvBlue")))OpenCourse=TEXT("rvvblue");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivRvvYellow")))OpenCourse=TEXT("rvvyellow");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivRvvRed")))OpenCourse=TEXT("rvvred");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivEnebakk")))OpenCourse=TEXT("enebakk");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivSorkedalen")))OpenCourse=TEXT("sorkedalen");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivMaridalen")))OpenCourse=TEXT("maridalen");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivDawnPatrol")))OpenCourse=TEXT("dawn-patrol");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivRing3")))OpenCourse=TEXT("ring3");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivOslo3Kings")))OpenCourse=TEXT("oslo-3-kings");
        else if(FParse::Param(FCommandLine::Get(),TEXT("DrivOsloSpesial")))OpenCourse=TEXT("oslo-spesial");
        if(FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))FParse::Value(FCommandLine::Get(),TEXT("DrivHubTest="),QA,false);
        Root=FPaths::Combine(FPlatformProcess::UserTempDir(),TEXT("DrivHub"),FGuid::NewGuid().ToString(EGuidFormats::Digits));
        if(!QA.IsEmpty()){
            Root=QA;
            Read(QA/TEXT("plan.txt")).ParseIntoArrayLines(QAPlan,true);
            Write(Root/TEXT("qa.local"),TEXT("1"));
            NextTest=StartTime+2.;
        }
        IFileManager::Get().MakeDirectory(*Root,true);
        Write(Root/TEXT("parent.pid"),FString::FromInt(FPlatformProcess::GetCurrentProcessId()));
        FString Dir=FPaths::ConvertRelativePathToFull(FPlatformProcess::BaseDir(),TEXT("../../../../../Service"));
        FPaths::CollapseRelativeDirectories(Dir);
        const FString Path=Dir/TEXT("Service.exe");
        if(FPaths::FileExists(Path)){
            Service=FPlatformProcess::CreateProc(*Path,*(TEXT("\"")+Root+TEXT("\"")),false,true,true,nullptr,0,*Dir,nullptr);
        }
        if(!QA.IsEmpty())Write(QA/TEXT("info.txt"),Path+TEXT("\n")+Root);
        SetCanTick(true);ForceVolatile(true);
        if(GEngine)GEngine->SetMaxFPS(QA.IsEmpty()?45.f:30.f);
    }
    virtual ~SDrivLobby()override{ClearPassword();}
    virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(1200,675);}
    virtual bool SupportsKeyboardFocus()const override{return true;}
    #include "HubCommands.inl"
    void Pump(){
        const double Now=FPlatformTime::Seconds();
        if(Closed || PumpShutdown())return;
        if(OnRoad){
            if(Ready && !RideRemembered && RideMetres>0. && Yes(Data,TEXT("playing")) && !Yes(Data,TEXT("preview")))RememberRide();
            if(Ready && !Leaving)Entered();
            if(!Ready && Now-LoadStart>65.)Leave(true);
            if(Leaving){Travel(false);return;}
        }else if(FilmTime>=0.){
            FilmTime=ExportTime>=0.?ExportTime:Now-FilmStart+ClockOffset;
            ClipTime=FullFilm?FilmTime:FMath::Fmod(FilmTime,FilmLength);
            if(Watching){
                if(FilmTime>=FilmLength || SkipFilm){Watching=false;FilmTime=-1.;}
            }else if(PendingRide && !WaitingForImport && !Parameters.IsEmpty() && Preparing.IsValid() &&
                     Preparing.IsReady() && (SkipFilm || !FullFilm || FilmTime>=FilmLength)){
                Prepared=Preparing.Consume();FilmTime=-1.;LoadStart=Now;
                Travel(true);return;
            }
        }
        if(Now>=Next){
            Next=Now+(OnRoad?.16:.08);IPC();
            ControlPoll();
            if(!OnRoad && !PendingSetup.IsEmpty() && !AwaitDevice && !Outbox.Num() && LastAction.IsEmpty()
               && !IFileManager::Get().FileExists(*(Root/TEXT("command.json"))))ContinueSetup();
            if(!QA.IsEmpty())Test(Now);
        }
        if(AutoFocus && !OnRoad && !Returning && FSlateApplication::IsInitialized()){
            FSlateApplication::Get().SetKeyboardFocus(AsShared(),EFocusCause::SetDirectly);
            AutoFocus=false;
        }
    }
    virtual void Tick(const FGeometry&,const double,const float Dt)override{
        if((Current==Page::Routes || Current==Page::Home) && !OnRoad){
            const FString Id=Current==Page::Routes?Route:HomeRoute();
            const Obj Choice=Find(Items(Data,TEXT("routes")),Id);
            const FString FamilyKey=Choice?Family(Choice):RouteFamily(Id);
            Gallery.Select(Choice && FrenchRoad(Choice)?Id:FamilyKey,FamilyKey);
        }
        Camera(Dt);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& List,int32 L,const FWidgetStyle&,bool)const override{
        FInk D(Geo,List,L,Mouse,Zones);
        if(Tempo.GetResourceObject()) D.Mark=&Tempo;
        if(UCOpen)PaintControls(D);else Paint(D);
        ControlFocus(D);
        ReportMenu();
        return D.Layer;
    }
    virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E)override{
        UCFocus.Empty();MoveCursor(G,E);return FReply::Handled();
    }
    virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)override{
        MoveCursor(G,E);
        if(E.GetEffectingButton()==EKeys::LeftMouseButton) Pressed=Under();
        return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);
    }
    virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)override{
        MoveCursor(G,E);const FString Id=Under();
        if(E.GetEffectingButton()==EKeys::LeftMouseButton && Id==Pressed && !Id.IsEmpty()) Act(Id);
        else if(!UCOpen && E.GetEffectingButton()==EKeys::LeftMouseButton && Current==Page::Training && Modal.IsEmpty())DropWorkout(Pressed,Id);
        Pressed.Empty();
        return FReply::Handled();
    }
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent& E)override{
        if(!UCOpen && !Gallery.Zoom){Scroll(E.GetWheelDelta()>0?-1:1);}return FReply::Handled();
    }
    virtual FReply OnKeyChar(const FGeometry&,const FCharacterEvent& E)override{
        if(E.GetCharacter()>=32)Input(E.GetCharacter());
        return FReply::Handled();
    }
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E)override{
        auto K=E.GetKey();
        if(ControlKey(K,E.IsRepeat()))return FReply::Handled();
        if(K==EKeys::F8 || (K==EKeys::M && Current==Page::Routes && Field.IsEmpty())){
            if(!E.IsRepeat())AudioChange(K==EKeys::F8);
            return FReply::Handled();
        }
        if(Gallery.Zoom && Current==Page::Routes){
            if(K==EKeys::Escape || K==EKeys::Enter)Gallery.Zoom=0;
            if(K==EKeys::Left || K==EKeys::Right)Gallery.Zoom=3-Gallery.Zoom;
            return FReply::Handled();
        }
        if(HasLocal() && !UseCode && Modal.IsEmpty() && !Authorizing){
            if(K==EKeys::Tab){
                if(!E.IsRepeat())Act(Field==TEXT("username")?TEXT("password"):TEXT("username"));
                return FReply::Handled();
            }
            if(K==EKeys::A && E.IsControlDown()){ResetText=true;return FReply::Handled();}
        }
        if(K==EKeys::V && E.IsControlDown() && Current==Page::Welcome && Modal.IsEmpty()){
            Act(TEXT("paste"));return FReply::Handled();
        }
        if(FilmTime>=0. && (K==EKeys::Escape || K==EKeys::Enter || K==EKeys::SpaceBar)){
            Act(TEXT("skip"));return FReply::Handled();
        }
        if(Current==Page::Routes && !PendingRide && !Watching){
            if(K==EKeys::F && E.IsControlDown() && Modal.IsEmpty()){Act(TEXT("search"));return FReply::Handled();}
            if(Field==TEXT("query") && Modal.IsEmpty()){
                if(K==EKeys::Escape || K==EKeys::Enter){Field.Empty();return FReply::Handled();}
                if(K==EKeys::A && E.IsControlDown()){ResetText=true;return FReply::Handled();}
                if(K==EKeys::V && E.IsControlDown()){
                    FString Text;FPlatformApplicationMisc::ClipboardPaste(Text);
                    for(TCHAR Ch:Text.Left(64))if(Ch>=32)Input(Ch);
                    return FReply::Handled();
                }
            }
            if(K==EKeys::Tab){
                const int NumZones=Zones.Num();
                if(NumZones){
                    const int32 Here=Zones.IndexOfByPredicate([this](const FZone& Z){return Z.Id==UCFocus;});
                    const int32 NextIndex=(Here+NumZones+(E.IsShiftDown()?-1:1))%NumZones;
                    UCFocus=Zones[NextIndex].Id;
                    if(Field==TEXT("query"))Field.Empty();
                }
                return FReply::Handled();
            }
            if(K==EKeys::Enter && !UCFocus.IsEmpty() && !E.IsRepeat()){
                if(Zones.ContainsByPredicate([this](const FZone& Z){return Z.Id==UCFocus;})){
                    const FString Focused=UCFocus;UCFocus.Empty();Act(Focused);return FReply::Handled();
                }
                UCFocus.Empty();
            }
            if(Modal.IsEmpty() && (K==EKeys::Up || K==EKeys::Down || K==EKeys::PageUp || K==EKeys::PageDown || K==EKeys::Home || K==EKeys::End)){
                UCFocus.Empty();Field.Empty();
                StepRoute(K==EKeys::Up?-1:K==EKeys::Down?1:K==EKeys::PageUp?-RoutesPerPage():K==EKeys::PageDown?RoutesPerPage():K==EKeys::Home?-100000:100000);
                return FReply::Handled();
            }
        }
        if(K==EKeys::Escape)Act(TEXT("back"));
        if(K==EKeys::BackSpace)Input(8);
        if(K==EKeys::Enter && !E.IsRepeat())Enter();
        if(K==EKeys::Up||K==EKeys::Down)Scroll(K==EKeys::Up?-1:1);
        if(K==EKeys::F11)Act(TEXT("size"));
        if(Current==Page::Garage && (K==EKeys::Left || K==EKeys::Right))GarageAngle+=K==EKeys::Left?-.25:.25;
        return FReply::Handled();
    }
};
#include "U2Controls.inl"
#include "HubSelection.inl"
#include "HubInput.inl"
#include "HubRoutePrefs.inl"
#include "HubPlanner.inl"
#include "U2WorkoutDraw.inl"
#include "HubMain.inl"
#include "HubRides.inl"
#include "HubKit.inl"
#include "U2Profile.inl"
#include "HubRecords.inl"
