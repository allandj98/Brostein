void SDrivLobby::PaintSelector(FInk& D,const TArray<Obj>& List)const{
    const bool En=English();
    auto Country=[&](float X,float W,const TCHAR* Key){
        D.RawButton(X,105,W,44,Key[0]?Translate(Key):FString(En?TEXT("All"):TEXT("Alle")),FString(TEXT("region:"))+Key,
            Collection.IsEmpty() && Region==Key?1:0,17);
    };
    const auto Nations=Countries();
    const bool Scrollable=Nations.Num()>4;
    const int32 StartAt=FMath::Clamp(CountryScroll,0,FMath::Max(0,Nations.Num()-4));
    Country(53,67,TEXT(""));
    const float CountryWidth=(Scrollable?349.f:423.f)/FMath::Clamp(Nations.Num(),1,4);
    if(Scrollable){
        D.RawButton(126,105,31,44,TEXT("‹"),StartAt?TEXT("countryshift:-1"):TEXT(""),0,22);
        D.RawButton(514,105,31,44,TEXT("›"),StartAt+4<Nations.Num()?TEXT("countryshift:1"):TEXT(""),0,22);
    }
    for(int32 J=0;J<4 && Nations.IsValidIndex(J+StartAt);++J)
        Country((Scrollable?163.f:126.f)+CountryWidth*J,CountryWidth-6.f,*Nations[J+StartAt]);
    D.RawButton(549,105,136,44,En?TEXT("Favorites"):TEXT("Favoritter"),TEXT("filter:favorites"),Collection==TEXT("favorites")?1:0,17);
    D.RawButton(691,105,148,44,En?TEXT("Recent rides"):TEXT("Nylig kjørt"),TEXT("filter:recent"),Collection==TEXT("recent")?1:0,17);
    D.RawButton(852,105,94,44,En?TEXT("Bike"):TEXT("Sykkel"),TEXT("bikes"),2,17);
    D.RawButton(952,105,125,44,En?TEXT("Outfit"):TEXT("Sykkeltøy"),TEXT("outfit"),2,17);
    const bool Options=IsOslo()||NorwayExtension(Route)||FrenchRoad(Find(Items(Data,TEXT("routes")),Route));
    if(Options)D.RawButton(1084,105,128,44,OsloOptions?(En?TEXT("Overview"):TEXT("Oversikt")):(En?TEXT("Options"):TEXT("Turvalg")),TEXT("oslo"),OsloOptions?1:0,17);
    const FString Source=CanRide(Data)?(Yes(Data,TEXT("live"))?FString(TEXT("Bluetooth")):I(int(Num(Data,TEXT("watts"))))+TEXT(" W")):
        (En?FString(TEXT("Power source")):FString(TEXT("Syklemodus")));
    D.RawButton(Options?1219:1084,105,Options?169:304,44,Source,TEXT("home"),0,17);
    D.Block(53,166,577,578);
    const bool Editing=Field==TEXT("query");
    const bool OverSearch=D.Hit(68,181,206,41,TEXT("search"));
    D.Box(68,181,206,41,Editing?Blue:OverSearch?Muted:Line,10);
    D.Box(69,182,204,39,Panel,9);
    D.RawLabel(81,202,Query.IsEmpty()&&!Editing?(En?TEXT("Search   Ctrl+F"):TEXT("Søk   Ctrl+F")):
        (Query.Right(19)+(Editing?TEXT("|"):TEXT(""))),17,Query.IsEmpty()?Muted:Paper,0,158);
    if(!Query.IsEmpty())D.RawButton(239,185,31,32,TEXT("×"),TEXT("clearsearch"),0,19);
    const auto AllInFolder=RouteList(true);
    int32 CountInArea=0;
    for(const Obj& Course:AllInFolder)if(Area.IsEmpty() || AreaOf(Course)==Area)++CountInArea;
    D.RawButton(281,181,226,41,AreaTitle(Area)+TEXT("  (")+I(CountInArea)+TEXT(")"),TEXT("areas"),Area.IsEmpty()?0:2,16);
    D.RawButton(514,181,101,41,En?TEXT("Reset"):TEXT("Nullstill"),TEXT("resetfilters"),0,16);
    const auto Places=FolderAreas(AllInFolder);
    if(!Places.IsEmpty()){
        const int32 Count=FMath::Min(7,Places.Num()+1);
        const bool HasMore=Places.Num()>=Count;
        const auto& Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const auto Font=FCoreStyle::GetDefaultFontStyle(FName(TEXT("Bold")),12);
        FString Labels[7];
        float Widths[7],Total=0;
        for(int32 J=0;J<Count;++J){
            Labels[J]=HasMore && J==Count-1?FString(En?TEXT("More…"):TEXT("Flere…")):
                AreaLabel(J?Places[J-1]:FString());
            Widths[J]=Metrics->Measure(Labels[J],Font).X+20.f;
            Total+=Widths[J];
        }
        float X=68.f;
        for(int32 J=0;J<Count;++J){
            const bool More=HasMore && J==Count-1;
            const FString Key=J?Places[J-1]:FString();
            const float W=Widths[J]*552.f/Total;
            D.RawButton(X,232,W-5,36,Labels[J],More?FString(TEXT("areas")):TEXT("area:")+Key,
                !More && Area==Key?1:0,16);
            X+=W;
        }
    }
    D.RawButton(68,277,138,34,En?TEXT("More filters"):TEXT("Flere filtre"),TEXT("filters"),(ExtraFilters() || Minutes)?2:0,16);
    const auto& Order=DisplayOrder();
    FString Details;
    auto Add=[&](FString Part){if(!Details.IsEmpty())Details+=TEXT(" · ");Details+=Part;};
    if(Minutes)Add((En?TEXT("Max "):TEXT("Maks "))+I(Minutes)+TEXT(" min"));
    if(!RideKind.IsEmpty())Add(TripName(RideKind));
    if(!Surface.IsEmpty())Add(TripName(Surface));
    if(PavedOnly)Add(En?TEXT("Road only"):TEXT("Kun asfalt"));
    if(HasStones)Add(En?TEXT("Cobbles"):TEXT("Brostein"));
    if(Unfinished)Add(En?TEXT("Unfinished"):TEXT("Ikke fullført"));
    if(CompletedOnly)Add(En?TEXT("Completed"):TEXT("Fullført"));
    if(Downloaded)Add(En?TEXT("Local"):TEXT("Lastet ned"));
    if(!Details.IsEmpty()){
        D.RawLabel(216,294,Details,15,Blue,1,Minutes?162:295);
        D.Hit(212,277,Minutes?166:300,34,TEXT("filters"));
    }
    if(Minutes && Collection!=TEXT("recent"))D.RawButton(380,277,143,34,En?TEXT("Closest time"):TEXT("Nærmest tiden"),TEXT("sort:near"),Order.Key==TEXT("near")?1:2,15);
    D.RawLabel(609,294,I(List.Num())+(En?TEXT(" routes"):TEXT(" treff")),16,Mint,1,84,2);
    auto Sort=[&](float X,float W,const TCHAR* Key,const TCHAR* Title){
        const bool Active=Order.Key==Key;
        const bool Over=D.Hit(X,318,W,32,FString(TEXT("sort:"))+Key);
        const Col Tone=Active||Over?Blue:Muted;
        if(Active||Over)D.Box(X,318,W,32,Op(Blue,.11f),7);
        D.RawLabel(X+W-19,334,Title,14,Tone,1,W-21,2);
        const float C=X+W-10,Dir=Order.Descending?1.f:-1.f;
        if(Active)D.Path({{C-4,334-Dir*2.f},{C,334+Dir*2.f},{C+4,334-Dir*2.f}},Tone,1.8f);
    };
    Sort(83,78,TEXT("title"),En?TEXT("ROUTE"):TEXT("RUTE"));
    Sort(329,77,TEXT("length"),En?TEXT("LENGTH"):TEXT("LENGDE"));
    Sort(407,85,TEXT("ascent"),En?TEXT("ASCENT"):TEXT("HØYDE"));
    Sort(493,70,TEXT("time"),En?TEXT("TIME"):TEXT("TID"));
    Sort(563,52,TEXT("done"),En?TEXT("OK"):TEXT("MÅL"));
    D.Seg(68,353,615,353,Line);
    if(List.IsEmpty()){
        const bool Saved=Collection==TEXT("favorites"),Last=Collection==TEXT("recent");
        const bool NoFilter=Query.IsEmpty() && !ExtraFilters() && Area.IsEmpty() && !Minutes;
        D.RawLabel(341,450,NoFilter && Saved?(En?TEXT("No favorites yet"):TEXT("Ingen favoritter ennå")):
                   NoFilter && Last?(En?TEXT("No recent rides"):TEXT("Ingen nylige turer")):
                   En?TEXT("No matching routes"):TEXT("Ingen ruter passer"),26,Paper,2,517,1);
        FString Why=Minutes?(I(Minutes)+(En?TEXT(" min at "):TEXT(" min ved "))+I(PlanningWatts())+TEXT(" W")):
            NoFilter && Saved?FString(En?TEXT("Select a star next to a route."):TEXT("Velg stjernen ved siden av en rute.")):
            NoFilter && Last?FString(En?TEXT("Your saved rides appear here."):TEXT("Lagrede turer vises her.")):
            FString(En?TEXT("Try a different search or remove a filter."):TEXT("Prøv et annet søk eller fjern et filter."));
        D.RawLabel(341,490,Why,17,Muted,0,510,1);
        if(Minutes)D.RawButton(104,536,225,47,En?TEXT("Any duration"):TEXT("Vis alle tider"),TEXT("limit:0"),2,17);
        D.RawButton(Minutes?351:228,536,225,47,NoFilter?(En?TEXT("All routes"):TEXT("Alle ruter")):
            (En?TEXT("Reset filters"):TEXT("Nullstill filtre")),NoFilter?TEXT("region:"):TEXT("resetfilters"),1,17);
    }
    const int Limit=RoutesPerPage();
    const int First=FMath::Clamp(Offset,0,FMath::Max(0,List.Num()-Limit));
    for(int j=0;j<Limit && List.IsValidIndex(First+j);++j){
        const Obj Item=List[First+j];
        const FString Id=Txt(Item,TEXT("id"));
        const FString Main=Family(Item);
        const bool Pick=Id==Route,Done=Yes(Item,TEXT("done")),Saved=Favorites.Contains(Main);
        const float Y=357+50*j,Center=Y+24;
        const bool Hover=D.Hit(67,Y,548,48,TEXT("route:")+Id);
        if(Pick||Hover)D.Box(67,Y,548,48,Pick?Op(Blue,.15f):Line,8);
        if(Pick)D.Box(67,Y+3,3,42,Blue,2);
        const bool StarHover=D.Hit(72,Center-16,26,32,TEXT("favorite:")+Main);
        DrawFavorite(D,85,Center,9,Saved||StarHover?Gold:Op(Muted,.62f),Saved);
        const Obj Base=Main==Id?Item:Find(Items(Data,TEXT("routes")),Main);
        const FString Place=AreaOf(Item).IsEmpty()?Translate(CountryOf(Item)):AreaTitle(AreaOf(Item));
        const bool IsRecent=Collection==TEXT("recent");
        const bool BeginGroup=!IsRecent && Area.IsEmpty() &&
            (j==0 || AreaOf(Item)!=AreaOf(List[First+j-1]) || CountryOf(Item)!=CountryOf(List[First+j-1]));
        const bool Shorter=Minutes && Collection!=TEXT("recent") && (!FitsTime(Base) ||
            (!Variants.FindRef(Main).IsEmpty() && !FitsTime(Find(Items(Data,TEXT("routes")),Variants.FindRef(Main)))));
        FString Caption;
        if(BeginGroup || IsRecent){
            Caption=(Region.IsEmpty() || !Collection.IsEmpty()) && !AreaOf(Item).IsEmpty()?
                Translate(CountryOf(Item))+TEXT("  /  ")+Place:Place;
        }
        if(Shorter || Id!=Main){
            if(!Caption.IsEmpty())Caption+=TEXT("   ·   ");
            if(Shorter)Caption+=En?TEXT("Shorter · "):TEXT("Kortere · ");
            Caption+=FrenchRoad(Item)?OptionTitle(Item):Txt(Item,TEXT("title"));
        }
        if(BeginGroup && j>0)D.Seg(72,Y-1,613,Y-1,Op(Muted,.43f));
        if(!Caption.IsEmpty())D.RawLabel(104,Y+12,Caption,14,Shorter?Gold:BeginGroup?Mint:Muted,BeginGroup?1:0,270);
        const float TitleY=Caption.IsEmpty()?Center:Y+32;
        const bool Ronde=BelgianLoop(Id);
        if(Ronde)D.Box(104,TitleY-5,10,10,LoopColour(Id),5);
        D.RawLabel(Ronde?121:104,TitleY,FrenchRoad(Base)?Txt(Base,TEXT("title")):Translate(Txt(Base,TEXT("title"))),17,Pick?Blue:Paper,1,Ronde?207:224);
        D.RawLabel(398,Center,Id==TEXT("ghettodromen")?TEXT("250 m"):Decimal(Num(Item,TEXT("length"))*.001)+TEXT(" km"),16,Paper,1,75,2);
        D.RawLabel(477,Center,I(int(Num(Item,TEXT("ascent"))))+TEXT(" m"),15,Pick?Blue:Muted,1,77,2);
        D.RawLabel(554,Center,RouteDuration(TimeOf(Item),true),16,Pick?Blue:Paper,1,75,2);
        if(Done)D.TickMark(586,Center,Mint);
        else D.Seg(582,Center,590,Center,Op(Muted,.55f));
    }
    if(List.Num()>Limit){
        D.Box(619,358,3,346,Panel,2);
        D.Box(619,358+346.f*First/List.Num(),3,346.f*Limit/List.Num(),Blue,2);
        D.RawButton(71,711,57,27,TEXT("↑"),TEXT("scroll:-")+I(Limit),0,16);
        D.RawButton(135,711,57,27,TEXT("↓"),TEXT("scroll:")+I(Limit),0,16);
        D.RawLabel(205,725,I(First+1)+TEXT("–")+I(FMath::Min(First+Limit,List.Num()))+TEXT(" / ")+I(List.Num()),14,Muted,1,112);
    }
    if(Collection.IsEmpty() && (Region.IsEmpty() || Region==TEXT("Norge")) && (Area.IsEmpty() || Area==TEXT("oslo")))
        D.RawLabel(609,725,En?TEXT("Oslo Free Ride   ·   Coming soon"):TEXT("Oslo Free Ride   ·   Kommer snart"),14,Muted,0,284,2);
}

