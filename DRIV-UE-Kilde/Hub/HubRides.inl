void SDrivLobby::PaintRoutes(FInk& D)const{
    D.Label(55,144,TEXT("Velg rute"),43,Paper,2);
    TArray<FString> Worlds;
    TArray<Obj> List;
    const Arr& All=Items(Data,TEXT("routes"));
    for(const auto& Item:All){
        Obj O=Item->AsObject();FString Name=Txt(O,TEXT("region"));
        Worlds.AddUnique(Name);if(Name==Region)List.Add(O);
    }
    for(int j=0;j<Worlds.Num();++j)D.Button(825+187*j,122,178,49,Worlds[j],TEXT("region:")+Worlds[j],Region==Worlds[j]?1:0,17);
    D.Block(53,208,577,538);
    D.Label(79,246,Region.ToUpper()+TEXT("   /   ")+I(List.Num())+TEXT(" RUTER"),15,Blue,1,373);
    const int Limit=RoutesPerPage();
    if(List.Num()>Limit){
        D.Button(497,227,47,37,TEXT("↑"),TEXT("scroll:-")+I(Limit));
        D.Button(554,227,47,37,TEXT("↓"),TEXT("scroll:")+I(Limit));
    }
    for(int j=0;j<Limit&&List.IsValidIndex(Offset+j);++j){
        Obj O=List[Offset+j];FString Id=Txt(O,TEXT("id"));
        const float Pitch=Limit==8?57.f:64.f;
        float Y=278+Pitch*j;bool Pick=Id==Route;
        bool Hover=D.Hit(67,Y,548,Pitch-4,TEXT("route:")+Id);
        if(Pick||Hover)D.Box(67,Y,548,Pitch-4,Pick?Op(Blue,.15f):Panel,13);
        if(Pick)D.Box(68,Y+10,4,40,Blue,2);
        D.Label(86,Y+19,Txt(O,TEXT("title")),19,Pick?Blue:Paper,1,350);
        D.Label(86,Y+42,Txt(O,TEXT("type")),14,Muted,0,324);
        D.Label(573,Y+30,Id==TEXT("ghettodromen")?TEXT("250 m"):Yes(O,TEXT("free"))?TEXT("Fritt"):Txt(O,TEXT("km"))+TEXT(" km"),18,Paper,1,102,2);
        if(Yes(O,TEXT("done")))D.TickMark(593,Y+30,Mint);
    }
    const Obj O=Find(All,Route);
    if(!O)return;
    D.Block(652,208,736,538,.91f);
    D.Label(692,255,Region.ToUpper()+TEXT("     /     ")+Txt(O,TEXT("type")).ToUpper(),16,Blue,1,630);
    D.Label(690,304,Txt(O,TEXT("title")),38,Paper,1,659);
    bool Free=Yes(O,TEXT("free"));
    const bool Track=Route==TEXT("ghettodromen");
    const bool IsKopparen=Route==TEXT("kopparen");
    D.Button(293,122,275,49,Txt(Data,TEXT("equipmentName")),TEXT("bikes"),2,17);
    if(Track)D.Label(695,146,TEXT("Trebane"),17,Muted,1,196,1);
    else if(Route==TEXT("sorkedalen"))D.Label(695,146,TEXT("Asfalt"),17,Muted,1,196,1);
    else if(IsKopparen)D.Label(695,146,TEXT("Asfalt + grus"),17,Muted,1,196,1);
    else{
        D.Button(581,122,111,49,TEXT("Asfalt"),TEXT("surface:paved"),Gravel?0:1,17);
        D.Button(700,122,105,49,TEXT("Grus"),TEXT("surface:gravel"),Gravel?1:0,17);
    }
    if(Track)D.Statistic(692,367,TEXT("RUNDELENGDE"),TEXT("250 m"),200);
    else D.Statistic(692,367,Free?TEXT("VEINETT"):TEXT("DISTANSE"),(Free?Decimal(Num(O,TEXT("network"))*.001):Txt(O,TEXT("km")))+TEXT(" km"),200);
    if(Track)D.Statistic(907,367,TEXT("RUNDER"),TEXT("Valgfritt"),192);
    else D.Statistic(907,367,TEXT("STIGNING"),Free?TEXT("Fritt"):I(int(Num(O,TEXT("ascent"))))+TEXT(" m"),192);
    D.Statistic(1123,367,TEXT("MODUS"),CanRide(Data)?(Yes(Data,TEXT("live"))?TEXT("Bluetooth"):I(int(Num(Data,TEXT("watts"))))+TEXT(" W")):TEXT("Velg først"),208,Blue);
    if(Track){
        D.Box(690,447,657,122,Panel,14);
        TArray<FVector2f> Oval;
        for(int n=0;n<=100;++n){
            const FVector P=Velodrome::At(2.5*n);
            Oval.Emplace(825.f+float(P.X)*.018f,508.f+float(P.Y)*.018f);
        }
        D.Path(Oval,Op(Gold,.66f),12);
        D.Path(Oval,Ink,7);
        D.Path(MoveTemp(Oval),Blue,3);
        D.Seg(825,540,825,560,Paper,4);
        D.Arrow(858,550,Mint);
        D.Label(968,484,TEXT("Valle Hovin"),24,Paper,1);
        D.Label(968,515,TEXT("Trebane med opptil 43° dosering"),17,Muted);
        D.Label(968,540,TEXT("4 runder per kilometer"),17,Muted);
    }
    else if(IsKopparen){
        D.Graph(695,454,649,100,Items(O,TEXT("profile")),Blue);
        const float Split=695.f+649.f*float(Kopparen::GravelStart/(2.*(Kopparen::Stations-1)));
        D.Seg(Split,454,Split,559,Op(Gold,.56f),1.5f);
        D.Seg(695,559,Split-2,559,Blue,4);
        D.Seg(Split+2,559,1344,559,Gold,4);
        D.Label((695+Split)*.5f,578,TEXT("Asfalt til 4,67 km"),15,Blue,1,280,1);
        D.Label((1344+Split)*.5f,578,TEXT("Grus til mål"),15,Gold,1,280,1);
    }
    else if(Route==TEXT("sorkedalen")){
        D.Graph(695,454,649,100,Items(O,TEXT("profile")),Blue);
        const float Gate=1344.f-649.f*5994.f/float(Num(O,TEXT("length")));
        D.Seg(Gate,451,Gate,559,Gold,2);
        D.Label(695,576,TEXT("Via parkeringen tilbake til Olaf Bulls vei"),15,Muted,0,420);
        D.Label(1120,576,TEXT("Tryvann  •  5,56 km"),15,Gold,1,224,2);
    }
    else if(!Free)D.Graph(695,454,649,108,Items(O,TEXT("profile")),Blue);
    else{
        D.Box(690,447,657,122,Panel,14);
        D.Label(716,486,TEXT("Fri sykling på Solerna"),24,Paper,1);
        D.Label(716,531,TEXT("Velg vei ved kryssene. Du bestemmer selv når turen er ferdig."),18,Muted,0,591);
    }
    D.Label(692,607,Txt(O,TEXT("description")),17,Muted,0,659);
    if(Route==TEXT("sorkedalen"))
        D.Label(692,632,TEXT("Statens vegvesen / NVDB  ·  © Kartverket  ·  © OpenStreetMap-bidragsytere / ODbL"),13,Muted,0,659);
    else if(IsKopparen)
        D.Label(692,632,TEXT("Bearbeidet fra Statens vegvesen (NVDB, NLOD 2.0) og Kartverket (DTM1/DOM1, CC BY 4.0)"),13,Muted,0,659);
    else if(Region==TEXT("Norge") && !Track)
        D.Label(692,632,TEXT("Kartdata © OpenStreetMap-bidragsytere  /  ODbL  ·  BRouter"),13,Muted,0,659);
    if(Region==TEXT("Norge"))D.Button(691,650,212,59,TEXT("Vis ruten"),TEXT("preview:")+Route);
    else D.Button(691,650,212,59,TEXT("Syklemodus"),TEXT("home"));
    bool Ok=Yes(O,TEXT("installed"));
    D.Button(918,650,429,59,!Ok?TEXT("Spillfiler mangler"):CanRide(Data)?TEXT("Start tur"):TEXT("Velg syklemodus"),Ok?TEXT("start"):TEXT(""),1,21);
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
