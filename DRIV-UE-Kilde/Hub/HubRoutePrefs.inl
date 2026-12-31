// Only the signed-in rider's service-provided folder is used. Guest choices
// remain in memory until logout. The diary owns the list of actual rides.
FString SDrivLobby::HomeRoute()const{
    const FString Interrupted=Txt(Data,TEXT("resumeRoute"));
    return !Interrupted.IsEmpty()?Interrupted:Txt(LastSetup,TEXT("route"),Route);
}

int SDrivLobby::BikeIndex()const{
    for(const auto& It:Items(Data,TEXT("equipment"))){
        const Obj O=It->AsObject();
        const FString Id=Txt(O,TEXT("id"));
        if(Yes(O,TEXT("active")) && Id.StartsWith(TEXT("0:")))return FMath::Clamp(FCString::Atoi(*Id.Mid(2)),0,2);
    }
    return 0;
}

void SDrivLobby::ReadRoutePrefs(){
    Favorites.Reset();LastSetup.Reset();
    const FString Path=Txt(Data,TEXT("routePrefs"));
    if(Yes(Data,TEXT("guest")) || FPaths::GetCleanFilename(Path)!=TEXT("routes-v1.json"))return;
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if(Size<=0 || Size>65536)return;
    Obj Saved;
    auto Reader=TJsonReaderFactory<>::Create(Read(Path));
    if(!FJsonSerializer::Deserialize(Reader,Saved) || !Saved || Num(Saved,TEXT("version"))!=1.)return;
    const Arr& Courses=Items(Data,TEXT("routes"));
    for(const Val& V:Items(Saved,TEXT("favorites"))){
        FString Id;
        if(V && V->TryGetString(Id) && Id!=TEXT("oslo-free") && Find(Courses,Id))Favorites.AddUnique(Family(Find(Courses,Id)));
    }
    const FString Order=Txt(Saved,TEXT("routeOrder"));
    if(!Order.IsEmpty())RestoreOrder(Order);
    for(const Val& V:Items(Saved,TEXT("variants"))){
        FString Id;
        if(V && V->TryGetString(Id)){
            const Obj Item=Find(Courses,Id);
            if(Item && Family(Item)!=Id)Variants.Add(Family(Item),Id);
        }
    }
    const FString Selected=Txt(Saved,TEXT("selected"));
    if(Selected!=TEXT("oslo-free") && Find(Courses,Selected))LastPick=Selected;
    Obj Setup=Child(Saved,TEXT("last"));
    const FString Key=Txt(Setup,TEXT("route"));
    if(Setup && Key!=TEXT("oslo-free") && Find(Courses,Key))LastSetup=Setup;
}

void SDrivLobby::WriteRoutePrefs(){
    if(!Yes(Data,TEXT("login")) || Yes(Data,TEXT("guest")))return;
    const FString Path=Txt(Data,TEXT("routePrefs"));
    if(FPaths::GetCleanFilename(Path)!=TEXT("routes-v1.json"))return;
    Obj Saved=MakeShared<FJsonObject>();
    Arr Keys;
    for(const FString& Key:Favorites)Keys.Add(MakeShared<FJsonValueString>(Key));
    Saved->SetArrayField(TEXT("favorites"),Keys);
    Saved->SetNumberField(TEXT("version"),1);
    Saved->SetStringField(TEXT("routeOrder"),OrderValue());
    Saved->SetStringField(TEXT("selected"),Route);
    Arr Chosen;
    for(const auto& KV:Variants)Chosen.Add(MakeShared<FJsonValueString>(KV.Value));
    Saved->SetArrayField(TEXT("variants"),Chosen);
    if(LastSetup)Saved->SetObjectField(TEXT("last"),LastSetup);
    FString Body;
    auto Writer=TJsonWriterFactory<>::Create(&Body);
    const FString Tmp=Path+TEXT(".tmp");
    if(!FJsonSerializer::Serialize(Saved.ToSharedRef(),Writer) || !Write(Tmp,Body) ||
       !IFileManager::Get().Move(*Path,*Tmp,true,false,false,true))
        Note(English()?TEXT("Could not save route settings."):TEXT("Kunne ikke lagre rutevalgene."),true);
}