void SDrivLobby::PaintRoutes(FInk& D)const{
    const bool En=English();
    const auto List=RouteList();
    const Arr& All=Items(Data,TEXT("routes"));
    const Obj O=Find(All,Route);
    if(!O)return;
    PaintSelector(D,List);
    const bool Shown=SelectionIndex(List)>=0;
    const bool Track=Route==TEXT("ghettodromen"),IsKopparen=Route==TEXT("kopparen"),Free=Yes(O,TEXT("free"));
    const FString Main=Family(O);
    const bool France=FrenchRoad(O);
    const FString District=AreaOf(O);
    const bool City=Main.StartsWith(TEXT("city-"));
    if(!Gallery.Zoom){
        const auto& Plan2=U2::Selected();
        D.RawButton(249,757,239,36,Plan2.Steps.Num()?(En?FString(TEXT("Training   /   ")):FString(TEXT("Trening   /   ")))+Plan2.Name:
            (En?TEXT("Choose a workout"):TEXT("Velg intervalløkt")),TEXT("training"),2,16);
        D.RawLabel(543,775,En?TEXT("TRAINER"):TEXT("RULLE"),14,Muted,1,90,1);
        const auto& TC2=U2Trainer::Get();
        if(Txt(Data,TEXT("mode"))==TEXT("bluetooth") && Num(Data,TEXT("grade"),100.)<=0.){
            D.RawButton(598,757,375,36,En?TEXT("Read only   ·   Change trainer mode"):TEXT("Kun målinger   ·   Endre rullemotstand"),TEXT("bluetooth"),2,16);
        }else{
            D.RawButton(598,757,202,36,FString(En?TEXT("Natural   "):TEXT("Naturlig   "))+I(TC2.Difficulty)+TEXT(" %"),
                TEXT("ucpick:0"),TC2.Erg?0:1,16);
            D.RawButton(810,757,163,36,TEXT("ERG   ")+I(TC2.Target)+TEXT(" W"),TEXT("ucpick:1"),TC2.Erg?1:0,16);
        }
        D.RawButton(983,757,201,36,En?TEXT("F4   Trainer settings"):TEXT("F4   Bakker og watt"),TEXT("u2control"),2,16);
        D.RawButton(53,757,184,36,MusicOn?(En?TEXT("F8   Music on"):TEXT("F8   Musikk på")):(En?TEXT("F8   Music off"):TEXT("F8   Musikk av")),TEXT("music"),MusicOn&&!MasterOff?2:0,15);
        D.RawButton(1204,757,183,36,MasterOff?(En?TEXT("M   Muted"):TEXT("M   All lyd av")):(En?TEXT("M   Sound on"):TEXT("M   Lyd på")),TEXT("sound"),MasterOff?0:2,15);
    }
    D.Block(652,166,736,578,.97f);
    if(IsOslo()||NorwayExtension(Route)||France){
        const bool Race=Route==TEXT("enebakk")||NorwayExtension(Route)||France;
        if(OsloOptions && Shown){

            D.Label(679,244,Txt(O,TEXT("title")),30,Paper,1,534);
            D.Label(1358,244,France?TEXT("FRANKRIKE"):Outing==1?TEXT("05.40"):TEXT("OSLO"),15,Blue,1,130,2);
            auto Option=[&](float X,float Y,float Width,const FString& Caption,const FString& Id,bool Active){
                const bool Over=D.Hit(X,Y,Width,37,Id);
                D.Box(X,Y,Width,37,Active?Op(Blue,.22f):Over?Line:Panel,10);
                D.RawLabel(X+Width*.5f,Y+18.5f,Caption,15,Active?Blue:Paper,1,Width-11,1);
            };
            const TCHAR* Events[]={En?TEXT("Normal ride"):TEXT("Vanlig tur"),TEXT("Dawn Patrol"),TEXT("Onsdagstempoen"),TEXT("Tryvann Grand Prix"),TEXT("Søndagsturen"),TEXT("Free Ride")};
            if(!NorwayExtension(Route) && !France)for(int n=0;n<5;n++)Option(680+(n%3)*229,275+43*(n/3),220,Events[n],TEXT("event:")+I(n),n==Outing);
            if(!NorwayExtension(Route) && !France)D.RawLabel(1248,336,En?TEXT("Free Ride · Coming soon"):TEXT("Free Ride · Kommer snart"),14,Muted,1,220,1);
            if(France){
                Option(680,275,213,En?TEXT("Training day"):TEXT("Treningsdag"),TEXT("fr:training"),!FrRace);
                Option(901,275,208,En?TEXT("Race day"):TEXT("Rittdag"),TEXT("fr:race"),FrRace);
                Option(1117,275,242,En?TEXT("Reduce camera shake"):TEXT("Redusert kameraristing"),TEXT("fr:steady"),FrSteady);
                if(CanWarmUpIndoors(Route)){
                    D.RawLabel(680,344,En?TEXT("Stationary warm-up before the start"):TEXT("Stasjonær oppvarming før start"),18,Paper,1,678);
                    Option(680,365,105,En?TEXT("Off"):TEXT("Av"),TEXT("fr:off"),!FrWarmup);
                    Option(793,365,104,TEXT("15 min"),TEXT("fr:15"),FrWarmup==900);
                    Option(905,365,104,TEXT("20 min"),TEXT("fr:20"),FrWarmup==1200);
                    Option(1042,365,77,TEXT("− 10"),TEXT("fr:lower"),false);
                    D.RawLabel(1199,384,I(FrWarmupW)+TEXT(" W"),20,FrWarmup?Mint:Muted,1,133,1);
                    Option(1282,365,77,TEXT("+ 10"),TEXT("fr:higher"),false);
                    D.RawLabel(680,427,En?TEXT("Target power is a guide. No road distance is added."):TEXT("Veiledende watt. Oppvarmingen gir ingen ekstra veikilometer."),16,Muted,0,678);
                }else if(District==TEXT("paris")){
                    Option(680,345,329,En?TEXT("Gradual city lights"):TEXT("Gradvis tenning av bylys"),TEXT("fr:night"),FrNight);
                    D.RawLabel(680,419,En?TEXT("Traffic-free streets for both circuits."):TEXT("Begge rundene går i bilfrie gater."),17,Muted,0,678);
                }else{
                    D.RawLabel(680,365,AreaTitle(District),22,Paper,1,678);
                    D.RawLabel(680,410,En?TEXT("The route and timing gates stay the same."):TEXT("Ruten og tidtakingen er den samme."),17,Muted,0,678);
                }
                D.RawLabel(680,469,En?TEXT("Weather and season"):TEXT("Vær og årstid"),16,Muted,1,678);
            }else if(NorwayExtension(Route)){
                D.RawLabel(680,319,En?TEXT("Weather and season"):TEXT("Vær og årstid"),23,Paper,1,678);
                D.RawLabel(680,378,En?TEXT("Start in the evening light or choose a different sky below."):TEXT("Start i kveldssol eller velg annet vær nedenfor."),17,Muted,0,678);
                D.RawLabel(680,424,En?TEXT("Your course and timing gates stay the same."):TEXT("Ruten og tidtakingen er den samme."),17,Muted,0,678);
            }else if(Race){
                D.RawLabel(680,388,En?TEXT("Ride solo on closed roads from Skullerud to Ytre Enebakk and back."):TEXT("Sykle alene på bilfri vei fra Skullerud til Ytre Enebakk og tilbake."),17,Paper,1,675);
                D.RawLabel(680,438,En?TEXT("83.48 km    /    833 m of climbing    /    Finish in Olaf Helsets vei"):TEXT("83,48 km    /    833 høydemeter    /    Mål i Olaf Helsets vei"),16,Muted,0,675);
            }else{
                const TCHAR* About[]={En?TEXT("Ride at your own pace."):TEXT("Velg vær og årstid for turen."),TEXT("05.40   /   Dildonissen   ·   Frislipp ved Svartskog   ·   Kaffe etter mål"),TEXT("Maridalen   /   Tempo med enkeltstart"),TEXT("Gressbanen   /   Opp til Tryvannstårnet"),TEXT("Sørkedalen   /   Rolig søndagstur")};
                D.RawLabel(680,388,About[Outing],17,Paper,1,675);
                D.RawLabel(680,437,En?TEXT("Solo ride   ·   No simulated riders"):TEXT("Solotur   ·   Sykle i ditt eget tempo"),16,Muted,0,675);
            }
            const bool Sunrise=Route==TEXT("dawn-patrol") || (!Race && Outing==1);
            const TCHAR* Weathers[]={Sunrise?TEXT("Morgensol"):TEXT("Kveldssol"),TEXT("Regn"),TEXT("Tåke"),TEXT("Skiftende")};
            const TCHAR* Seasons[]={TEXT("Sommer"),TEXT("Høst"),TEXT("Vinter"),TEXT("Vår")};
            const TCHAR* Skies[]={Sunrise?TEXT("Sunrise"):TEXT("Golden hour"),TEXT("Rain"),TEXT("Fog"),TEXT("Changing")};
            const TCHAR* Months[]={TEXT("Summer"),TEXT("Autumn"),TEXT("Winter"),TEXT("Spring")};
            for(int n=0;n<4;n++){
                Option(680+n*172,493,163,En?Skies[n]:Weathers[n],TEXT("sky:")+I(n),Sky==n);
                Option(680+n*172,538,163,En?Months[n]:Seasons[n],TEXT("season:")+I(n),Season==n);
            }
            Option(680,585,330,Drone?(En?TEXT("Drone    ·    On"):TEXT("Drone    ·    På")):(En?TEXT("Drone    ·    Off"):TEXT("Drone    ·    Av")),TEXT("drone"),Drone);
            if(France)D.RawLabel(1188,604,Estimate(O)+TEXT("   ·   ")+I(PlanningWatts())+TEXT(" W"),16,Mint,1,338,1);
            else if(NorwayExtension(Route))D.RawLabel(1188,604,AreaTitle(AreaOf(O)),15,Muted,1,338,1);
            else if(Race)D.RawLabel(1188,604,En?TEXT("No traffic"):TEXT("Ingen biltrafikk"),15,Muted,1,338,1);
            else Option(1019,585,338,TEXT("Ghost Rider   ·   ")+RivalName(GhostMode()),TEXT("rival"),GhostMode()!=0);
            if(Race)D.RawLabel(680,644,En?TEXT("Tab   Map     Y   Replay     N   Drone     K   Records"):TEXT("Tab   Kart      Y   Høydepunkter      N   Drone      K   Rekorder"),14,Muted,0,680);
            else D.RawLabel(680,644,En?TEXT("Tab   Map     Y   Replay     N   Drone     K   Records"):TEXT("Tab   Kart      Y   Høydepunkter      N   Drone      K   Rekorder"),14,Muted,0,680);
            D.Button(680,665,212,58,En?TEXT("Back"):TEXT("Tilbake"),TEXT("oslo"));
            D.Button(906,665,453,58,CanRide(Data)?TEXT("Start tur"):TEXT("Velg syklemodus"),TEXT("start"),1,21);
            return;
        }
    }
    const Obj Base=Main==Route?O:Find(All,Main);
    if(BelgianLoop(Route)){
        D.Box(680,181,5,27,LoopColour(Route),2);
        D.RawLabel(698,195,TEXT("Ronde van Vlaanderen   /   ")+Txt(O,TEXT("title")),23,Paper,2,471);
    }else if(France){
        D.Box(680,185,7,20,Col(.04f,.23f,.95f),1);D.Box(687,185,7,20,Paper);
        D.Box(694,185,7,20,Col(.9f,.07f,.085f),1);
        D.RawLabel(713,195,Txt(Base,TEXT("title")),27,Paper,2,454);
    }else D.Label(679,195,Txt(Base,TEXT("title")),28,Paper,2,488);
    if(CanChooseSurface(Route)){
        D.Button(1172,178,89,37,TEXT("Asfalt"),TEXT("surface:paved"),Gravel?0:1,16);
        D.Button(1268,178,91,37,TEXT("Grus"),TEXT("surface:gravel"),Gravel?1:0,16);
    }else{
        const bool Starred=Favorites.Contains(Main);
        const bool Highlight=D.Hit(1183,177,176,37,TEXT("favorite"));
        D.Box(1183,177,176,37,Highlight?Line:Starred?Op(Gold,.13f):Panel,11);
        DrawFavorite(D,1207,195,10,Starred?Gold:Muted,Starred);
        D.RawLabel(1227,195,Starred?(En?TEXT("In favorites"):TEXT("I favoritter")):(En?TEXT("Favorite"):TEXT("Favoritt")),16,Starred?Gold:Paper,1,116);
    }
    if((Gallery.Id==Main || Gallery.Id==Route) && Gallery.Texture[0].IsValid()){
        Gallery.Pair(D);
        PaintMap(D,O,1078,249,281,193,false);
    }else PaintMap(D,O,680,249,679,193,false);
    FString A=Txt(O,TEXT("description")),B;
    for(const auto& Guide:RideGuide)if(Route==Guide.Id){
        A=English()?Guide.EnFirst:Guide.First;
        B=English()?Guide.EnSecond:Guide.Second;break;
    }
    if(City){
        const int Count=(Main==TEXT("city-crit")?2:Main==TEXT("city-gp")?3:4)+(Main!=Route?1:0);
        A=I(Count)+(En?TEXT(" city laps + 3 finishing laps"):TEXT(" byrunder + 3 finalerunder"));
        if(Main!=TEXT("city-crit"))A+=Main==TEXT("city-gp")?TEXT("   ·   1 × Kongsveien"):TEXT("   ·   2 × Kongsveien");
        A+=En?TEXT("   ·   Akershus Fortress"):TEXT("   ·   Akershus festning");
    }
    if(Main==TEXT("troll-classic"))A=Route==Main?TEXT("Åndalsnes  →  Sogge bru  →  Stigfossen  →  Trollstigplatået"):TEXT("Sogge bru  →  Isterdalen  →  Stigfossen  →  Trollstigplatået");
    if(Main==TEXT("troll-fjord"))A=TEXT("Åndalsnes  →  Trollstigen  →  Alnesreset  →  Valldal  →  Sylte");
    if(Main==TEXT("troll-grand"))A=TEXT("Åndalsnes  →  Trollveggen  →  Trollstigen  →  Valldal  →  Linge");
    if(Main==TEXT("geir-orne"))A=TEXT("Grande  →  Homlong  →  Ørnesvingen  →  Geiranger");
    if(Main==TEXT("geir-double"))A=TEXT("Grande  →  Homlong  →  Ørnesvingen  →  Flydalsjuvet  →  Geiranger");
    if(Main==TEXT("geir-sky"))A=Route==Main?TEXT("Geiranger  →  Homlong  →  Grande  →  Flydalsjuvet  →  Dalsnibba"):
        TEXT("Geiranger  →  Homlong  →  Grande  →  Dalsnibba  →  Geiranger");
    if(France){
        if(Route==TEXT("fr-montmartre"))A=TEXT("Champs-Élysées → Rivoli → Madeleine → Rue Lepic → Sacré-Cœur");
        if(District==TEXT("roubaix"))A=FString(En?TEXT("Paris–Roubaix finale   ·   "):TEXT("Paris–Roubaix, finalen   ·   "))+A;
        if(Route==TEXT("fr-galibier-double"))A=TEXT("Saint-Michel-de-Maurienne → Télégraphe → Valloire → Galibier");
    }
    if(France && District==TEXT("ventoux")){
        D.RawLabel(680,229,A,16,Paper,0,407);
        const int32 Sides=VentouxProgress();
        D.RawLabel(1359,229,FString(En?TEXT("Three sides of Ventoux   "):TEXT("Tre sider av Ventoux   "))+I(Sides)+TEXT(" / 3"),17,Sides==3?Mint:Gold,1,261,2);
    }else if(France && CanWarmUpIndoors(Route)){
        D.RawLabel(680,229,A,16,Paper,0,419);
        const FString WarmupTitle=FrWarmup?I(FrWarmup/60)+TEXT(" min  ·  ")+I(FrWarmupW)+TEXT(" W"):FString(En?TEXT("+ Stationary warm-up"):TEXT("+ Stasjonær oppvarming"));
        D.RawButton(1117,212,242,32,WarmupTitle,TEXT("oslo"),FrWarmup?1:2,15);
    }else D.RawLabel(680,229,A,16,Paper,0,680);
    const FRouteSurface Road(O,Gravel && CanChooseSurface(Route));
    FString SurfaceNote=Road.Summary();
    if(Main==TEXT("geir-sky") && Num(O,TEXT("warmup"))>0.)
        SurfaceNote+=(En?TEXT("   ·   Warm-up "):TEXT("   ·   Oppvarming "))+RouteDuration(Warmup(O),true);
    if(France && Num(O,TEXT("warmup"))>0. && (District==TEXT("ventoux") || District==TEXT("oisans") || Main==TEXT("fr-telegraphe"))){
        SurfaceNote+=FString(En?TEXT("   ·   Warm-up "):TEXT("   ·   Oppvarming "))+Decimal(Num(O,TEXT("warmup"))*.001)+TEXT(" km  /  ")+RouteDuration(Warmup(O),true);
    }
    D.RawLabel(680,461,SurfaceNote,16,Muted,1,680);
    const FString Other=City?Main+TEXT("-extra"):Main==TEXT("troll-classic")?FString(TEXT("troll-short")):
        Main==TEXT("geir-sky")?FString(TEXT("geir-return")):FString();
    const Obj Variant=Other.IsEmpty()?Obj():Find(All,Other);
    if(France){
        TArray<Obj> Choices;
        Choices.Add(Base);
        for(const Val& Ref:All){
            const Obj C=Ref->AsObject();
            if(Txt(C,TEXT("parent"))==Main)Choices.Add(C);
        }
        if(Choices.Num()>1){
            const float Width=687.f/Choices.Num();
            for(int32 J=0;J<Choices.Num();++J){
                const Obj Choice=Choices[J];
                const FString Key=Txt(Choice,TEXT("id"));
                const FString Caption=OptionTitle(Choice)+TEXT("   ·   ")+RouteDuration(TimeOf(Choice),true);
                const bool Fits=FitsTime(Choice);
                D.RawButton(680+J*Width,477,Width-8,34,Caption,TEXT("variant:")+Key,
                    Route==Key && Fits?1:Minutes && Fits?2:0,Choices.Num()>2?15:16);
                if(Minutes && !Fits)D.Box(694+J*Width,508,Width-36,2,Gold,1);
            }
        }else{
            FString Caption=AreaTitle(District)+TEXT("   ·   ")+TripName(Txt(O,TEXT("type")));
            if(Route==TEXT("fr-montmartre"))Caption+=TEXT("   ·   3 × Rue Lepic");
            if(Route==TEXT("fr-roubaix") || Route==TEXT("fr-mons"))Caption+=
                FString(TEXT("   ·   "))+I(Route==TEXT("fr-roubaix")?8:11)+(En?TEXT(" sectors"):TEXT(" sektorer"));
            if(Route==TEXT("fr-huez"))Caption+=En?TEXT("   ·   Hairpins 21 → 1"):TEXT("   ·   Sving 21 → 1");
            if(Route==TEXT("fr-balcons"))Caption+=En?TEXT("   ·   Joins at hairpin 6"):TEXT("   ·   Inn ved sving 6");
            D.RawLabel(680,492,Caption,16,Blue,1,680);
        }
    }else if(Variant){
        const bool Troll=Main==TEXT("troll-classic");
        FString Normal=City?(En?TEXT("Standard"):TEXT("Standard")):Troll?(En?TEXT("Full warm-up"):TEXT("Full oppvarming")):
            (En?TEXT("Finish at summit"):TEXT("Mål på toppen"));
        FString Longer=City?(En?TEXT("Extra city lap"):TEXT("Ekstra byrunde")):Troll?(En?TEXT("Short warm-up"):TEXT("Kortere oppvarming")):
            (En?TEXT("Return to harbour"):TEXT("Retur til havna"));
        if(Troll){
            Normal+=TEXT("  ·  ")+RouteDuration(Warmup(Base),true);
            Longer+=TEXT("  ·  ")+RouteDuration(Warmup(Variant),true);
        }else{
            Normal+=TEXT("  ·  ")+RouteDuration(TimeOf(Base),true);
            Longer+=TEXT("  ·  ")+RouteDuration(TimeOf(Variant),true);
        }
        D.RawButton(680,477,334,34,Normal,TEXT("variant:")+Main,Main==Route?1:0,16);
        D.RawButton(1025,477,334,34,Longer,TEXT("variant:")+Other,Other==Route?1:0,16);
    }else{
        if(NorwayExtension(Route) && Num(O,TEXT("warmup"))>0.)
            B=FString(En?TEXT("Warm-up   "):TEXT("Oppvarming   "))+Decimal(Num(O,TEXT("warmup"))*.001)+TEXT(" km   ·   ")+RouteDuration(Warmup(O),true);
        if(Main==TEXT("geir-orne") && TimeOf(O)<3600.)B+=En?TEXT("   ·   More climbing on Double Trouble"):TEXT("   ·   Forleng med Double Trouble");
        if(Main==TEXT("troll-fjord") && TimeOf(O)>10800.)B+=En?TEXT("   ·   Shorter ride on Trollstigen Classic"):TEXT("   ·   Kortere tur med Trollstigen Classic");
        if(Main==TEXT("geir-double") && TimeOf(O)>10800.)B+=En?TEXT("   ·   Shorter ride on Ørnesvingen"):TEXT("   ·   Kortere tur med Ørnesvingen");
        if(Main==TEXT("troll-grand") && TimeOf(O)>10800.)B+=En?TEXT("   ·   Shorter option: Fjord to Fjord"):TEXT("   ·   Kortere tur med Fjord to Fjord");
        for(const Val& Ref:Items(Data,TEXT("segmentBests"))){
            const Obj Rec=Ref->AsObject();
            if(Txt(Rec,TEXT("route"))!=Route || Num(Rec,TEXT("allMs"))<=0.)continue;
            const auto Show=[&](const TCHAR* Field)->FString{
                const int32 Ms=int32(Num(Rec,Field));
                if(Ms<=0)return TEXT("–");
                return FString::Printf(TEXT("%d:%02d.%d"),Ms/60000,Ms/1000%60,Ms/100%10);
            };
            B=FString(En?TEXT("Personal bests    Today   "):TEXT("Egne tider    I dag   "))+Show(TEXT("dayMs"))+
                (En?TEXT("    Week   "):TEXT("    Uke   "))+Show(TEXT("weekMs"))+
                (En?TEXT("    All time   "):TEXT("    Totalt   "))+Show(TEXT("allMs"));
        }
        D.RawLabel(680,490,B,16,Blue,0,680);
    }

    auto Value=[&](float X,const FString& Label,const FString& Text){
        D.Label(X,527,Label,13,Muted,1,175);
        D.Label(X,551,Text,23,Paper,1,175);
    };
    Value(680,Track?TEXT("RUNDELENGDE"):Free?TEXT("VEINETT"):TEXT("DISTANSE"),
          Track?FString(TEXT("250 m")):(Free?Decimal(Num(O,TEXT("network"))*.001):Txt(O,TEXT("km")))+TEXT(" km"));
    Value(847,Track?TEXT("RUNDER"):TEXT("STIGNING"),Track?FString(TEXT("Valgfritt")):Free?FString(TEXT("Fritt")):I(int(Num(O,TEXT("ascent"))))+TEXT(" m"));
    const bool Edit=D.Hit(1008,516,351,49,TEXT("planwatts"));
    D.Box(1008,516,351,49,Edit?Line:Panel,9);
    D.RawLabel(1022,528,Track?(En?TEXT("EST. LAP"):TEXT("CA. RUNDETID")):(En?TEXT("EST. TIME"):TEXT("ANSLÅTT TID")),13,Muted,1,151);
    D.RawLabel(1021,550,Estimate(O),21,Blue,1,146);
    D.RawLabel(1338,541,I(PlanningWatts())+TEXT(" W   /   ")+Decimal(RiderMass())+TEXT(" kg"),17,Paper,1,160,2);
    D.Arrow(1349,541,Blue,1,4);
    if(!Free){
        D.Graph(680,575,679,53,Items(O,TEXT("profile")),BelgianLoop(Route)?LoopColour(Route):Blue);
        const float Scale=679.f/FMath::Max(1.f,float(Num(O,TEXT("length"))));
        auto MarkPeak=[&](float Metres){
            const float X=680+Scale*Metres;
            D.Seg(X,574,X,628,Op(Gold,.88f),1.6f);
            D.Box(X-3,572,6,6,Gold,3);
        };
        for(const Val& Peak:Items(O,TEXT("peaks"))){
            double S=0.;if(Peak && Peak->TryGetNumber(S) && S>0. && S<=Num(O,TEXT("length")))MarkPeak(float(S));
        }
        if(Num(O,TEXT("warmup"))>0.)D.Seg(680,628,680+float(Num(O,TEXT("warmup")))*Scale,628,Mint,3);
        if(Route==TEXT("oslo-3-kings")){MarkPeak(1304);MarkPeak(10950);MarkPeak(36074);}
        if(Route==TEXT("oslo-spesial")){MarkPeak(3476);MarkPeak(7248);MarkPeak(21326);MarkPeak(46244);MarkPeak(56096);}
        if(Route==TEXT("enebakk")){MarkPeak(62820);MarkPeak(79970);MarkPeak(83060);}
        if(Route==TEXT("dawn-patrol"))MarkPeak(1936);
        if(Route==TEXT("maridalen"))MarkPeak(8476);
        if(Route==TEXT("hamar-gasbu"))MarkPeak(14812);
        if(Route==TEXT("hamar-tangen")){MarkPeak(14894);MarkPeak(62064);}
        if(Route==TEXT("calperates")){MarkPeak(36226);D.Seg(680+29726*Scale,628,680+36226*Scale,628,Gold,3);}
        if(Route==TEXT("calpevall"))MarkPeak(45442);
        if(Route==TEXT("calpecosta"))MarkPeak(17384);
        if(Route==TEXT("torrox-frigiliana"))MarkPeak(18620);
        if(Route==TEXT("torrox-competa"))MarkPeak(29462);
        if(Route==TEXT("torrox-gran-vuelta")){MarkPeak(18620);MarkPeak(39230);}
        if(Route==TEXT("sorkedalen"))MarkPeak(22854);
        if(Route==TEXT("ring3"))D.Seg(680+5020*Scale,628,680+11568*Scale,628,Gold,3);
        if(IsKopparen)D.Seg(680+4666*Scale,628,1359,628,Gold,3);
    }
    if(France)
        D.RawLabel(681,645,TEXT("© OpenStreetMap contributors  /  ODbL     ·     Copernicus DEM GLO-30  /  EU, ESA"),13,Muted,0,679);
    else if(NorwayExtension(Route))
        D.RawLabel(681,645,TEXT("© OpenStreetMap contributors  /  ODbL     ·     © Kartverket     ·     Statens vegvesen"),13,Muted,0,679);
    else if(BelgianLoop(Route))
        D.RawLabel(681,645,TEXT("Routen   /   Toerisme Oost-Vlaanderen     ·     © OpenStreetMap contributors / ODbL"),13,Muted,0,679);
    else if(Route==TEXT("enebakk"))
        D.RawLabel(681,645,TEXT("IK Hero   /   Enebakk Rundt     ·     © OpenStreetMap-bidragsytere / ODbL"),13,Muted,0,679);
    else if(Route.StartsWith(TEXT("torrox-")) || Route.StartsWith(TEXT("calpe")))
        D.RawLabel(681,645,TEXT("© OpenStreetMap contributors · ODbL   /   Copernicus DEM GLO-30 · EU, ESA"),13,Muted,0,679);
    else if(Route==TEXT("hamar-gasbu"))
        D.RawLabel(681,645,TEXT("© OpenStreetMap contributors / ODbL   ·   © Kartverket   ·   Strava 2246840"),13,Muted,0,679);
    else if(ModelledCircuit(Route))
        D.RawLabel(681,645,En?TEXT("Modelled circuit with approximate distances and elevations."):TEXT("Modellert runde med omtrentlige avstander og høyder."),13,Muted,0,679);
    else if(FixedAsphalt(Route))
        D.Label(681,645,TEXT("Statens vegvesen / NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),13,Muted,0,679);
    else if(IsKopparen)
        D.Label(681,645,TEXT("Bearbeidet fra Statens vegvesen (NVDB, NLOD 2.0) og Kartverket (DTM1/DOM1, CC BY 4.0)"),13,Muted,0,679);
    else if(CountryOf(O)==TEXT("Norge") && !Track)
        D.Label(681,645,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),13,Muted,0,679);
    if(!Shown){
        const Obj* Alternative=List.FindByPredicate([&](const Obj& C){return Family(C)==Main;});
        if(Alternative && Minutes && !FitsTime(O)){
            D.RawLabel(680,680,En?TEXT("A shorter option fits your time."):TEXT("En kortere variant passer tiden din."),18,Gold,1,439);
            D.RawLabel(680,706,OptionTitle(*Alternative)+TEXT("   ·   ")+RouteDuration(TimeOf(*Alternative),true),16,Paper,1,439);
            D.RawButton(1128,665,231,58,En?TEXT("Select option"):TEXT("Velg variant"),TEXT("variant:")+Txt(*Alternative,TEXT("id")),1,18);
        }else{
            D.RawLabel(680,680,En?TEXT("Selected route is outside the current filters."):TEXT("Valgt rute passer ikke med filtrene."),18,Gold,1,439);
            D.RawLabel(680,706,En?TEXT("Choose a result or clear the filters."):TEXT("Velg en rute i listen eller fjern filtrene."),16,Muted,0,439);
            D.RawButton(1128,665,231,58,En?TEXT("All routes"):TEXT("Vis alle ruter"),TEXT("region:"),2,18);
        }
        if(Gallery.Zoom)Gallery.Enlarge(D,Txt(O,TEXT("title")));
        return;
    }
    const bool OverGhost=D.Hit(680,665,232,58,TEXT("rival"));
    D.Box(680,665,232,58,OverGhost?Line:Panel,12);
    D.RawLabel(696,681,TEXT("GHOST RIDER"),13,Muted,1);
    D.RawLabel(696,704,GhostMode()==5?I(RivalW)+TEXT(" W"):RivalName(GhostMode()),18,GhostMode()?Mint:Paper,1,184);
    D.Arrow(894,694,GhostMode()?Mint:Muted,1,5);
    if(IsOslo() && Outing)D.Button(922,665,158,58,TEXT("Arrangement"),TEXT("oslo"),0,17);
    else D.Button(922,665,158,58,TEXT("Vis ruten"),TEXT("preview:")+Route,0,17);
    const bool Ok=Yes(O,TEXT("installed"));
    D.Button(1090,665,269,58,!Ok?TEXT("Spillfiler mangler"):CanRide(Data)?TEXT("Start tur"):TEXT("Velg syklemodus"),Ok?TEXT("start"):TEXT(""),1,20);
    if(Gallery.Zoom)Gallery.Enlarge(D,Txt(O,TEXT("title")));
}
void SDrivLobby::PaintDevices(FInk& D)const{
    const bool En=English(),MeterOnly=Yes(Data,TEXT("meterOnly"));
    D.Label(54,144,TEXT("Koble til utstyr"),43,Paper,2);
    D.Button(1157,122,224,49,TEXT("Bruk manuell watt"),TEXT("home"));
    D.Block(53,208,663,536);
    D.Label(85,252,Yes(Data,TEXT("scan"))?TEXT("Søker etter enheter …"):TEXT("Bluetooth"),24,Paper,1);
    D.Button(544,232,140,42,TEXT("Søk på nytt"),TEXT("scan"),2,16);
    const auto& List=Items(Data,TEXT("devices"));
    const int32 Top=FMath::Clamp(Offset,0,FMath::Max(0,List.Num()-5));
    for(int j=0;j<5 && List.IsValidIndex(Top+j);++j){
        Obj O=List[Top+j]->AsObject();FString Type=Txt(O,TEXT("type"));
        float Y=291+j*75;bool On=Yes(O,TEXT("connected"));
        D.Box(75,Y,619,69,Panel,11);
        if(Type==TEXT("meter") || Type==TEXT("crank") || Type==TEXT("trainer")){
            const TCHAR* Role=Type==TEXT("meter")?(En?TEXT("POWER METER"):TEXT("WATTMÅLER")):
                Type==TEXT("crank")?(En?TEXT("CADENCE"):TEXT("KADENS")):
                (En?TEXT("TRAINER  /  FTMS"):TEXT("RULLE  /  FTMS"));
            D.RawLabel(93,Y+20,Role,14,On?Mint:Blue,1);
        }else D.Label(93,Y+20,Device(Type),14,On?Mint:Blue,1);
        D.RawLabel(93,Y+45,Txt(O,TEXT("name")),18,Paper,1,431);
        D.Button(550,Y+13,128,43,On?TEXT("Koble fra"):TEXT("Koble til"),On?TEXT("disconnect:")+Type:TEXT("connect:")+Type+TEXT(":")+Txt(O,TEXT("id")),On?0:1,16);
    }
    if(!List.Num()){
        D.Label(85,347,TEXT("Tråkk noen sekunder for å vekke rulla."),20,Paper,1);
        D.Label(85,389,TEXT("Lukk andre apper som er koblet til utstyret."),17,Muted);
        int j=0;
        for(const TCHAR* Key:{TEXT("trainerError"),TEXT("heartError"),TEXT("barsError"),TEXT("meterError"),TEXT("crankError")})
            D.Label(85,460+45*j++,Txt(Data,Key),16,Gold,0,586);
    }
    D.RawLabel(85,698,En?TEXT("Disconnect to forget a saved device."):TEXT("Koble fra for å glemme en lagret enhet."),16,Muted,0,474);
    if(List.Num()>5){
        D.Button(580,679,43,38,TEXT("↑"),TEXT("scroll:-5"));
        D.Button(635,679,43,38,TEXT("↓"),TEXT("scroll:5"));
    }
    D.Block(736,208,652,536);
    bool RollerReady=Yes(Data,TEXT("live"));
    D.RawLabel(771,253,RollerReady?(En?TEXT("Power ready"):TEXT("Watt er klar")):
        (En?TEXT("Waiting for power"):TEXT("Venter på watt")),24,RollerReady?Mint:Paper,1,280);
    D.RawLabel(1348,253,Txt(Data,TEXT("meter")).IsEmpty()?Txt(Data,TEXT("trainer")):Txt(Data,TEXT("meter")),16,Muted,1,292,2);
    int j=0;
    for(const auto* Key:{TEXT("power"),TEXT("cadence"),TEXT("hr")}){
        const TCHAR* Stats[]={TEXT("WATT"),TEXT("RPM"),TEXT("PULS")};
        D.Statistic(771+j*194,310,Stats[j],Num(Data,Key)>0||(!j&&RollerReady)||(j==1&&Yes(Data,TEXT("hasCadence")))?I(int(Num(Data,Key))):TEXT("–"),175,Paper,34);++j;
    }
    const auto& T=U2Trainer::Get();
    const bool ReadOnly=MeterOnly || Num(Data,TEXT("grade"),100.)<=0.;
    D.RawLabel(771,383,En?TEXT("TRAINER MODE"):TEXT("RULLEMOTSTAND"),15,Muted,1);
    D.Button(771,403,165,43,TEXT("Kun målinger"),TEXT("grade:0"),ReadOnly?1:0,16);
    D.RawButton(945,403,212,43,FString(En?TEXT("Natural   "):TEXT("Naturlig   "))+I(T.Difficulty)+TEXT(" %"),
        TEXT("ucpick:0"),!ReadOnly&&!T.Erg?1:0,17);
    D.RawButton(1166,403,183,43,TEXT("ERG   ")+I(T.Target)+TEXT(" W"),TEXT("ucpick:1"),!ReadOnly&&T.Erg?1:0,17);
    const bool Unsupported=RollerReady && !ReadOnly && !Yes(Data,T.Erg?TEXT("canErg"):TEXT("canSim"));
    if(MeterOnly)D.RawLabel(771,470,En?TEXT("Connect an FTMS trainer for resistance control."):TEXT("Koble til en FTMS-rulle for å styre motstanden."),15,Muted,0,578);
    else if(Unsupported)D.RawLabel(771,470,En?TEXT("This trainer cannot control the selected mode."):TEXT("Rulla støtter ikke styring i valgt modus."),15,Gold,1,578);
    else if(!Txt(Data,TEXT("gradeStatus")).IsEmpty())D.Label(771,470,Txt(Data,TEXT("gradeStatus")),15,Muted,0,578);
    else D.RawLabel(771,470,ReadOnly?(En?TEXT("Power readings only."):TEXT("Rulla sender bare målinger.")):
        T.Erg?(En?TEXT("ERG keeps your power steady."):TEXT("ERG holder målwatten.")):
        (En?TEXT("100% follows the real grade in gear 12, from −2% to +16% where supported."):TEXT("100 % følger bakken i gir 12, fra −2 til +16 % hvis rulla støtter det.")),15,Muted,0,578);
    D.Label(771,518,TEXT("Gir  ")+I(int(Num(Data,TEXT("gear")))),20,Paper,1);
    D.Button(911,495,56,44,TEXT("−"),TEXT("gear:-1"));
    D.Button(978,495,56,44,TEXT("+"),TEXT("gear:1"));
    D.RawButton(1051,495,298,44,En?TEXT("F4   Trainer and controls"):TEXT("F4   Bakker, watt og styre"),TEXT("u2control"),2,16);
    D.RawLabel(771,568,En?TEXT("Separate power and cadence sensors override trainer readings."):
        TEXT("Egen wattmåler og kadenssensor har prioritet over rulla."),16,Muted,0,578);
    D.Label(771,593,Txt(Data,TEXT("barsStatus")),15,Muted,0,576);
    if(AwaitDevice){
        D.Label(771,616,Txt(Find(Items(Data,TEXT("routes")),Route),TEXT("title")),17,Blue,1,545);
        D.Button(771,650,578,59,RollerReady?(PendingSetup==TEXT("resume")?(English()?TEXT("Resume ride"):TEXT("Fortsett økt")):TEXT("Start tur")):TEXT("Venter på watt"),RollerReady?TEXT("readysetup"):TEXT(""),1,21);
    }else D.Button(771,650,578,59,RollerReady?TEXT("Velg rute"):TEXT("Venter på watt"),RollerReady?TEXT("routes"):TEXT(""),1,21);
}
void SDrivLobby::PaintGroups(FInk& D)const{
    D.Label(54,144,TEXT("Fellesturer"),43,Paper,2);
    D.Label(1382,150,TEXT("LOKAL TESTSERVER"),15,Blue,1,500,2);
    D.Block(53,208,479,537);
    D.Label(82,253,TEXT("Opprett fellestur"),24,Paper,1);
    D.Button(82,289,197,48,TEXT("Tryvann"),TEXT("route:tryvann"),Route==TEXT("tryvann")?1:0);
    D.Button(290,289,211,48,TEXT("Kongsveien"),TEXT("route:kongsveien"),Route==TEXT("kongsveien")?1:0);
    D.RawButton(82,351,419,48,Filter.IsEmpty()?Translate(TEXT("Gi turen et navn")):Filter,TEXT("edit:title"),0,17);
    auto Row=[&](float Y,const FString& Title,int N,const FString& K){
        D.Label(83,Y,Title,17,Muted,1);
        D.Button(307,Y-21,48,42,TEXT("−"),K+TEXT(":-1"));
        D.Label(402,Y,I(N),21,Paper,1,74,1);
        D.Button(453,Y-21,48,42,TEXT("+"),K+TEXT(":1"));
    };
    Row(448,TEXT("Start om (min)"),GroupDelay,TEXT("delay"));
    Row(509,TEXT("Plasser"),GroupCapacity,TEXT("capacity"));
    D.Button(82,561,419,53,TEXT("Opprett"),TEXT("create"),1);
    D.Button(82,649,419,57,TEXT("Åpen tur   ·   ")+(Route==TEXT("tryvann")?FString(TEXT("Tryvann")):FString(TEXT("Kongsveien"))),TEXT("open:")+Route);
    D.Block(550,208,838,537);
    D.Label(582,253,TEXT("Planlagte turer"),24,Paper,1);
    D.Button(1214,231,141,43,TEXT("Oppdater"),TEXT("groups"),2,16);
    const auto& List=Items(Data,TEXT("groups"));
    if(!List.Num())D.Label(582,346,TEXT("Ingen planlagte turer ennå."),21,Muted);
    for(int j=0;j<5 && List.IsValidIndex(Offset+j);++j){
        auto O=List[Offset+j]->AsObject();
        float Y=294+j*76;
        auto Id=Txt(O,TEXT("id"));
        D.RawLabel(582,Y+16,Txt(O,TEXT("title")),19,Paper,1,364);
        D.Label(582,Y+44,Txt(O,TEXT("start"))+TEXT("   ·   ")+I(int(Num(O,TEXT("count"))))+TEXT(" påmeldt"),16,Muted);
        bool Joined=Yes(O,TEXT("joined"));
        D.Button(953,Y+6,136,43,Joined?TEXT("Meld av"):TEXT("Meld på"),(Joined?TEXT("leave:"):TEXT("signup:"))+Id,0,16);
        D.Button(1098,Y+6,123,43,TEXT("Sykle"),TEXT("join:")+Id,1,16);
        D.Button(1230,Y+6,125,43,TEXT("Avlys"),TEXT("cancelask:")+Id,0,16);
    }
    if(List.Num()>5){
        D.Button(1250,680,45,37,TEXT("↑"),TEXT("scroll:-5"));
        D.Button(1303,680,45,37,TEXT("↓"),TEXT("scroll:5"));
    }
}
