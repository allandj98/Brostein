void SDrivLobby::PaintHistory(FInk& D)const{
    const auto& A=Items(Data,DiarySource==1?TEXT("diaryTrainer"):DiarySource==2?TEXT("diaryManual"):TEXT("diary"));
    D.Label(55,144,TEXT("Treningsdagbok"),43,Paper,2);
    D.Button(842,119,140,45,TEXT("Alle turer"),TEXT("diaryfilter:0"),DiarySource==0?1:0,16);
    D.Button(990,119,177,45,TEXT("Rulle  ·  ")+I(Items(Data,TEXT("diaryTrainer")).Num()),TEXT("diaryfilter:1"),DiarySource==1?1:0,16);
    D.Button(1175,119,210,45,TEXT("Manuell test  ·  ")+I(Items(Data,TEXT("diaryManual")).Num()),TEXT("diaryfilter:2"),DiarySource==2?1:0,16);
    D.Label(57,184,DiarySource==1?TEXT("Rulle   ·   ")+Txt(Data,TEXT("trainerTotal")):
            DiarySource==2?TEXT("Manuell test   ·   ")+Txt(Data,TEXT("manualTotal")):
            TEXT("Rulle   ·   ")+Txt(Data,TEXT("trainerTotal"))+TEXT("        Manuell test   ·   ")+Txt(Data,TEXT("manualTotal")),16,Muted,0,1100);
    D.Block(53,206,1336,536);
    if(!A.Num()){
        D.Label(720,373,DiarySource==0?TEXT("Din første tur starter her"):TEXT("Ingen turer i dette utvalget"),34,Paper,1,970,1);
        D.Label(720,438,TEXT("Velg «Avslutt og lagre tur» i pausemenyen for å se statistikk og hente FIT-filen."),19,Muted,0,1050,1);
        D.Button(543,523,354,59,TEXT("Velg rute"),TEXT("routes"),1);
        return;
    }
    for(int j=0;j<7&&A.IsValidIndex(j+JournalOffset);++j){
        Obj O=A[JournalOffset+j]->AsObject(); float Y=226+j*66;
        FString Id=Txt(O,TEXT("id"));
        bool Over=D.Hit(72,Y,1188,62,TEXT("detail:")+Id);
        if(Over)D.Box(72,Y,1188,62,Panel,12);
        D.Label(94,Y+31,Txt(O,TEXT("name")),20,Paper,1,350);
        D.Label(456,Y+31,Txt(O,TEXT("detail")),17,Yes(O,TEXT("trainer"))?Mint:Muted,0,432);
        D.Label(907,Y+31,Txt(O,TEXT("meta")),16,Blue,1,317);
        D.Arrow(1245,Y+31,Blue);
        D.Button(1272,Y+10,91,42,TEXT("FIT"),TEXT("fit:")+Id,2,16);
    }
    if(A.Num()>7){
        if(JournalOffset>0)D.Button(91,690,140,37,TEXT("Nyere"),TEXT("scroll:-7"),0,16);
        D.Label(720,709,I(JournalOffset+1)+TEXT("–")+I(FMath::Min(JournalOffset+7,A.Num()))+TEXT(" / ")+I(A.Num()),15,Muted,1,200,1);
        if(JournalOffset+7<A.Num())D.Button(1226,690,140,37,TEXT("Eldre"),TEXT("scroll:7"),0,16);
    }
}
// The duration columns correspond to standard testing intervals. Keep
// the ride and personal records on one common vertical power scale.
static void PaintPowerCurve(FInk& D,const Obj& Ride){
    const auto& Set=Items(Ride,TEXT("powerCurve"));
    double Highest=0.;bool Measured=false;
    for(const auto& Item:Set){
        const auto Row=Item->AsObject();
        Highest=FMath::Max(Highest,FMath::Max(Num(Row,TEXT("watts"),-1),Num(Row,TEXT("best"),-1)));
        Measured|=Num(Row,TEXT("watts"),-1)>=0.;
    }
    if(!Measured){
        D.Label(472,540,TEXT("Ingen sammenhengende wattmåling på ett sekund"),18,Muted,0,672,1);
        return;
    }
    D.Label(86,430,TEXT("Økta  /  W"),15,Blue,1,140);
    if(Yes(Ride,TEXT("statsTrainer")))D.Label(225,430,TEXT("Rekord på rulle  /  W"),15,Mint,1,315);
    D.Label(857,430,TEXT("Kun sammenhengende innsats"),14,Muted,0,303,2);
    for(int j=0;j<=3;j++)D.Seg(86,462+j*34,856,462+j*34,Op(Muted,.17f));
    TArray<FVector2f> RideLine,BestLine;
    const float Scale=102.f/FMath::Max(1.f,float(Highest));
    for(int j=0;j<Set.Num();j++){
        const auto Row=Set[j]->AsObject();
        const float X=116+j*64;
        const float Peak=float(Num(Row,TEXT("watts"),-1)),High=float(Num(Row,TEXT("best"),-1));
        if(High>=0)BestLine.Emplace(X,564.f-High*Scale);
        if(Peak>=0){
            RideLine.Emplace(X,564.f-Peak*Scale);
            D.Box(X-14,564.f-Peak*Scale,28,Peak*Scale,Op(Blue,.13f),3);
            D.Box(X-4,560.f-Peak*Scale,8,8,Blue,4);
        }
        D.Label(X,582,Txt(Row,TEXT("name")),13,Muted,1,59,1);
        D.Label(X,605,Txt(Row,TEXT("value")),17,Blue,1,58,1);
        D.Label(X,629,Txt(Row,TEXT("record")),15,Mint,1,58,1);
    }
    if(BestLine.Num()>1)D.Path(MoveTemp(BestLine),Op(Mint,.78f),1.7f);
    if(RideLine.Num()>1)D.Path(MoveTemp(RideLine),Blue,2.8f);
}
static void PaintZoneTimes(FInk& D,const Obj& Ride,bool Pulse){
    const auto& Set=Items(Ride,Pulse?TEXT("hrZones"):TEXT("zones"));
    int Ftp=int(Num(Ride,TEXT("diaryFtp"),350));
    if(Items(Ride,TEXT("hrZones")).Num()){
        D.Button(85,415,88,32,TEXT("Watt"),TEXT("metric:7"),Pulse?2:1,15);
        D.Button(180,415,88,32,TEXT("Puls"),TEXT("metric:8"),Pulse?1:2,15);
    }else D.Label(85,431,TEXT("Tid i wattsoner"),18,Paper,1,212);
    if(Pulse)D.Label(297,431,TEXT("Pulssoner ved start"),15,Muted,0,370);
    else {
    D.Label(297,431,TEXT("FTP for visning"),15,Muted,0,150);
    D.Label(640,431,I(Ftp)+TEXT(" W"),18,Paper,1,110,1);
    for(int j=0;j<4;j++){
        const int Change=j==0?-10:j==1?-1:j==2?1:10;
        const int NewFtp=FMath::Clamp(Ftp+Change,50,700);
        D.Button(452+(j>=2?115:0)+65*j,416,58,30,Change>0?TEXT("+")+I(Change):I(Change),
                NewFtp==Ftp?FString():TEXT("diaryftp:")+I(NewFtp),2,15);
    }
    }
    for(int j=0;j<7&&Set.IsValidIndex(j);j++){
        const auto Row=Set[j]->AsObject();
        const float Y=466+j*28;
        D.Label(86,Y,Txt(Row,TEXT("name")),15,U2::Tint(j),1,36);
        D.Label(128,Y,Txt(Row,TEXT("range")),15,Paper,0,146);
        D.Box(278,Y-5,363,10,Panel,5);
        D.Box(278,Y-5,363*float(Num(Row,TEXT("ratio"))),10,U2::Tint(j),5);
        D.Label(757,Y,Txt(Row,TEXT("time")),16,Paper,1,105,2);
        D.Label(856,Y,Txt(Row,TEXT("percent")),15,Muted,1,94,2);
    }
}
void SDrivLobby::PaintStats(FInk& D)const{
    if(Txt(Data,TEXT("statsId"))!=SelectedRide){
        D.Label(720,399,TEXT("Henter turen …"),27,Paper,1,800,1);return;
    }
    D.Label(55,141,Txt(Data,TEXT("statsTitle")),39,Paper,2,888);
    D.Label(57,184,Txt(Data,TEXT("statsSummary")),16,Muted,0,910);
    D.Button(977,123,173,52,TEXT("Til dagboka"),TEXT("journal"));
    D.Button(1165,123,220,52,TEXT("Last ned FIT"),TEXT("fit:")+SelectedRide,1);
    auto& Stats=Items(Data,TEXT("stats"));
    D.Block(53,212,1334,118);
    for(int j=0;j<6 && Stats.IsValidIndex(j);++j){
        Obj O=Stats[j]->AsObject();D.Statistic(88+216*j,248,Txt(O,TEXT("name")),Txt(O,TEXT("value")),195,j==3?Blue:Paper,27);
    }
    D.Block(53,350,841,385);D.Block(909,350,478,385);
    const TCHAR* Labels[]={TEXT("Watt"),TEXT("Puls"),TEXT("RPM"),TEXT("Fart"),TEXT("Høyde"),TEXT("Stigning"),TEXT("Effektkurve"),TEXT("Soner")};
    const TCHAR* Keys[]={TEXT("w"),TEXT("hr"),TEXT("rpm"),TEXT("speed"),TEXT("alt"),TEXT("grade")};
    for(int j=0;j<8;++j)D.Button(79+95*j+(j==7?34:0),365,j==6?122:88,39,Labels[j],TEXT("metric:")+I(j),j==Metric||(j==7&&Metric==8)?1:0,15);
    if(Metric==6)PaintPowerCurve(D,Data);
    else if(Metric==7||Metric==8)PaintZoneTimes(D,Data,Metric==8);
    else if(Metric>=0&&Metric<6){
        Arr Points;double Top=-DBL_MAX;
        for(auto& V:Items(Data,TEXT("graph"))){
            auto O=V->AsObject();double ValN;
            if(O->TryGetNumberField(Keys[Metric],ValN)){
                Points.Add(MakeShared<FJsonValueNumber>(ValN));Top=FMath::Max(ValN,Top);
            }else Points.Add(MakeShared<FJsonValueNull>());
        }
        if(Top>-DBL_MAX){
            D.Label(85,447,TEXT("Høyeste punkt i grafen   ")+Decimal(Top),16,Muted,1);
            D.Graph(86,481,774,159,Points,Metric==1?Pink:Blue,Metric<4);
        }else D.Label(472,542,TEXT("Ingen målinger for dette valget"),18,Muted,0,672,1);
    }
    D.RawLabel(85,688,Txt(Data,TEXT("note"),TEXT("")),16,Muted,0,564);
    D.Button(665,665,198,46,TEXT("Rediger notat"),TEXT("edit:note"),2,16);
    const auto& Laps=Items(Data,TEXT("laps"));
    constexpr int PerPage=5;
    int Pages=(Laps.Num()+PerPage-1)/PerPage,Total=Pages+1+(FMath::Max(0,Stats.Num()-6)+6)/7;
    int P=FMath::Clamp(StatsPage,0,FMath::Max(0,Total-1));
    D.Button(928,365,95,39,TEXT("Drag"),Pages?TEXT("statpage:0"):TEXT(""),P<Pages?1:0,15);
    D.Button(1029,365,136,39,TEXT("Sammenlign"),TEXT("statpage:")+I(Pages),P==Pages?1:0,15);
    D.Button(1171,365,80,39,TEXT("Tall"),TEXT("statpage:")+I(Pages+1),P>Pages?1:0,15);
    if(P>0)D.Button(1263,365,45,39,TEXT("‹"),TEXT("statpage:")+I(P-1),0,21);
    if(P+1<Total)D.Button(1315,365,45,39,TEXT("›"),TEXT("statpage:")+I(P+1),0,21);
    if(P<Pages){
        for(int j=0;j<PerPage&&Laps.IsValidIndex(P*PerPage+j);++j){
            Obj O=Laps[P*PerPage+j]->AsObject();float Y=425+j*59;
            const bool Structured=Yes(Data,TEXT("structured"));
            D.Label(934,Y,Txt(O,TEXT("name")),16,Blue,1,Structured?279:211);
            D.Label(1362,Y,Txt(O,TEXT("delta")),14,Mint,1,Structured?147:211,2);
            D.Label(934,Y+18,Txt(O,TEXT("detail")),15,Paper,0,425);
            D.Label(934,Y+35,Txt(O,TEXT("meta")),14,Muted,0,425);
        }
        if(Pages>1)D.Label(1360,716,I(P+1)+TEXT(" / ")+I(Pages),13,Muted,1,100,2);
        return;
    }
    if(P==Pages){
        const auto& Runs=Items(Data,TEXT("comparison"));
        D.Label(934,439,Yes(Data,TEXT("statsTrainer"))?TEXT("Samme rute  /  Rulle"):TEXT("Samme rute  /  Manuell test"),17,Blue,1,428);
        for(int j=0;j<3&&Runs.IsValidIndex(j);j++){
            auto Row=Runs[j]->AsObject();
            float Y=483.f+j*60.f;
            D.Label(934,Y,Txt(Row,TEXT("name")),16,Muted,0,202);
            D.Label(1251,Y,Txt(Row,TEXT("time")),16,Paper,1,114,2);
            D.Label(1365,Y,Txt(Row,TEXT("delta")),15,Blue,1,109,2);
        }
        D.Label(934,676,Runs.Num()<2?TEXT("Ingen tidligere tid å sammenligne med."):TEXT("Minustid betyr at du syklet raskere."),15,Muted,0,427);
        return;
    }
    const int FirstStat=6+(P-Pages-1)*7;
    for(int j=0;j<7&&Stats.IsValidIndex(FirstStat+j);++j){
        Obj O=Stats[FirstStat+j]->AsObject();float Y=438+j*40;
        D.Label(938,Y,Txt(O,TEXT("name")),16,Muted,0,210);
        D.Label(1354,Y,Txt(O,TEXT("value")),18,Paper,1,187,2);
    }
}
void SDrivLobby::PaintCareer(FInk& D)const{
    D.Label(55,144,TEXT("Karriere"),43,Paper,2);
    D.Block(53,207,570,534);
    D.Statistic(88,266,TEXT("NIVÅ"),Txt(Data,TEXT("level")),164,Blue,36);
    D.Statistic(279,266,TEXT("ERFARING"),Txt(Data,TEXT("xp")),304);
    const auto& A=Items(Data,TEXT("career"));
    for(int j=0;j<5&&A.IsValidIndex(j);++j){
        Obj O=A[j]->AsObject();
        D.Label(88,375+51*j,Txt(O,TEXT("name")),17,Muted,0,254);
        D.Label(586,375+51*j,Txt(O,TEXT("value")),19,Paper,1,230,2);
    }
    D.Button(88,653,499,53,TEXT("Garasje"),TEXT("garage"),1);
    D.Block(644,207,744,534);
    D.Label(678,259,TEXT("Personlige rekorder"),25,Paper,1);
    const auto& Records=Items(Data,TEXT("records"));
    if(!Records.Num()) D.Label(678,336,TEXT("Fullfør en rute for å sette din første rekord."),18,Muted);
    for(int j=0;j<7&&Records.IsValidIndex(Offset+j);++j){
        Obj O=Records[Offset+j]->AsObject();
        D.Label(678,323+50*j,Txt(O,TEXT("name")),17,Paper,1,295);
        D.Label(985,323+50*j,Txt(O,TEXT("detail")),16,Muted,0,195);
        D.Label(1351,323+50*j,Txt(O,TEXT("meta")),17,Blue,1,164,2);
    }
    if(Records.Num()>7){
        D.Button(1237,679,50,39,TEXT("↑"),TEXT("scroll:-7"));
        D.Button(1298,679,50,39,TEXT("↓"),TEXT("scroll:7"));
    }
}
