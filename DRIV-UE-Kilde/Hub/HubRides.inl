void SDrivLobby::PaintRoutes(FInk& D)const{
    const bool En=English();
    const auto List=RouteList();
    const Arr& All=Items(Data,TEXT("routes"));
    const Obj O=Find(All,Route);
    if(!O)return;
    D.Label(55,140,TEXT("Velg rute"),42,Paper,2);
    D.RawLabel(620,142,I(List.Num())+(En?TEXT(" routes"):TEXT(" ruter")),17,Muted,1,220,2);
    if(!Gallery.Zoom){
        const auto& Plan2=U2::Selected();
        D.RawButton(259,757,565,36,Plan2.Steps.Num()?TEXT("Trening   /   ")+Plan2.Name:TEXT("Trening   /   Velg intervalløkt"),TEXT("training"),2,16);
        auto& TC2=U2Trainer::Get();
        D.RawButton(836,757,348,36,TC2.Erg?TEXT("ERG   /   ")+I(TC2.Target)+TEXT(" W   ·   Rulle og styre"):TEXT("SIM   /   Rulle og styre"),TEXT("u2control"),0,16);
        D.RawButton(53,757,184,36,MusicOn?(En?TEXT("F8   Music on"):TEXT("F8   Musikk på")):(En?TEXT("F8   Music off"):TEXT("F8   Musikk av")),TEXT("music"),MusicOn&&!MasterOff?2:0,15);
        D.RawButton(1204,757,183,36,MasterOff?(En?TEXT("M   Muted"):TEXT("M   All lyd av")):(En?TEXT("M   Sound on"):TEXT("M   Lyd på")),TEXT("sound"),MasterOff?0:2,15);
    }
    const bool Track=Route==TEXT("ghettodromen"),IsKopparen=Route==TEXT("kopparen");
    const bool Free=Yes(O,TEXT("free"));
    D.Button(652,117,254,46,Txt(Data,TEXT("equipmentName")),TEXT("bikes"),2,17);
    if(!List.IsEmpty() && CanChooseSurface(Route)){
        D.Button(914,117,87,46,TEXT("Asfalt"),TEXT("surface:paved"),Gravel?0:1,16);
        D.Button(1008,117,78,46,TEXT("Grus"),TEXT("surface:gravel"),Gravel?1:0,16);
    }else if(!List.IsEmpty())D.Label(1000,140,Track?TEXT("Trebane"):IsKopparen?TEXT("Asfalt + grus"):BelgianLoop(Route)?TEXT("Asfalt + brostein"):TEXT("Asfalt"),17,Muted,1,168,1);
    const FString Source=CanRide(Data)?(Yes(Data,TEXT("live"))?FString(TEXT("Bluetooth")):I(int(Num(Data,TEXT("watts"))))+TEXT(" W")):
        (En?FString(TEXT("Power source")):FString(TEXT("Syklemodus")));
    D.RawButton(IsOslo()?1238:1096,117,IsOslo()?150:292,46,Source,TEXT("home"),0,17);
    D.Block(53,181,577,563);
    auto Country=[&](float X,float Width,const FString& Name){
        D.RawButton(X,196,Width,42,Translate(Name),TEXT("region:")+Name,Collection.IsEmpty()&&Region==Name?1:0,16);
    };
    Country(68,91,TEXT("Norge"));
    Country(165,91,TEXT("Belgia"));
    Country(262,91,TEXT("Spania"));
    D.RawButton(359,196,120,42,En?TEXT("Favorites"):TEXT("Favoritter"),TEXT("filter:favorites"),Collection==TEXT("favorites")?1:0,16);
    D.RawButton(485,196,130,42,En?TEXT("Recent"):TEXT("Nylig kjørt"),TEXT("filter:recent"),Collection==TEXT("recent")?1:0,16);
    const auto& Order=DisplayOrder();
    auto SortButton=[&](float X,float Width,const TCHAR* Key,const TCHAR* Title){
        const bool Active=Order.Key==Key;
        const bool Hover=D.Hit(X,246,Width,34,FString(TEXT("sort:"))+Key);
        const Col Tone=Active||Hover?Blue:Muted;
        if(Active||Hover)D.Box(X,246,Width,34,Op(Blue,.09f),7);
        D.RawLabel(X+Width-24,263,Title,14,Tone,1,Width-27,2);
        const float C=X+Width-13;
        auto Chevron=[&](float Y,float Dir){
            D.Path({{C-4,Y-Dir*2.f},{C,Y+Dir*2.f},{C+4,Y-Dir*2.f}},Tone,1.8f);
        };
        if(Active)Chevron(263,Order.Descending?1.f:-1.f);
        else{Chevron(260,-1.f);Chevron(266,1.f);}
    };
    SortButton(76,85,TEXT("title"),En?TEXT("ROUTE"):TEXT("RUTE"));
    SortButton(322,95,TEXT("length"),En?TEXT("LENGTH"):TEXT("LENGDE"));
    SortButton(419,96,TEXT("ascent"),En?TEXT("ASCENT"):TEXT("STIGNING"));
    SortButton(519,95,TEXT("done"),En?TEXT("DONE"):TEXT("FULLFØRT"));
    D.Seg(68,281,615,281,Line);
    const int Limit=RoutesPerPage();
    const bool Cards=List.Num()<=5;
    const float Pitch=Cards?444.f/FMath::Max(3,List.Num()):FMath::Min(49.f,447.f/FMath::Min(List.Num(),Limit));
    if(List.Num()>Limit){
        D.Button(230,123,43,36,TEXT("−"),TEXT("scroll:-")+I(Limit));
        D.Button(281,123,43,36,TEXT("+"),TEXT("scroll:")+I(Limit));
    }
    if(!List.Num()){
        if(Collection.IsEmpty()){
            D.RawLabel(341,449,Translate(Region),26,Paper,1,510,1);
            D.RawLabel(341,495,En?TEXT("No routes available yet."):TEXT("Ingen tilgjengelige ruter ennå."),18,Muted,0,510,1);
            return;
        }
        const bool Saved=Collection==TEXT("favorites");
        DrawFavorite(D,341,431,24,Saved?Gold:Blue,false);
        D.RawLabel(341,491,Saved?(En?TEXT("No favorites yet"):TEXT("Ingen favoritter ennå")):
            (En?TEXT("No recent rides"):TEXT("Ingen nylige turer")),24,Paper,1,510,1);
        D.RawLabel(341,532,Saved?(En?TEXT("Select the star beside a route."):TEXT("Trykk på stjernen ved en rute.")):
            (En?TEXT("Your saved rides appear here."):TEXT("Lagrede turer dukker opp her.")),17,Muted,0,510,1);
        D.RawButton(220,586,242,48,En?TEXT("Explore routes"):TEXT("Se ruter"),TEXT("region:")+Txt(O,TEXT("region")),2,17);
        return;
    }
    for(int j=0;j<Limit && List.IsValidIndex(Offset+j);++j){
        const Obj Item=List[Offset+j];
        const FString Id=Txt(Item,TEXT("id"));
        const bool Pick=Id==Route,Done=Yes(Item,TEXT("done")),Saved=Favorites.Contains(Id);
        const float Y=287+Pitch*j,H=Pitch-(Cards?8.f:1.f);
        const float Center=Y+(Cards?21.f:H*.5f);
        if(Id==TEXT("oslo-free")){
            D.Label(96,Center,TEXT("Oslo Free Ride"),16,Muted,1,216);
            D.RawLabel(592,Center,En?TEXT("Coming soon"):TEXT("Kommer snart"),14,Blue,1,225,2);continue;
        }
        const bool Hover=D.Hit(67,Y,548,H,TEXT("route:")+Id);
        if(Pick||Hover||Cards)D.Box(67,Y,548,H,Pick?Op(Blue,.15f):Hover?Line:Panel,Cards?11:6);
        if(Pick)D.Box(67,Y+3,3,H-6,Blue,2);
        const bool StarHover=D.Hit(72,Center-12,22,24,TEXT("favorite:")+Id);
        DrawFavorite(D,83,Center,8,Saved||StarHover?Gold:Op(Muted,.62f),Saved);
        const bool Ronde=BelgianLoop(Id);
        if(Ronde)D.Box(102,Center-5,10,10,LoopColour(Id),5);
        D.Label(Ronde?120:100,Center,Txt(Item,TEXT("title")),Cards?18:16,Pick?Blue:Paper,1,Ronde?200:227);
        D.Label(398,Center,Id==TEXT("ghettodromen")?TEXT("250 m"):Txt(Item,TEXT("km"))+TEXT(" km"),16,Paper,1,70,2);
        D.RawLabel(493,Center,I(int(Num(Item,TEXT("ascent"))))+TEXT(" m"),15,Pick?Blue:Muted,1,80,2);
        if(Done)D.TickMark(561,Center,Mint);
        else D.Seg(557,Center,565,Center,Op(Muted,.5f));
        if(Cards)D.Graph(87,Y+40,506,H-53,Items(Item,TEXT("profile")),Ronde?LoopColour(Id):Pick?Blue:Muted);
    }
    D.Block(652,181,736,563,.97f);
    if(IsOslo()){
        const bool Race=Route==TEXT("enebakk");
        if(!Gallery.Zoom)D.Button(1094,117,136,46,OsloOptions?(En?TEXT("Overview"):TEXT("Oversikt")):(En?TEXT("Options"):TEXT("Turvalg")),TEXT("oslo"),OsloOptions?1:2,17);
        if(OsloOptions){
            D.Label(679,244,Txt(O,TEXT("title")),30,Paper,1,534);
            D.Label(1358,244,Outing==1?TEXT("05.40"):TEXT("OSLO"),15,Blue,1,130,2);
            auto Option=[&](float X,float Y,float Width,const FString& Caption,const FString& Id,bool Active){
                const bool Over=D.Hit(X,Y,Width,37,Id);
                D.Box(X,Y,Width,37,Active?Op(Blue,.22f):Over?Line:Panel,10);
                D.RawLabel(X+Width*.5f,Y+18.5f,Caption,15,Active?Blue:Paper,1,Width-11,1);
            };
            const TCHAR* Events[]={En?TEXT("Normal ride"):TEXT("Vanlig tur"),TEXT("Dawn Patrol"),TEXT("Onsdagstempoen"),TEXT("Tryvann Grand Prix"),TEXT("Søndagsturen"),TEXT("Free Ride")};
            for(int n=0;n<5;n++)Option(680+(n%3)*229,275+43*(n/3),220,Events[n],TEXT("event:")+I(n),n==Outing);
            D.RawLabel(1248,336,En?TEXT("Free Ride · Coming soon"):TEXT("Free Ride · Kommer snart"),14,Muted,1,220,1);
            if(Race){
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
            Option(680,585,330,Drone?TEXT("Drone    ·    På"):TEXT("Drone    ·    Av"),TEXT("drone"),Drone);
            if(Race)D.RawLabel(1188,604,En?TEXT("No traffic"):TEXT("Ingen biltrafikk"),15,Muted,1,338,1);
            else Option(1019,585,338,TEXT("Ghost Rider   ·   ")+RivalName(GhostMode()),TEXT("rival"),GhostMode()!=0);
            if(Race)D.RawLabel(680,644,En?TEXT("Tab   Map     Y   Replay     N   Drone     K   Records"):TEXT("Tab   Kart      Y   Høydepunkter      N   Drone      K   Rekorder"),14,Muted,0,680);
            else D.RawLabel(680,644,En?TEXT("Tab   Map     Y   Replay     N   Drone     K   Records"):TEXT("Tab   Kart      Y   Høydepunkter      N   Drone      K   Rekorder"),14,Muted,0,680);
            D.Button(680,665,212,58,En?TEXT("Back"):TEXT("Tilbake"),TEXT("oslo"));
            D.Button(906,665,453,58,CanRide(Data)?TEXT("Start tur"):TEXT("Velg syklemodus"),TEXT("start"),1,21);
            return;
        }
    }
    if(BelgianLoop(Route)){
        D.Box(680,201,5,30,LoopColour(Route),2);
        D.RawLabel(698,216,TEXT("Ronde van Vlaanderen   /   ")+Txt(O,TEXT("title")),24,Paper,2,466);
    }else D.Label(679,216,Txt(O,TEXT("title")),30,Paper,2,449);
    const bool Starred=Favorites.Contains(Route);
    const bool Highlight=D.Hit(1183,196,176,40,TEXT("favorite"));
    D.Box(1183,196,176,40,Highlight?Line:Starred?Op(Gold,.13f):Panel,11);
    DrawFavorite(D,1207,216,11,Starred?Gold:Muted,Starred);
    D.RawLabel(1227,216,Starred?(En?TEXT("In favorites"):TEXT("I favoritter")):(En?TEXT("Favorite"):TEXT("Favoritt")),16,Starred?Gold:Paper,1,116);
    Gallery.Pair(D);
    PaintMap(D,O,1078,249,281,193,false);
    FString A=Txt(O,TEXT("description")),B;
    for(const auto& Guide:RideGuide)if(Route==Guide.Id){
        A=English()?Guide.EnFirst:Guide.First;
        B=English()?Guide.EnSecond:Guide.Second;break;
    }
    if(B.IsEmpty()){
        A=English()?Translate(A):A;
        int32 Split=A.Find(TEXT(". "),ESearchCase::CaseSensitive);
        if(Split<0)Split=A.Find(TEXT(", "),ESearchCase::CaseSensitive);
        if(Split<0 && A.Len()>62)Split=A.Left(48).Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromEnd);
        if(Split>0){B=A.Mid(Split+1).TrimStart();A=A.Left(Split+1);}
    }
    D.RawLabel(680,467,A,17,Paper,0,680);
    D.RawLabel(680,490,B,17,Muted,0,680);
    auto Value=[&](float X,const FString& Label,const FString& Text){
        D.Label(X,522,Label,13,Muted,1,175);
        D.Label(X,548,Text,23,Paper,1,175);
    };
    Value(680,Track?TEXT("RUNDELENGDE"):Free?TEXT("VEINETT"):TEXT("DISTANSE"),
          Track?FString(TEXT("250 m")):(Free?Decimal(Num(O,TEXT("network"))*.001):Txt(O,TEXT("km")))+TEXT(" km"));
    Value(847,Track?TEXT("RUNDER"):TEXT("STIGNING"),Track?FString(TEXT("Valgfritt")):Free?FString(TEXT("Fritt")):I(int(Num(O,TEXT("ascent"))))+TEXT(" m"));
    const bool Edit=D.Hit(1008,505,351,58,TEXT("planwatts"));
    D.Box(1008,505,351,58,Edit?Line:Panel,9);
    D.RawLabel(1022,521,Track?(En?TEXT("EST. LAP"):TEXT("CA. RUNDETID")):(En?TEXT("EST. TIME"):TEXT("ANSLÅTT TID")),13,Muted,1,151);
    D.RawLabel(1021,545,Estimate(O),21,Blue,1,146);
    D.RawLabel(1338,534,I(PlanningWatts())+TEXT(" W   /   ")+Decimal(FCString::Atod(*Txt(Data,TEXT("kg"))))+TEXT(" kg"),17,Paper,1,160,2);
    D.Arrow(1349,534,Blue,1,4);
    if(!Free){
        D.Graph(680,575,679,53,Items(O,TEXT("profile")),BelgianLoop(Route)?LoopColour(Route):Blue);
        const float Scale=679.f/FMath::Max(1.f,float(Num(O,TEXT("length"))));
        auto MarkPeak=[&](float Metres){
            const float X=680+Scale*Metres;
            D.Seg(X,574,X,628,Op(Gold,.88f),1.6f);
            D.Box(X-3,572,6,6,Gold,3);
        };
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
    if(BelgianLoop(Route))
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
    else if(Region==TEXT("Norge") && !Track)
        D.Label(681,645,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),13,Muted,0,679);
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
    D.Label(54,144,TEXT("Koble til utstyr"),43,Paper,2);
    D.Button(1157,122,224,49,TEXT("Bruk manuell watt"),TEXT("home"));
    D.Block(53,208,663,536);
    D.Label(85,252,Yes(Data,TEXT("scan"))?TEXT("Søker etter enheter …"):TEXT("Bluetooth"),24,Paper,1);
    D.Button(544,232,140,42,TEXT("Søk på nytt"),TEXT("scan"),2,16);
    const auto& List=Items(Data,TEXT("devices"));
    for(int j=0;j<5 && List.IsValidIndex(Offset+j);++j){
        Obj O=List[Offset+j]->AsObject();FString Type=Txt(O,TEXT("type"));
        float Y=291+j*75;bool On=Yes(O,TEXT("connected"));
        D.Box(75,Y,619,69,Panel,11);
        D.Label(93,Y+20,Device(Type),14,On?Mint:Blue,1);
        D.RawLabel(93,Y+45,Txt(O,TEXT("name")),18,Paper,1,431);
        D.Button(550,Y+13,128,43,On?TEXT("Koble fra"):TEXT("Koble til"),On?TEXT("disconnect:")+Type:TEXT("connect:")+Type+TEXT(":")+Txt(O,TEXT("id")),On?0:1,16);
    }
    if(!List.Num()){
        D.Label(85,347,TEXT("Tråkk noen sekunder for å vekke rulla."),20,Paper,1);
        D.Label(85,389,TEXT("Lukk andre apper som er koblet til utstyret."),17,Muted);
        int j=0;
        for(const TCHAR* Key:{TEXT("trainerError"),TEXT("heartError"),TEXT("barsError")})
            D.Label(85,460+45*j++,Txt(Data,Key),16,Gold,0,586);
    }
    D.Label(85,698,TEXT("Pulsbelte og girknapper er valgfritt."),16,Muted);
    if(List.Num()>5){
        D.Button(580,679,43,38,TEXT("↑"),TEXT("scroll:-5"));
        D.Button(635,679,43,38,TEXT("↓"),TEXT("scroll:5"));
    }
    D.Block(736,208,652,536);
    bool RollerReady=Yes(Data,TEXT("live"));
    D.Label(771,253,RollerReady?TEXT("Rulla er klar"):TEXT("Venter på watt"),24,RollerReady?Mint:Paper,1);
    int j=0;
    for(const auto* Key:{TEXT("power"),TEXT("cadence"),TEXT("hr")}){
        const TCHAR* Stats[]={TEXT("WATT"),TEXT("RPM"),TEXT("PULS")};
        D.Statistic(771+j*194,310,Stats[j],Num(Data,Key)>0||(!j&&RollerReady)?I(int(Num(Data,Key))):TEXT("–"),175,Paper,34);++j;
    }
    D.Label(771,409,TEXT("Motstand"),17,Paper,1);
    D.Button(926,386,190,44,TEXT("Kun målinger"),TEXT("grade:0"),Num(Data,TEXT("grade"))==0?1:0,16);
    D.Button(1127,386,208,44,TEXT("Styr rulla"),TEXT("grade:100"),Num(Data,TEXT("grade"))>0?1:0,16);
    D.Label(771,460,Txt(Data,TEXT("gradeStatus")),15,Muted,0,555);
    D.Label(771,518,TEXT("Gir  ")+I(int(Num(Data,TEXT("gear")))),20,Paper,1);
    D.Button(911,495,56,44,TEXT("−"),TEXT("gear:-1"));
    D.Button(978,495,56,44,TEXT("+"),TEXT("gear:1"));
    D.Button(1051,495,284,44,TEXT("F4   Rulle og styre"),TEXT("u2control"),2,16);
    D.Label(771,580,Txt(Data,TEXT("barsStatus")),16,Muted,0,560);
    if(AwaitDevice){
        D.Label(771,616,Txt(Find(Items(Data,TEXT("routes")),Route),TEXT("title")),17,Blue,1,545);
        D.Button(771,650,578,59,RollerReady?(PendingSetup==TEXT("resume")?(English()?TEXT("Resume ride"):TEXT("Fortsett økt")):TEXT("Start tur")):TEXT("Venter på signal fra rulla"),RollerReady?TEXT("readysetup"):TEXT(""),1,21);
    }else D.Button(771,650,578,59,RollerReady?TEXT("Velg rute"):TEXT("Venter på signal fra rulla"),RollerReady?TEXT("routes"):TEXT(""),1,21);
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