void SDrivLobby::UpdateRecent(){
    Recent.Reset();RecentChoices.Reset();
    const Arr& Courses=Items(Data,TEXT("routes"));
    for(const Val& V:Items(Data,TEXT("diary"))){
        const Obj Row=V->AsObject();
        FString Id=Txt(Row,TEXT("route"));
        // Older tour IDs consist of the course ID, an underscore and a GUID.
        if(Id.IsEmpty()){FString Rest;Txt(Row,TEXT("id")).Split(TEXT("_"),&Id,&Rest);}
        const Obj Course=Find(Courses,Id);
        if(Id!=TEXT("oslo-free") && Course && !Recent.Contains(Family(Course))){
            Recent.Add(Family(Course));RecentChoices.Add(Family(Course),Id);
        }
        if(Recent.Num()>=10)break;
    }
}

void SDrivLobby::RememberRide(){
    RideRemembered=true;
    const FString Id=Txt(Data,TEXT("route"));
    if(!Find(Items(Data,TEXT("routes")),Id) || Id==TEXT("oslo-free") || Parameters.Contains(TEXT("-DrivGroupPort=")))return;
    LastSetup=MakeShared<FJsonObject>();
    LastSetup->SetStringField(TEXT("route"),Id);
    LastSetup->SetBoolField(TEXT("manual"),Txt(Data,TEXT("mode"))==TEXT("manual"));
    LastSetup->SetNumberField(TEXT("watts"),Num(Data,TEXT("watts"),250.));
    LastSetup->SetNumberField(TEXT("bike"),BikeIndex());
    LastSetup->SetNumberField(TEXT("grade"),Num(Data,TEXT("grade"),100.));
    LastSetup->SetBoolField(TEXT("gravel"),Gravel && CanChooseSurface(Id));
    LastSetup->SetNumberField(TEXT("rival"),GhostMode());
    LastSetup->SetNumberField(TEXT("rivalW"),RivalW);
    LastSetup->SetNumberField(TEXT("planW"),PlanningWatts());
    LastSetup->SetNumberField(TEXT("sky"),Sky);
    LastSetup->SetNumberField(TEXT("season"),Season);
    LastSetup->SetNumberField(TEXT("event"),Outing);
    LastSetup->SetNumberField(TEXT("origin"),Origin);
    LastSetup->SetBoolField(TEXT("drone"),Drone);
    if(FrenchRoad(Find(Items(Data,TEXT("routes")),Id))){
        LastSetup->SetBoolField(TEXT("frRace"),FrRace);
        LastSetup->SetBoolField(TEXT("frNight"),FrNight);
        LastSetup->SetBoolField(TEXT("frSteady"),FrSteady);
        LastSetup->SetNumberField(TEXT("frWarmup"),CanWarmUpIndoors(Id)?FrWarmup:0);
        LastSetup->SetNumberField(TEXT("frWarmupW"),FrWarmupW);
    }
    WriteRoutePrefs();
}

void SDrivLobby::SelectCourse(const FString& Id){
    const Obj Course=Find(Items(Data,TEXT("routes")),Id);
    if(!Course || Id==TEXT("oslo-free"))return;
    if(Route!=Id){Rival=-1;Outing=0;}
    Route=Id;OsloOptions=false;
    const FString Main=Family(Course);
    if(Collection==TEXT("recent"))RecentChoices.Add(Main,Id);
    if(Id==Main)Variants.Remove(Main);else Variants.Add(Main,Id);
    if(LastPick!=Route){LastPick=Route;WriteRoutePrefs();}
}

