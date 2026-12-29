void SDrivLobby::PaintRoutes(FInk& D)const{
    D.Label(55,144,TEXT("Velg rute"),43,Paper,2);
    if(!Gallery.Zoom){
        D.RawButton(53,757,184,36,MusicOn?(English()?TEXT("F8   Music on"):TEXT("F8   Musikk på")):(English()?TEXT("F8   Music off"):TEXT("F8   Musikk av")),TEXT("music"),MusicOn&&!MasterOff?2:0,15);
        D.RawButton(1204,757,183,36,MasterOff?(English()?TEXT("M   Muted"):TEXT("M   All lyd av")):(English()?TEXT("M   Sound on"):TEXT("M   Lyd på")),TEXT("sound"),MasterOff?0:2,15);
    }
    const auto List=RouteList();
    const Arr& All=Items(Data,TEXT("routes"));
    const bool ByDone=RouteSort==TEXT("done"),ByGain=RouteSort==TEXT("ascent");
    const bool En=English();
    auto SortButton=[&](float Left,float Width,const TCHAR* Key,const TCHAR* Title){
        const bool Active=RouteSort==Key;
        const bool Hover=D.Hit(Left,122,Width,49,FString(TEXT("sort:"))+Key);
        const Col Tone=Active?Ink:Hover?Blue:Muted;
        D.Box(Left,122,Width,49,Active?(Hover?Paper:Blue):(Hover?Line:Panel),14);
        D.RawLabel(Left+(Width-24)*.5f,146,Title,17,Active?Ink:Paper,1,Width-46,1);
        const float X=Left+Width-24;
        auto Chevron=[&](float Y,float Dir){
            D.Seg(X-5,Y-Dir*2.5f,X,Y+Dir*2.5f,Tone,2.f);
            D.Seg(X,Y+Dir*2.5f,X+5,Y-Dir*2.5f,Tone,2.f);
        };
        if(Active)Chevron(146,(ByDone!=ReverseSort)?1.f:-1.f);
        else{Chevron(142,-1.f);Chevron(151,1.f);}
    };
    SortButton(831,163,TEXT("length"),En?TEXT("Length"):TEXT("Lengde"));
    SortButton(1004,195,TEXT("ascent"),En?TEXT("Elevation gain"):TEXT("Høydemeter"));
    SortButton(1209,178,TEXT("done"),En?TEXT("Completed"):TEXT("Fullført"));

    D.Block(53,208,577,538);
    D.Label(79,246,Region.ToUpper()+TEXT("   /   ")+I(List.Num())+TEXT(" RUTER"),15,Blue,1,373);
    if(!RouteSort.IsEmpty()){
        const TCHAR* Order=ByDone?
            (ReverseSort?(En?TEXT("Unfinished first"):TEXT("Ikke fullført først")):(En?TEXT("Completed first"):TEXT("Fullført først"))):
            ByGain?(ReverseSort?(En?TEXT("Most climbing first"):TEXT("Flest høydemeter først")):(En?TEXT("Least climbing first"):TEXT("Færrest høydemeter først"))):
            (ReverseSort?(En?TEXT("Longest first"):TEXT("Lengst først")):(En?TEXT("Shortest first"):TEXT("Kortest først")));
        D.RawLabel(349,246,Order,14,Blue,1,List.Num()>RoutesPerPage()?141:254);
    }
    const int Limit=RoutesPerPage();
    const bool Compact=Limit>=10;
    const float Pitch=Compact?458.f/Limit:64.f;
    if(List.Num()>Limit){
        D.Button(497,227,47,37,TEXT("↑"),TEXT("scroll:-")+I(Limit));
        D.Button(554,227,47,37,TEXT("↓"),TEXT("scroll:")+I(Limit));
    }
    for(int j=0;j<Limit&&List.IsValidIndex(Offset+j);++j){
        Obj O=List[Offset+j];FString Id=Txt(O,TEXT("id"));
        float Y=278+Pitch*j;bool Pick=Id==Route;
        if(Id==TEXT("oslo-free")){
            const float Mid=Y+(Pitch-4)*.5f;
            D.Label(86,Mid,TEXT("Oslo Free Ride"),18,Muted,1,250);
            D.RawLabel(573,Mid,En?TEXT("Coming soon"):TEXT("Kommer snart"),15,Blue,1,213,2);
            continue;
        }
        bool Hover=D.Hit(67,Y,548,Pitch-4,TEXT("route:")+Id);
        if(Pick||Hover)D.Box(67,Y,548,Pitch-4,Pick?Op(Blue,.15f):Panel,13);
        const float Center=Y+(Pitch-4)*.5f;
        if(Pick)D.Box(68,Y+(Compact?4.f:10.f),4,Compact?26.f:40.f,Blue,2);
        if(Compact){
            D.Label(86,Center,Txt(O,TEXT("title")),18,Pick?Blue:Paper,1,252);
            if(ByGain)D.RawLabel(349,Center,I(int(Num(O,TEXT("ascent"))))+TEXT(" m"),15,Pick?Blue:Paper,1,134);
            else if(ByDone){
                const bool Done=Yes(O,TEXT("done"));
                D.RawLabel(349,Center,Done?(En?TEXT("Completed"):TEXT("Fullført")):(En?TEXT("Unfinished"):TEXT("Ikke fullført")),14,Done?Mint:Muted,0,134);
            }else D.Label(349,Center,Txt(O,TEXT("type")),14,Muted,0,134);
        }else{
            D.Label(86,Y+19,Txt(O,TEXT("title")),19,Pick?Blue:Paper,1,350);
            D.Label(86,Y+42,Txt(O,TEXT("type")),14,Muted,0,324);
        }
        D.Label(573,Center,Id==TEXT("ghettodromen")?TEXT("250 m"):Yes(O,TEXT("free"))?TEXT("Fritt"):Txt(O,TEXT("km"))+TEXT(" km"),Compact?17:18,Paper,1,Compact?80:102,2);
        if(Yes(O,TEXT("done")))D.TickMark(593,Center,Mint);
    }
    const Obj O=Find(All,Route);
    if(!O)return;
    D.Block(652,208,736,538,.91f);
    if(IsOslo()){
        const bool Race=Route==TEXT("enebakk");
        if(!Gallery.Zoom)D.Button(676,122,143,49,OsloOptions?(En?TEXT("Overview"):TEXT("Oversikt")):TEXT("Oslo Live"),TEXT("oslo"),OsloOptions?2:1,17);
        if(OsloOptions){
            D.Label(679,244,Txt(O,TEXT("title")),30,Paper,1,534);
            D.Label(1358,244,Outing==1?TEXT("05.40"):TEXT("OSLO LIVE"),15,Blue,1,130,2);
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
                const TCHAR* About[]={En?TEXT("Pass other riders or follow their wheel."):TEXT("Møt andre syklister og legg deg på hjul."),TEXT("05.40   /   Dildonissen   ·   Frislipp ved Svartskog   ·   Kaffe etter mål"),TEXT("Maridalen   /   Tempo med enkeltstart"),TEXT("Gressbanen   /   Først opp til Tryvannstårnet"),TEXT("Sørkedalen   /   Rolig fellestur med føringer")};
                D.RawLabel(680,388,About[Outing],17,Paper,1,675);
                Option(680,419,330,Pace?TEXT("Gruppe 1    ·    27–29 km/t"):TEXT("Gruppe 2    ·    25 km/t"),TEXT("pace"),true);
                Option(1019,419,338,Outing?TEXT("Felt    ·    Arrangement"):Riders?TEXT("Andre syklister    ·    På"):TEXT("Andre syklister    ·    Av"),TEXT("riders"),Riders||Outing);
            }
            const TCHAR* Weathers[]={TEXT("Opphold"),TEXT("Regn"),TEXT("Tåke"),TEXT("Skiftende")};
            const TCHAR* Seasons[]={TEXT("Sommer"),TEXT("Høst"),TEXT("Vinter"),TEXT("Vår")};
            const TCHAR* Skies[]={TEXT("Dry"),TEXT("Rain"),TEXT("Fog"),TEXT("Changing")};
            const TCHAR* Months[]={TEXT("Summer"),TEXT("Autumn"),TEXT("Winter"),TEXT("Spring")};
            for(int n=0;n<4;n++){
                Option(680+n*172,493,163,En?Skies[n]:Weathers[n],TEXT("sky:")+I(n),Sky==n);
                Option(680+n*172,538,163,En?Months[n]:Seasons[n],TEXT("season:")+I(n),Season==n);
            }
            Option(680,585,330,Drone?TEXT("Drone    ·    På"):TEXT("Drone    ·    Av"),TEXT("drone"),Drone);
            if(Race)D.RawLabel(1188,604,En?TEXT("No traffic"):TEXT("Ingen biltrafikk"),15,Muted,1,338,1);
            else Option(1019,585,338,ShowGhost?TEXT("Ghost    ·    På"):TEXT("Ghost    ·    Av"),TEXT("ghost"),ShowGhost);
            if(Race)D.RawLabel(680,644,En?TEXT("Tab   Map     Y   Replay     N   Drone     K   Records"):TEXT("Tab   Kart      Y   Høydepunkter      N   Drone      K   Rekorder"),14,Muted,0,680);
            else D.RawLabel(680,644,En?TEXT("G   Riders     L   Lead     Y   Replay     N   Drone     K   Records"):TEXT("G   Felt      L   Ta føring      Y   Høydepunkter      N   Drone      K   Rekorder"),14,Muted,0,680);
            D.Button(680,665,212,58,En?TEXT("Back"):TEXT("Tilbake"),TEXT("oslo"));
            D.Button(906,665,453,58,CanRide(Data)?TEXT("Start tur"):TEXT("Velg syklemodus"),TEXT("start"),1,21);
            return;
        }
    }
    D.Label(679,243,Txt(O,TEXT("title")),32,Paper,1,475);
    D.Label(1357,245,Txt(O,TEXT("type")).ToUpper(),15,Blue,1,190,2);
    Gallery.Pair(D);
    bool Free=Yes(O,TEXT("free"));
    const bool Track=Route==TEXT("ghettodromen");
    const bool IsKopparen=Route==TEXT("kopparen");
    D.Button(293,122,275,49,Txt(Data,TEXT("equipmentName")),TEXT("bikes"),2,17);
    if(IsOslo() && !FixedAsphalt(Route))D.Button(578,122,90,49,Gravel?TEXT("Grus"):TEXT("Asfalt"),Gravel?TEXT("surface:paved"):TEXT("surface:gravel"),2,16);
    else if(IsOslo())D.Label(621,146,TEXT("Asfalt"),16,Muted,1,95,1);
    else if(Track)D.Label(695,146,TEXT("Trebane"),17,Muted,1,196,1);
    else if(FixedAsphalt(Route))D.Label(695,146,TEXT("Asfalt"),17,Muted,1,196,1);
    else if(IsKopparen)D.Label(695,146,TEXT("Asfalt + grus"),17,Muted,1,196,1);
    else{
        D.Button(581,122,111,49,TEXT("Asfalt"),TEXT("surface:paved"),Gravel?0:1,17);
        D.Button(700,122,105,49,TEXT("Grus"),TEXT("surface:gravel"),Gravel?1:0,17);
    }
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
    auto Value=[&](float X,const FString& Label,const FString& Text,Col Tone){
        D.Label(X,523,Label,13,Muted,1,216);
        D.Label(X,548,Text,24,Tone,1,216);
    };
    Value(680,Track?TEXT("RUNDELENGDE"):Free?TEXT("VEINETT"):TEXT("DISTANSE"),
          Track?FString(TEXT("250 m")):(Free?Decimal(Num(O,TEXT("network"))*.001):Txt(O,TEXT("km")))+TEXT(" km"),Paper);
    Value(908,Track?TEXT("RUNDER"):TEXT("STIGNING"),Track?FString(TEXT("Valgfritt")):Free?FString(TEXT("Fritt")):I(int(Num(O,TEXT("ascent"))))+TEXT(" m"),Paper);
    Value(1136,TEXT("MODUS"),CanRide(Data)?(Yes(Data,TEXT("live"))?FString(TEXT("Bluetooth")):I(int(Num(Data,TEXT("watts"))))+TEXT(" W")):FString(TEXT("Velg først")),Blue);
    if(Track){
        TArray<FVector2f> Oval;
        for(int j=0;j<=100;++j){
            const FVector P=Velodrome::At(2.5*j);
            Oval.Emplace(790.f+float(P.X)*.014f,606.f+float(P.Y)*.014f);
        }
        D.Path(Oval,Op(Gold,.66f),9);D.Path(Oval,Ink,6);D.Path(MoveTemp(Oval),Blue,3);
        D.Label(925,605,TEXT("Trebane med opptil 43° dosering"),18,Paper);
    }else if(Free){
        D.Box(680,576,679,54,Panel,12);
        D.Label(698,603,TEXT("Velg vei ved kryssene. Du bestemmer selv når turen er ferdig."),17,Paper,0,642);
    }else{
        D.Graph(680,575,679,53,Items(O,TEXT("profile")),Blue);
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
        if(Route==TEXT("sorkedalen"))MarkPeak(22854);
        if(Route==TEXT("ring3"))D.Seg(680+5020*Scale,628,680+11568*Scale,628,Gold,3);
        if(IsKopparen)D.Seg(680+4666*Scale,628,1359,628,Gold,3);
    }
    if(Route==TEXT("enebakk"))
        D.RawLabel(681,645,TEXT("IK Hero   /   Enebakk Rundt     ·     © OpenStreetMap-bidragsytere / ODbL"),13,Muted,0,679);
    else if(FixedAsphalt(Route))
        D.Label(681,645,TEXT("Statens vegvesen / NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),13,Muted,0,679);
    else if(IsKopparen)
        D.Label(681,645,TEXT("Bearbeidet fra Statens vegvesen (NVDB, NLOD 2.0) og Kartverket (DTM1/DOM1, CC BY 4.0)"),13,Muted,0,679);
    else if(Region==TEXT("Norge") && !Track)
        D.Label(681,645,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),13,Muted,0,679);
    if(IsOslo() && Outing)D.Button(680,665,212,58,TEXT("Arrangement"),TEXT("oslo"));
    else if(Region==TEXT("Norge"))D.Button(680,665,212,58,TEXT("Vis ruten"),TEXT("preview:")+Route);
    else D.Button(680,665,212,58,TEXT("Syklemodus"),TEXT("home"));
    bool Ok=Yes(O,TEXT("installed"));
    D.Button(906,665,453,58,!Ok?TEXT("Spillfiler mangler"):CanRide(Data)?TEXT("Start tur"):TEXT("Velg syklemodus"),Ok?TEXT("start"):TEXT(""),1,21);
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
    D.Label(771,409,TEXT("Bakkemotstand"),17,Paper,1);
    for(int n=0;n<3;++n)D.Button(1006+113*n,386,99,44,I(n*50)+TEXT(" %"),TEXT("grade:")+I(n*50),Num(Data,TEXT("grade"))==n*50?1:0,16);
    D.Label(771,460,Txt(Data,TEXT("gradeStatus")),15,Muted,0,555);
    D.Label(771,518,TEXT("Gir  ")+I(int(Num(Data,TEXT("gear")))),20,Paper,1);
    D.Button(911,495,56,44,TEXT("−"),TEXT("gear:-1"));
    D.Button(978,495,56,44,TEXT("+"),TEXT("gear:1"));
    bool Learn=Yes(Data,TEXT("learning"));
    D.Button(1051,495,284,44,Learn?TEXT("Stopp kalibrering"):TEXT("Kalibrer girknapper"),Learn?TEXT("learn:0"):TEXT("learn:1"),2,16);
    D.Label(771,580,Txt(Data,TEXT("barsStatus")),16,Muted,0,560);
    D.Button(771,650,578,59,RollerReady?TEXT("Velg rute"):TEXT("Venter på signal fra rulla"),RollerReady?TEXT("routes"):TEXT(""),1,21);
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
