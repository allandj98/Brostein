bool SDrivLobby::FilterAction(const FString& K,const FString& V){
    if(Field==TEXT("query") && K!=TEXT("search")){
        Field.Empty();ResetText=false;if(K==TEXT("back"))return true;
    }
    const auto& All=Items(Data,TEXT("routes"));
    if(K==TEXT("favorite")){
        const Obj Item=Find(All,V.IsEmpty()?Route:V);
        if(!Item || Family(Item)==TEXT("oslo-free"))return true;
        const FString Key=Family(Item);
        if(!Favorites.Remove(Key))Favorites.Add(Key);
        WriteRoutePrefs();
        if(Collection==TEXT("favorites"))RevealRoute();
        return true;
    }
    if(K==TEXT("filter") && (V==TEXT("favorites") || V==TEXT("recent"))){
        if(V==TEXT("recent"))UpdateRecent();
        ClearFilters();Collection=V;RecentOrder={};OsloOptions=false;
        Go(Page::Routes);Offset=0;
        const auto List=RouteList();
        if(SelectionIndex(List)<0 && !List.IsEmpty())SelectCourse(Txt(List[0],TEXT("id")));
        return true;
    }
    if(Current!=Page::Routes || Gallery.Zoom)return false;
    if(K==TEXT("search")){
        Field=TEXT("query");ResetText=true;UCFocus.Empty();return true;
    }
    if(K==TEXT("clearsearch")){Query.Empty();RevealRoute(true);return true;}
    if(K==TEXT("countries") || K==TEXT("filters") || K==TEXT("areas")){
        Modal=K;UCFocus.Empty();FilterPage=0;return true;
    }
    if(K==TEXT("areapage")){
        FilterPage=FMath::Max(0,FilterPage+FCString::Atoi(*V));return true;
    }
    if(K==TEXT("countryshift")){
        CountryScroll=FMath::Clamp(CountryScroll+FCString::Atoi(*V),0,FMath::Max(0,Countries().Num()-4));return true;
    }
    if(K==TEXT("fr") && FrenchRoad(Find(All,Route))){
        if(V==TEXT("race"))FrRace=true;
        if(V==TEXT("training"))FrRace=false;
        if(V==TEXT("night"))FrNight=!FrNight;
        if(V==TEXT("steady"))FrSteady=!FrSteady;
        if(CanWarmUpIndoors(Route)){
            if(V==TEXT("off") || V==TEXT("15") || V==TEXT("20")){
                FrWarmup=V==TEXT("15")?900:V==TEXT("20")?1200:0;
                TimeMemo.Reset();
                if(!FitsTime(Find(All,Route))){
                    Minutes=0;ClosestFirst=false;
                    Note(English()?TEXT("Warm-up added. Time limit cleared."):TEXT("Oppvarming lagt til. Tidsfilteret er fjernet."));
                }
                RevealRoute();
            }
            if(V==TEXT("lower"))FrWarmupW=FMath::Max(50,FrWarmupW-10);
            if(V==TEXT("higher"))FrWarmupW=FMath::Min(450,FrWarmupW+10);
        }
        return true;
    }
    if(K==TEXT("area")){
        Area=V;Modal.Empty();OsloOptions=false;Offset=0;
        const auto List=RouteList();
        if(!Minutes && !ExtraFilters() && SelectionIndex(List)<0 && !List.IsEmpty())SelectCourse(Txt(List[0],TEXT("id")));
        return true;
    }
    if(K==TEXT("resetfilters")){
        ClearFilters();Modal.Empty();Offset=0;return true;
    }
    if(K==TEXT("limit")){
        const int N=FCString::Atoi(*V);
        if(N==0 || N==60 || N==90 || N==120 || N==150 || N==180){
            Minutes=N;Offset=0;
            if(!N)ClosestFirst=false;
        }
        return true;
    }
    if(K==TEXT("kind") || K==TEXT("surfacefilter") || K==TEXT("flag")){
        if(K==TEXT("kind"))RideKind=RideKind==V?FString():V;
        if(K==TEXT("surfacefilter"))Surface=Surface==V?FString():V;
        if(K==TEXT("flag")){
            if(V==TEXT("paved"))PavedOnly=!PavedOnly;
            if(V==TEXT("stone"))HasStones=!HasStones;
            if(V==TEXT("unfinished")){Unfinished=!Unfinished;CompletedOnly=false;}
            if(V==TEXT("completed")){CompletedOnly=!CompletedOnly;Unfinished=false;}
            if(V==TEXT("downloaded"))Downloaded=!Downloaded;
        }
        Offset=0;return true;
    }
    if(K==TEXT("sort")){
        if(Collection==TEXT("recent")){
            Note(English()?TEXT("Recent rides are shown newest first."):TEXT("Nylige turer vises med siste tur først."));return true;
        }
        if(V!=TEXT("title") && V!=TEXT("length") && V!=TEXT("ascent") && V!=TEXT("done") && V!=TEXT("time") && V!=TEXT("near"))return true;
        // Closest time is temporary. Toggling it off restores the rider's
        // sort order and never saves a duration-dependent order in the profile.
        if(V==TEXT("near")){ClosestFirst=Minutes && !ClosestFirst;Offset=0;return true;}
        ClosestFirst=false;
        auto& Order=Collection==TEXT("recent")?RecentOrder:CountryOrder;
        if(Order.Key==V)Order.Descending=!Order.Descending;
        else Order={V,V==TEXT("done") || V==TEXT("length")};
        if(Collection!=TEXT("recent") && V!=TEXT("near"))WriteRoutePrefs();
        Offset=0;return true;
    }
    if(K==TEXT("region")){
        if(!V.IsEmpty() && !Countries().Contains(V))return true;
        if(Collection.IsEmpty() && CountryOf(Find(All,Route))==Region)RegionRoute.Add(Region,Route);
        ClearFilters();Collection.Empty();Region=V;Modal.Empty();OsloOptions=false;
        const auto List=RouteList();
        if(SelectionIndex(List)<0 && !List.IsEmpty()){
            const FString Saved=RegionRoute.FindRef(V);
            const auto* Existing=List.FindByPredicate([&](const Obj& Item){return Txt(Item,TEXT("id"))==Saved;});
            SelectCourse(Txt(Existing?*Existing:List[0],TEXT("id")));
        }
        Offset=0;return true;
    }
    if(K==TEXT("route") || K==TEXT("variant")){
        const Obj Item=Find(All,V);
        if(!Item || (K==TEXT("variant") && Family(Item)!=Family(Find(All,Route))))return true;
        if(K==TEXT("variant") && !FitsTime(Item)){
            Minutes=0;ClosestFirst=false;
            Note(English()?TEXT("Longer option selected. Time limit cleared."):TEXT("Lengre variant valgt. Tidsfilteret er fjernet."));
        }
        SelectCourse(V);RevealRoute();return true;
    }
    return false;
}

