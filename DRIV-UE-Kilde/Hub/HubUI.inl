enum class EScreen { Welcome, Home, Sensor, Routes, Groups, Garage, Journal, Stats, Career, Account, Exit };
using Page=EScreen;
class SDrivLobby final : public SLeafWidget {
    Obj Data;
    FRouteGallery Gallery;
    mutable TArray<FZone> Zones;
    FVector2f Mouse=FVector2f(-1,-1);
    FString Pressed, Watt=TEXT("250"), Route=TEXT("tryvann"), Field, Entry, Toast, LastNotice, Filter, SelectedRide, Modal, Pin;
    FString Region=TEXT("Norge"),LastAction,ActionValue, LastFinished;
    int Rpe=0, StatsPage=0; FString Product;
    int Offset=0, Category=0, Metric=0, GroupDelay=5, GroupCapacity=12, Mode=0, GearOffset=0, JournalOffset=0;
    bool Gravel=false;
    FString OpenCourse;
    int RoutesPerPage() const {return 15;}
    bool OsloOptions=false;
    int Sky=3,Season=0,Outing=0,Pace=0,Origin=0;
    bool Drone=true, ShowGhost=true, Riders=true;
    bool IsOslo()const{
        return Route==TEXT("tryvann") || Route==TEXT("sorkedalen") || Route==TEXT("maridalen") || Route==TEXT("ring3") || Route==TEXT("oslo-3-kings") || Route==TEXT("oslo-spesial") || Route==TEXT("enebakk") || Route==TEXT("dawn-patrol");
    }
    FString ExtraOptions()const{
        if(!IsOslo())return FString();
        const bool Solo=Route==TEXT("enebakk");
        return FString::Printf(TEXT(" -CityEvent=%d -CityPace=%d -CityWeather=%d -CitySeason=%d -CityOrigin=%d -CityDrone=%d -CityGhost=%d -CityRiders=%d"),
            Solo?0:Outing,Solo?0:Pace,Sky,Season,Origin,int(Drone),int(!Solo && ShowGhost),int(!Solo && (Riders || Outing>0)));
    }
    FString RouteSort;
    bool ReverseSort=false;
    TArray<Obj> RouteList()const{
        TArray<Obj> List;
        for(const auto& It:Items(Data,TEXT("routes"))){
            const Obj O=It->AsObject();
            if(Txt(O,TEXT("region"))==Region)List.Add(O);
        }
        // Sort a view of the original catalogue. Equal values keep their
        // original order, even when switching from another sort criterion.
        if(!RouteSort.IsEmpty()){
            const bool Completion=RouteSort==TEXT("done");
            const bool Descending=Completion!=ReverseSort;
            auto Value=[this,Completion](const Obj& O){
                return Completion?double(Yes(O,TEXT("done"))):Num(O,*RouteSort);
            };
            List.StableSort([&](const Obj& A,const Obj& B){
                return Descending?Value(A)>Value(B):Value(A)<Value(B);
            });
        }
        return List;
    }
    void RevealRoute(){
        const auto List=RouteList();
        const int32 Limit=RoutesPerPage();
        const int32 Selected=List.IndexOfByPredicate([this](const Obj& O){return Txt(O,TEXT("id"))==Route;});
        Offset=FMath::Min((FMath::Max(0,Selected)/Limit)*Limit,FMath::Max(0,List.Num()-Limit));
    }
    bool Keep=false, PendingRide=false, ResetText=false, Seen=false, AutoFocus=true, Authorizing=false;
    bool FullFilm=false, SkipFilm=false, Watching=false;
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
    static bool FixedAsphalt(const FString& Id){
        return Id==TEXT("sorkedalen") || Id==TEXT("enebakk") || Id==TEXT("dawn-patrol") || Id==TEXT("maridalen") || Id==TEXT("ring3") || Id==TEXT("oslo-3-kings") || Id==TEXT("oslo-spesial");
    }
    static bool CanChooseSurface(const FString& Id){
        return Id!=TEXT("ghettodromen") && Id!=TEXT("kopparen") && !FixedAsphalt(Id);
    }
    FString CourseRequest(const FString& Id) const {
        return Gravel && CanChooseSurface(Id) ? Id+TEXT("|gravel") : Id;
    }
    void IPC(){
        if(Closed)return;
        const FString Cmd=Root/TEXT("command.json"), Status=Root/TEXT("state.json");
        auto& Files=IFileManager::Get();
        const FDateTime Changed=Files.GetTimeStamp(*Status);
        if(Changed!=Stamp && Files.FileSize(*Status)>0){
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
                Note(Problem.IsEmpty()?TEXT("Testtjenesten stoppet. Lukk andre DRIV-vinduer og start på nytt."):Problem,true);
            }
            if(PendingRide || WaitingForImport || Watching)Reveal();
            Watching=Authorizing=false;
            Outbox.Reset();
            return;
        }
        if(Outbox.Num() && !Files.FileExists(*Cmd)){
            auto M=Outbox[0];
            Obj Packet=MakeShared<FJsonObject>();
            Packet->SetStringField(TEXT("action"),M.Kind);Packet->SetStringField(TEXT("value"),M.Value);
            FString Body;
            auto Writer=TJsonWriterFactory<>::Create(&Body);
            FJsonSerializer::Serialize(Packet.ToSharedRef(),Writer);
            FString Tmp=Root/TEXT("pending.txt");
            if(Write(Tmp,Body) && Files.Move(*Cmd,*Tmp,false,false,false,true)){
                LastAction=M.Kind;ActionValue=M.Kind==TEXT("login")?FString():M.Value;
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
        Data=State;
        const FString Error=Txt(Data,TEXT("error"));
        const FString Message=Error.IsEmpty()?Txt(Data,TEXT("message")):Error;
        if(Message.Len() && (Message!=LastNotice || !LastAction.IsEmpty()))Note(Message,!Error.IsEmpty());
        LastNotice=Message;
        if(In || !Error.IsEmpty())Authorizing=false;
        if(!In){
            if(WasIn){Reveal();Current=Page::Welcome;ResetText=false;Keep=false;Pin.Empty();Modal.Empty();Category=0;GearOffset=0;JournalOffset=0;Mode=0;Gravel=false;Watt=TEXT("250");Route=TEXT("tryvann");Region=TEXT("Norge");}
            if(!Seen || WasIn){Seen=true; Field=TEXT("pin");}
            if(WasIn){Filter.Empty();SelectedRide.Empty();Product.Empty();Entry.Empty();LastFinished.Empty();Toast.Empty();ToastUntil=0.;Outbox.Reset();Parameters.Empty();FilmKit.Empty();Rpe=0;}
        }else if(!WasIn){
            RouteSort.Empty();ReverseSort=false;OsloOptions=false;Outing=0;Origin=0;Sky=3;Season=Pace=0;Drone=Riders=ShowGhost=true;
            Pin.Empty();Keep=false;
            Route=Txt(Data,TEXT("route"),TEXT("tryvann"));
            if(Route==TEXT("oslo-free") || !Find(Items(Data,TEXT("routes")),Route).IsValid())Route=TEXT("tryvann");
            Region=Txt(Find(Items(Data,TEXT("routes")),Route),TEXT("region"),TEXT("Norge"));
            if(!OpenCourse.IsEmpty() && Find(Items(Data,TEXT("routes")),OpenCourse).IsValid()){
                Route=OpenCourse; Region=TEXT("Norge"); OsloOptions=false;
                Go(Page::Routes);
            }else Go(Page::Home);
            OpenCourse.Empty();
        }
        FString Look=In?Txt(Data,TEXT("appearance")):TEXT(" -DrivPersona=0 -RiderHeight=175 -RiderBuild=1 -KitBike=0");
        if(!Look.IsEmpty() && Look!=KitString){KitString=Look;ChangeKit=true;}
        if(Yes(Data,TEXT("riding"))){
            PendingRide=true;
            if(!WasRiding && !OnRoad && !WaitingForImport && !Txt(Data,TEXT("rideArgs")).IsEmpty()){
                Parameters=Txt(Data,TEXT("rideArgs"))+ExtraOptions();
                const FString World=Txt(Data,TEXT("world"));
                WorldMode=World==TEXT("DRIV-Kongsveien")?TEXT("KongDrivGameMode"):TEXT("DrivGameMode");
                Preload(World);
            }
        }else if(WasRiding || WaitingForImport){
            Reveal();
            FString Completed=Txt(Data,TEXT("finished"));
            if(!Completed.IsEmpty() && Completed!=LastFinished){
                LastFinished=Completed;OpenRide(Completed);
            }else Go(Page::Routes);
            if(!Error.IsEmpty() || (Completed.IsEmpty() && !Message.IsEmpty()))Note(Message,!Error.IsEmpty());
        }else if(!Error.IsEmpty() && PendingRide){Reveal();}
        if(Error.IsEmpty() && In && LastAction==TEXT("manual") && Txt(Data,TEXT("mode"))==TEXT("manual"))Go(Page::Routes);
        LastAction.Empty();
    }
    void Go(Page Target){
        if(Current!=Target){Previous=Current;Category=GearOffset=0;}
        Current=Target;Field.Empty();Modal.Empty();Offset=0;ToastUntil=0.;
        if(Target==Page::Routes)RevealRoute();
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
public:
    SLATE_BEGIN_ARGS(SDrivLobby){} SLATE_END_ARGS()
    void Construct(const FArguments&){
        StartTime=FPlatformTime::Seconds();
        if(FParse::Param(FCommandLine::Get(),TEXT("DrivFreeOslo")))OpenCourse=TEXT("tryvann");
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
        if(GEngine)GEngine->SetMaxFPS(45.f);
    }
    virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(1200,675);}
    virtual bool SupportsKeyboardFocus()const override{return true;}
    #include "HubCommands.inl"
    void Pump(){
        const double Now=FPlatformTime::Seconds();
        if(Closed)return;
        if(OnRoad){
            if(Ready && !Leaving)Entered();
            if(!Ready && Now-LoadStart>65.)Leave(true);
            if(Leaving){Travel(false);return;}
        }else if(FilmTime>=0.){
            FilmTime=Now-FilmStart+ClockOffset;
            // A brief edit for quick starts. The garage and "Se hele filmen"
            // play all six sequences at their natural speed.
            ClipTime=FullFilm?FilmTime:FilmTime<1.65?FilmTime:FilmTime<2.75?14.30+FilmTime-1.65:17.+FilmTime-2.75;
            if(Watching){
                if(FilmTime>=FilmLength || SkipFilm){Watching=false;FilmTime=-1.;}
            }else if(PendingRide && !WaitingForImport && !Parameters.IsEmpty() && Preparing.IsValid() &&
                     Preparing.IsReady() && (SkipFilm || FilmTime>=(FullFilm?FilmLength:4.))){
                Prepared=Preparing.Consume();FilmTime=-1.;LoadStart=Now;
                Travel(true);return;
            }
        }
        if(Now>=Next){
            Next=Now+(OnRoad?.16:.08);IPC();
            if(!QA.IsEmpty())Test(Now);
        }
        if(AutoFocus && !OnRoad && !Returning && FSlateApplication::IsInitialized()){
            FSlateApplication::Get().SetKeyboardFocus(AsShared(),EFocusCause::SetDirectly);
            AutoFocus=false;
        }
    }
    virtual void Tick(const FGeometry&,const double,const float Dt)override{
        if(Current==Page::Routes && !OnRoad)Gallery.Select(Route);
        Camera(Dt);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& List,int32 L,const FWidgetStyle&,bool)const override{
        FInk D(Geo,List,L,Mouse,Zones);
        Paint(D);
        return D.Layer;
    }
    virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E)override{
        MoveCursor(G,E);return FReply::Handled();
    }
    virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)override{
        MoveCursor(G,E);
        if(E.GetEffectingButton()==EKeys::LeftMouseButton) Pressed=Under();
        return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);
    }
    virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)override{
        MoveCursor(G,E);const FString Id=Under();
        if(E.GetEffectingButton()==EKeys::LeftMouseButton && Id==Pressed && !Id.IsEmpty()) Act(Id);
        Pressed.Empty();
        return FReply::Handled();
    }
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent& E)override{
        if(!Gallery.Zoom){Scroll(E.GetWheelDelta()>0?-1:1);}return FReply::Handled();
    }
    virtual FReply OnKeyChar(const FGeometry&,const FCharacterEvent& E)override{
        if(E.GetCharacter()>=32)Input(E.GetCharacter());
        return FReply::Handled();
    }
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E)override{
        auto K=E.GetKey();
        if(K==EKeys::F8 || (K==EKeys::M && Current==Page::Routes && Field.IsEmpty())){
            if(!E.IsRepeat())AudioChange(K==EKeys::F8);
            return FReply::Handled();
        }
        if(Gallery.Zoom && Current==Page::Routes){
            if(K==EKeys::Escape || K==EKeys::Enter)Gallery.Zoom=0;
            if(K==EKeys::Left || K==EKeys::Right)Gallery.Zoom=3-Gallery.Zoom;
            return FReply::Handled();
        }
        if(K==EKeys::V && E.IsControlDown() && Current==Page::Welcome && Modal.IsEmpty()){
            Act(TEXT("paste"));return FReply::Handled();
        }
        if(FilmTime>=0. && (K==EKeys::Escape || K==EKeys::Enter || K==EKeys::SpaceBar)){
            Act(TEXT("skip"));return FReply::Handled();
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
#include "HubInput.inl"
#include "HubMain.inl"
#include "HubRides.inl"
#include "HubKit.inl"
#include "HubRecords.inl"