// Restoring a trainer ride must never start a manual test or the other way round.
// The actual launch waits for the service's acknowledgement of every change.
void SDrivLobby::Recall(bool Recover){
    const FString Id=Recover?Txt(Data,TEXT("resumeRoute")):Txt(LastSetup,TEXT("route"));
    const Obj Course=Find(Items(Data,TEXT("routes")),Id);
    if(!Course || !Yes(Course,TEXT("installed"))){
        Note(English()?TEXT("Route files are unavailable."):TEXT("Rutefilene er utilgjengelige."),true);return;
    }
    Modal.Empty();Field.Empty();ClearFilters();Collection.Empty();Region=CountryOf(Course);SelectCourse(Id);RevealRoute(true);SavedOffset=Offset;
    const Obj Setup=Txt(LastSetup,TEXT("route"))==Route?LastSetup:Obj();
    auto Pick=[&](const TCHAR* Key,int Fallback,int Min,int Max){
        return int(FMath::Clamp(Num(Setup,Key,Fallback),double(Min),double(Max)));
    };
    const bool Manual=Recover?Yes(Data,TEXT("resumeManual")):Yes(Setup,TEXT("manual"));
    Mode=Manual?1:0;
    Watt=I(Recover?int(FMath::Clamp(Num(Data,TEXT("resumeWatts"),250.),0.,1800.)):Pick(TEXT("watts"),250,0,1800));
    PlanW=Pick(TEXT("planW"),-1,-1,1800);
    Gravel=CanChooseSurface(Id) && (Recover?Yes(Data,TEXT("resumeGravel")):Yes(Setup,TEXT("gravel")));
    Rival=Pick(TEXT("rival"),-1,-1,5);RivalW=Pick(TEXT("rivalW"),350,1,1800);
    Sky=Pick(TEXT("sky"),0,0,3);Season=Pick(TEXT("season"),0,0,3);
    Origin=Pick(TEXT("origin"),0,0,5);
    Outing=Pick(TEXT("event"),0,0,4);Drone=!Setup || Yes(Setup,TEXT("drone"));
    if(FrenchRoad(Course)){
        FrRace=!Setup || !Setup->HasField(TEXT("frRace")) || Yes(Setup,TEXT("frRace"));
        FrNight=Yes(Setup,TEXT("frNight"));FrSteady=Yes(Setup,TEXT("frSteady"));
        FrWarmupW=Pick(TEXT("frWarmupW"),160,50,450);
        const int Sec=Pick(TEXT("frWarmup"),0,0,1200);
        FrWarmup=(Sec==900 || Sec==1200)?Sec:0;
        TimeMemo.Reset();
    }
    const int Bike=Pick(TEXT("bike"),BikeIndex(),0,2);
    const int LegacyGrade=Pick(TEXT("grade"),100,0,100);
    const int Grade=LegacyGrade==50?100:LegacyGrade;
    if(!Manual && LegacyGrade==50 && (U2::ProfileDir().IsEmpty() ||
       !IFileManager::Get().FileExists(*(U2::ProfileDir()/TEXT("controls-v2.txt")))))
        U2Trainer::Get().Difficulty=50;
    PendingSetup=Recover?TEXT("resume"):TEXT("quick");AwaitDevice=false;
    if(Bike!=BikeIndex())Send(TEXT("equip"),TEXT("0:")+I(Bike));
    if(Manual){
        if(Txt(Data,TEXT("mode"))!=TEXT("manual") || Watt!=I(int(Num(Data,TEXT("watts")))))Send(TEXT("manual"),Watt);
    }else{
        if((Grade==0 || Grade==50 || Grade==100) && Grade!=int(Num(Data,TEXT("grade"))))Send(TEXT("grade"),I(Grade));
        if(!Yes(Data,TEXT("live"))){
            Go(Page::Sensor);AwaitDevice=true;
            Send(Txt(Data,TEXT("mode"))==TEXT("bluetooth")?TEXT("scan"):TEXT("bluetooth"));
        }
    }
}

void SDrivLobby::ContinueSetup(){
    if(PendingSetup.IsEmpty())return;
    const bool Restore=PendingSetup==TEXT("resume");
    const bool ReadyForRide=Mode?(Txt(Data,TEXT("mode"))==TEXT("manual") && Watt==I(int(Num(Data,TEXT("watts"))))):
        (Txt(Data,TEXT("mode"))==TEXT("bluetooth") && Yes(Data,TEXT("live")));
    if(!QA.IsEmpty())Write(QA/TEXT("setup.txt"),PendingSetup+TEXT("|")+Route+TEXT("|")+Watt+TEXT("|")+I(Mode)+TEXT("|")+Txt(Data,TEXT("mode"))+TEXT("|")+I(int(Num(Data,TEXT("watts"))))+TEXT("|")+I(BikeIndex())+TEXT("|")+I(ReadyForRide));
    if(!ReadyForRide || (Restore && Route!=Txt(Data,TEXT("resumeRoute")))){
        PendingSetup.Empty();AwaitDevice=false;
        Note(English()?TEXT("Check your ride settings before starting."):TEXT("Sjekk oppsettet før du starter turen."),true);return;
    }
    Send(PendingSetup,Restore?FString():CourseRequest(Route));
    PendingSetup.Empty();AwaitDevice=false;
}