void SDrivLobby::PaintFilters(FInk& D)const{
    const bool En=English();
    const bool CountriesTab=Modal==TEXT("countries");
    D.Block(240,112,960,595,1.f);
    D.RawLabel(284,167,CountriesTab?(En?TEXT("Country"):TEXT("Land")):
        Modal==TEXT("areas")?(En?TEXT("Area"):TEXT("Område")):(En?TEXT("More filters"):TEXT("Flere filtre")),32,Paper,2);
    D.RawButton(1027,144,126,44,En?TEXT("Close"):TEXT("Lukk"),TEXT("back"),0,17);
    if(CountriesTab || Modal==TEXT("areas")){
        TArray<FString> Names;
        Names.Add(FString());
        const auto List=RouteList(true);
        TMap<FString,int32> Counts;
        if(CountriesTab)Names.Append(Countries());
        else{
            for(const Obj& Course:List)++Counts.FindOrAdd(AreaOf(Course));
            for(const TCHAR* Key:{TEXT("oslo"),TEXT("troll"),TEXT("geir"),TEXT("hamar"),TEXT("sirdal"),TEXT("fosen"),TEXT("calpe"),TEXT("torrox"),TEXT("flanders"),TEXT("paris"),TEXT("roubaix"),TEXT("azur"),TEXT("ventoux"),TEXT("oisans"),TEXT("galibier")})
                if(Counts.Contains(Key))Names.Add(Key);
            for(const Obj& Course:List)Names.AddUnique(AreaOf(Course));
        }
        const int32 LastPage=(Names.Num()-1)/16;
        const int32 PageNumber=FMath::Min(LastPage,FilterPage);
        if(LastPage>0){
            D.RawButton(712,144,57,44,TEXT("‹"),PageNumber>0?TEXT("areapage:-1"):TEXT(""),0,24);
            D.RawLabel(839,166,I(PageNumber+1)+TEXT(" / ")+I(LastPage+1),17,Paper,1,104,1);
            D.RawButton(911,144,57,44,TEXT("›"),PageNumber<LastPage?TEXT("areapage:1"):TEXT(""),0,24);
        }
        for(int32 J=0;J<16 && Names.IsValidIndex(16*PageNumber+J);++J){
            const FString& Key=Names[16*PageNumber+J];
            const FString Label=CountriesTab?(Key.IsEmpty()?FString(En?TEXT("All"):TEXT("Alle")):Translate(Key)):
                AreaTitle(Key)+TEXT("  (")+I(Key.IsEmpty()?List.Num():Counts.FindRef(Key))+TEXT(")");
            D.RawButton(284+(J%2)*443,212+(J/2)*59,426,49,Label,
                FString(CountriesTab?TEXT("region:"):TEXT("area:"))+Key,
                (CountriesTab?Region:Area)==Key?1:0,18);
        }
        return;
    }
    D.RawLabel(284,226,En?TEXT("Ride type"):TEXT("Type tur"),20,Paper,1);
    const TCHAR* Categories[]={TEXT(""),TEXT("crit"),TEXT("climb"),TEXT("long"),TEXT("loop"),TEXT("tt"),TEXT("track"),TEXT("classic")};
    for(int32 J=0;J<8;++J)
        D.RawButton(284+109*J,253,102,44,TripName(Categories[J]),FString(TEXT("kind:"))+Categories[J],RideKind==Categories[J]?1:0,16);
    D.RawLabel(284,337,En?TEXT("Surface"):TEXT("Underlag"),20,Paper,1);
    const TCHAR* Surfaces[]={TEXT(""),TEXT("paved"),TEXT("stone"),TEXT("gravel"),TEXT("track")};
    for(int32 J=0;J<5;++J)
        D.RawButton(284+175*J,363,167,44,TripName(Surfaces[J]),FString(TEXT("surfacefilter:"))+Surfaces[J],Surface==Surfaces[J]?1:0,17);
    auto Flag=[&](int32 J,const TCHAR* Key,const TCHAR* Label,bool Selected){
        const float X=284+293*(J%3),Y=442+61*(J/3);
        const bool Over=D.Hit(X,Y,281,50,FString(TEXT("flag:"))+Key);
        D.Box(X,Y,281,50,Selected?Op(Blue,.14f):Over?Line:Panel,10);
        D.Box(X+14,Y+14,22,22,Selected?Mint:Line,6);
        if(Selected)D.TickMark(X+25,Y+25,Ink);
        D.RawLabel(X+50,Y+25,Label,18,Selected?Mint:Paper,1,219);
    };
    Flag(0,TEXT("paved"),En?TEXT("Asphalt only"):TEXT("Kun asfalt"),PavedOnly);
    Flag(1,TEXT("stone"),En?TEXT("Includes cobbles"):TEXT("Inneholder brostein"),HasStones);
    Flag(2,TEXT("unfinished"),En?TEXT("Not completed"):TEXT("Ikke fullført"),Unfinished);
    Flag(3,TEXT("downloaded"),En?TEXT("Downloaded"):TEXT("Lastet ned"),Downloaded);
    Flag(4,TEXT("completed"),En?TEXT("Completed"):TEXT("Fullført"),CompletedOnly);
    D.Seg(284,584,1153,584,Line);
    D.RawButton(284,610,282,58,En?TEXT("Reset filters"):TEXT("Nullstill filtre"),TEXT("resetfilters"),0,19);
    D.RawButton(588,610,565,58,FString(En?TEXT("Show "):TEXT("Vis "))+I(RouteList().Num())+(En?TEXT(" routes"):TEXT(" ruter")),TEXT("back"),1,21);
}

