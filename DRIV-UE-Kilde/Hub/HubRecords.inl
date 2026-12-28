void SDrivLobby::PaintHistory(FInk& D)const{
    const auto& A=Items(Data,TEXT("diary"));
    D.Label(55,144,TEXT("Treningsdagbok"),43,Paper,2);
    D.Label(1382,150,I(A.Num())+(A.Num()==1?TEXT(" TUR"):TEXT(" TURER")),16,Blue,1,300,2);
    D.Block(53,206,1336,536);
    if(!A.Num()){
        D.Label(720,373,TEXT("Din første tur starter her"),34,Paper,1,970,1);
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
        D.Label(456,Y+31,Txt(O,TEXT("detail")),17,Muted,0,432);
        D.Label(907,Y+31,Txt(O,TEXT("meta")),16,Blue,1,317);
        D.Arrow(1245,Y+31,Blue);
        D.Button(1272,Y+10,91,42,TEXT("FIT"),TEXT("fit:")+Id,2,16);
    }
    if(A.Num()>7){
        D.Button(91,690,140,37,TEXT("Nyere"),TEXT("scroll:-7"),0,16);
        D.Button(1226,690,140,37,TEXT("Eldre"),TEXT("scroll:7"),0,16);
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
    const TCHAR* Labels[]={TEXT("Watt"),TEXT("Puls"),TEXT("RPM"),TEXT("Fart"),TEXT("Høyde"),TEXT("Stigning")};
    const TCHAR* Keys[]={TEXT("w"),TEXT("hr"),TEXT("rpm"),TEXT("speed"),TEXT("alt"),TEXT("grade")};
    for(int j=0;j<6;++j)D.Button(80+132*j,375,122,41,Labels[j],TEXT("metric:")+I(j),j==Metric?1:0,16);
    Arr Points;double Top=-DBL_MAX;
    for(auto& V:Items(Data,TEXT("graph"))){
        auto O=V->AsObject();double ValN;
        if(O->TryGetNumberField(Keys[Metric],ValN)){
            Points.Add(MakeShared<FJsonValueNumber>(ValN));Top=FMath::Max(ValN,Top);
        }else Points.Add(MakeShared<FJsonValueNull>());
    }
    if(Top>-DBL_MAX){
        D.Label(85,453,TEXT("Høyeste punkt i grafen   ")+Decimal(Top),16,Muted,1);
        D.Graph(86,487,774,153,Points,Metric==1?Pink:Blue,Metric<4);
    }else D.Label(472,542,TEXT("Ingen målinger for dette valget"),18,Muted,0,672,1);
    D.RawLabel(85,688,Txt(Data,TEXT("note"),TEXT("")),16,Muted,0,564);
    D.Button(665,665,198,46,TEXT("Rediger notat"),TEXT("edit:note"),2,16);
    const auto& Laps=Items(Data,TEXT("laps"));
    int Pages=(FMath::Max(0,Stats.Num()-6)+6)/7,Total=Pages+(Laps.Num()+3)/4;
    int P=FMath::Clamp(StatsPage,0,FMath::Max(0,Total-1));
    D.Label(938,391,P>=Pages?TEXT("Runder"):TEXT("Nøkkeltall"),22,Paper,1);
    D.Label(1196,392,I(P+1)+TEXT(" / ")+I(Total),15,Muted,1,95,2);
    if(P>0)D.Button(1216,372,62,38,TEXT("‹"),TEXT("statpage:")+I(P-1),0,23);
    if(P+1<Total)D.Button(1290,372,62,38,TEXT("›"),TEXT("statpage:")+I(P+1),0,23);
    if(P>=Pages){
        for(int j=0;j<4&&Laps.IsValidIndex((P-Pages)*4+j);++j){
            Obj O=Laps[(P-Pages)*4+j]->AsObject();float Y=436+j*73;
            D.Label(938,Y,Txt(O,TEXT("name")),16,Blue,1,406);
            D.Label(938,Y+20,Txt(O,TEXT("detail")),15,Paper,0,406);
            D.Label(938,Y+39,Txt(O,TEXT("meta")),14,Muted,0,406);
        }
        return;
    }
    for(int j=0;j<7&&Stats.IsValidIndex(6+P*7+j);++j){
        Obj O=Stats[6+P*7+j]->AsObject();float Y=438+j*40;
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
