// Draw using the same 1440 x 810 logical canvas as the route picker.
static FString WorkoutTime(int Seconds,bool Estimate){
    const FString Prefix=Estimate?TEXT("ca. "):TEXT("");
    if(Seconds<60)return Prefix+I(Seconds)+TEXT(" sek");
    if(Seconds%60)return Prefix+FString::Printf(TEXT("%d:%02d"),Seconds/60,Seconds%60)+TEXT(" min");
    return Prefix+I(Seconds/60)+TEXT(" min");
}
static FString WorkoutTarget(const U2::FStep& S){
    if(S.Kind==5)return TEXT("Fritt");
    const int Ftp=U2::Ftp();
    return I(S.Start(Ftp))+(S.A==S.B?FString():(S.Range?TEXT("–"):TEXT(" → "))+I(S.End(Ftp)))+TEXT(" W");
}
static void WorkoutDescription(FInk& D,float X,float Y,float W,const FString& Text){
    FString Rest=Text;
    for(int J=0;J<3 && !Rest.IsEmpty();++J){
        int Chars=FMath::Min(60,Rest.Len());
        if(J<2 && Chars<Rest.Len()){
            const int Space=Rest.Left(Chars).Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromEnd);
            if(Space>10)Chars=Space;
        }else Chars=Rest.Len();
        D.RawLabel(X,Y+J*22,Rest.Left(Chars),17,Muted,0,W);
        Rest=Rest.Mid(Chars).TrimStart();
    }
}
void SDrivLobby::PaintWChart(FInk& D,const U2::FPlan& P,float X,float Y,float W,float H,int Focus)const{
    const int Ftp=U2::Ftp();
    const U2::FEstimate E(P,Ftp);
    const float Top=FMath::Max(Ftp*1.15f,E.Peak*1.09f);
    const float Base=Y+H;
    const float FTPLine=Base-H*Ftp/Top;
    D.Box(X,Y,W,H,Op(Ink,.74f),10);
    D.Seg(X,Y+H*.5f,X+W,Y+H*.5f,Op(Line,.5f));
    float Pos=X;
    int Over=-1;
    for(int J=0;J<P.Steps.Num();++J){
        const auto& S=P.Steps[J];
        const float Width=W*S.EstimateSec()/FMath::Max(1,E.Seconds);
        const bool Hover=D.Mouse.X>=Pos && D.Mouse.X<Pos+Width && D.Mouse.Y>=Y && D.Mouse.Y<Base;
        if(Focus>=0)D.Hit(Pos,Y,Width,H,TEXT("wpstep:")+I(J));
        if(Hover)Over=J;
        const bool Selected=J==Focus || Hover;
        const int Bars=S.A==S.B || S.Range?1:FMath::Clamp(int(Width/3),1,38);
        const float BW=FMath::Max(.5f,Width-FMath::Min(2.f,Width*.1f))/Bars;
        for(int K=0;K<Bars;++K){
            const int Power=S.Kind==5?Ftp*65/100:S.Target(Ftp,(K+.5)/Bars);
            const float Height=FMath::Max(1.f,H*Power/Top);
            const Col Color=S.Kind==5?Muted:U2::ZoneColor(Power);
            const float U=Pos+K*BW;
            D.Box(U,Base-Height,BW+(Bars>1?.2f:0.f),Height,Op(Color,Selected?.98f:S.Kind==5?.28f:.70f));
            D.Box(U,Base-Height,BW,2,Selected?Paper:Color);
        }
        if(S.Range)D.Box(Pos,Base-H*S.End(Ftp)/Top,Width-1,H*(S.End(Ftp)-S.Start(Ftp))/Top,Op(Paper,.30f));
        if(Selected)D.Box(Pos,Base+3,FMath::Max(3.f,Width-2),4,Paper,2);
        Pos+=Width;
    }
    for(float U=X;U<X+W-7;U+=13)D.Seg(U,FTPLine,U+7,FTPLine,Op(Paper,.54f),1.f);
    D.RawLabel(X+W-6,FTPLine-10,TEXT("FTP"),12,Paper,1,40,2);
    if(Over>=0){
        const auto& S=P.Steps[Over];
        D.Box(X,Y-32,W,29,Panel,8);
        D.RawLabel(X+11,Y-18,I(Over+1)+TEXT("   ")+S.Label()+TEXT("   /   ")+S.Span()+TEXT("   /   ")+WorkoutTarget(S)+
            (S.Rpm?TEXT("   /   ")+I(S.Rpm)+TEXT(" o/min"):FString())+(S.Erg?TEXT("   /   ERG"):TEXT("   /   SIM")),16,Paper,1,W-22);
    }
}
void SDrivLobby::PaintWorkouts(FInk& D)const{
    if(WEdit){PaintBuilder(D);return;}
    const auto List=WList();
    const auto& Book=U2::Book();
    const int Ftp=U2::Ftp();
    D.RawLabel(52,126,TEXT("Trening"),38,Paper,2);
    D.RawLabel(231,129,I(WLibrary.Num())+TEXT(" økter"),18,Muted,1,134);
    D.RawButton(622,104,184,44,TEXT("Styre og rulle"),TEXT("u2control"),0,17);
    D.RawButton(815,104,221,44,TEXT("Soner   /   FTP ")+I(Ftp)+TEXT(" W"),TEXT("u2profile"),2,17);
    D.RawButton(1045,104,164,44,TEXT("Fri sykling"),TEXT("wp:free"),0,17);
    D.RawButton(1218,104,170,44,TEXT("+   Ny økt"),TEXT("wp:new"),1,18);
    D.Block(51,166,228,576);
    const int Groups[]={15,12,13,14,0,1,2,3,4,5,6,7,8,9,10,11};
    for(int J=0;J<16;++J){
        const int G=Groups[J];
        const float Y=180+33.5f*J+(J>=4?12:0);
        const bool Pick=WGroup==G,Hover=D.Hit(62,Y,206,33,TEXT("wp:group")+I(G));
        if(J==4)D.Seg(70,Y-7,259,Y-7,Line);
        if(Pick||Hover)D.Box(62,Y,206,32,Pick?Op(Blue,.16f):Panel,9);
        if(Pick)D.Box(62,Y+4,3,24,Blue,2);
        D.RawLabel(77,Y+16,U2::PlanCategory(G),16,Pick?Blue:Paper,Pick||J<4?1:0,183);
    }
    const TCHAR* Times[]={TEXT("Varighet"),TEXT("Til 30 min"),TEXT("31–60 min"),TEXT("61–90 min"),TEXT("Over 90 min")};
    const TCHAR* Intensity[]={TEXT("Intensitet"),TEXT("IF ≤ 0,65"),TEXT("IF til 0,80"),TEXT("IF til 0,95"),TEXT("IF > 0,95")};
    const TCHAR* Reps[]={TEXT("Drag"),TEXT("0–1 drag"),TEXT("2–5 drag"),TEXT("6–10 drag"),TEXT("11+ drag")};
    const TCHAR* Load[]={TEXT("Belastning"),TEXT("Til 40 TSS"),TEXT("41–70 TSS"),TEXT("71–100 TSS"),TEXT("Over 100 TSS")};
    D.RawButton(296,167,164,42,Times[WMinutes],TEXT("wp:mins"),WMinutes?1:0,16);
    D.RawButton(469,167,155,42,Intensity[WIntensity],TEXT("wp:if"),WIntensity?1:0,16);
    D.RawButton(633,167,143,42,Reps[WReps],TEXT("wp:reps"),WReps?1:0,16);
    D.RawButton(785,167,167,42,Load[WLoad],TEXT("wp:load"),WLoad?1:0,16);
    D.RawButton(961,167,219,42,TEXT("Kun favoritter"),TEXT("wp:stars"),WOnlyStars?1:0,16);
    D.RawButton(1189,167,199,42,TEXT("Tøm filtre"),TEXT("wp:reset"),2,16);
    D.Block(296,223,438,519);
    D.Block(749,223,639,519);
    if(!List.IsValidIndex(WFocus)){
        D.RawLabel(515,421,TEXT("Ingen treff"),27,Paper,1,354,1);
        D.RawLabel(515,465,WGroup==12?TEXT("Lag din første økt med + Ny økt."):WGroup==14?TEXT("Fullfør en økt med rulle først."):
            WGroup==13?TEXT("Trykk på stjernen ved en økt."):TEXT("Velg en annen kategori eller tøm filtrene."),17,Muted,0,394,1);
        D.RawButton(397,509,236,44,TEXT("Se alle øktene"),TEXT("wp:reset"),1,17);
        D.RawLabel(787,281,TEXT("Bygg din egen økt"),31,Paper,2,537);
        D.RawLabel(787,342,TEXT("Velg en mal eller start med oppvarming. Du kan"),19,Muted,0,552);
        D.RawLabel(787,371,TEXT("kombinere tid, distanse og bakkedrag i én økt."),19,Muted,0,552);
        D.RawButton(787,421,211,49,TEXT("+   Ny økt"),TEXT("wp:new"),1,18);
        return;
    }
    for(int J=0;J<7 && List.IsValidIndex(WFirst+J);++J){
        const auto& Row=WLibrary[List[WFirst+J]];
        const float Y=236+62.f*J;
        const bool Pick=WFirst+J==WFocus,Hover=D.Hit(307,Y,416,59,TEXT("wp:")+Row.Id);
        const U2::FEstimate E(Row,Ftp);
        if(Pick || Hover)D.Box(307,Y,416,59,Pick?Op(Blue,.15f):Panel,12);
        if(Pick)D.Box(307,Y+8,3,43,Blue,2);
        D.RawLabel(324,Y+18,Row.Name,18,Pick?Blue:Paper,1,345);
        D.RawLabel(324,Y+42,WorkoutTime(E.Seconds,E.Approx)+TEXT("   /   ")+I(E.Reps)+TEXT(" drag   /   ")+I(E.Tss)+TEXT(" TSS"),15,Muted,0,330);
        if(Book.Stars.Contains(Row.Id))DrawFavorite(D,694,Y+28,10,Gold,true);
        else if(Pick || Hover)D.Arrow(698,Y+28,Blue);
    }
    D.Seg(322,675,704,675,Line);
    D.RawLabel(322,704,I(WFocus+1)+TEXT(" av ")+I(List.Num())+TEXT(" økter"),17,Muted,1,185);
    D.RawButton(508,686,95,38,TEXT("Forrige"),WFirst?TEXT("wp:prev"):TEXT(""),0,15);
    D.RawButton(611,686,96,38,TEXT("Neste"),WFirst+7<List.Num()?TEXT("wp:next"):TEXT(""),0,15);
    const auto& P=WLibrary[List[WFocus]];
    const U2::FEstimate E(P,Ftp);
    const bool Star=Book.Stars.Contains(P.Id);
    const int Rank=WTiers(E.Intensity,.65,.80,.95);
    const TCHAR* Difficulty[]={TEXT(""),TEXT("Lett"),TEXT("Moderat"),TEXT("Krevende"),TEXT("Svært krevende")};
    D.RawLabel(777,255,FString(U2::PlanCategory(P.Category))+TEXT("   /   ")+Difficulty[Rank],16,Blue,1,508);
    D.RawLabel(775,291,P.Name,29,Paper,2,524);
    const bool StarHover=D.Hit(1308,244,57,57,TEXT("wp:star"));
    D.Box(1308,244,57,57,StarHover?Line:Panel,16);DrawFavorite(D,1336,272,14,Star||StarHover?Gold:Muted,Star);
    WorkoutDescription(D,777,327,574,P.Description);
    const FString Target=E.Reps?I(E.Low)+(E.Low==E.High?FString():TEXT("–")+I(E.High))+TEXT(" W"):FString(TEXT("Fritt"));
    D.RawLabel(777,405,I(E.Reps)+TEXT(" drag   /   ")+Target,17,Paper,1,390);
    D.RawLabel(1361,405,FString::Printf(TEXT("IF  %.2f"),E.Intensity).Replace(TEXT("."),TEXT(",")),16,Muted,1,145,2);
    PaintWChart(D,P,777,424,584,113);
    bool ZonesUsed[7]={false};
    for(const auto& S:P.Steps){
        if(S.Kind==5)continue;
        const int From=U2::Zone(S.Start(Ftp)),To=U2::Zone(S.End(Ftp));
        for(int K=FMath::Min(From,To);K<=FMath::Max(From,To);++K)ZonesUsed[K]=true;
    }
    for(int J=0;J<7;++J){
        const Col C=ZonesUsed[J]?U2::Tint(J):Muted;
        const float X=779+84*J;
        D.Box(X,557,10,10,Op(C,ZonesUsed[J]?1.f:.25f),5);
        D.RawLabel(X+17,562,TEXT("S")+I(J+1),15,Op(C,ZonesUsed[J]?1.f:.55f),1);
    }
    D.Statistic(777,599,TEXT("VARIGHET"),WorkoutTime(E.Seconds,E.Approx),212,Paper,23);
    D.Statistic(990,599,TEXT("BELASTNING"),I(E.Tss)+TEXT(" TSS"),174,Paper,23);
    D.Statistic(1167,599,TEXT("ENERGI"),I(E.Kcal)+TEXT(" kcal"),183,Paper,23);
    const bool Mine=P.Id.StartsWith(TEXT("local-"));
    if(Mine){
        D.RawButton(777,669,125,51,TEXT("Rediger"),TEXT("wp:edit"),0,17);
        D.RawButton(911,669,125,51,TEXT("Kopier"),TEXT("wp:clone"),0,17);
    }else D.RawButton(777,669,259,51,TEXT("Kopier og rediger"),TEXT("wp:edit"),0,17);
    D.RawButton(1046,669,315,51,TEXT("Velg økt og rute"),TEXT("wp:use"),1,19);
    D.RawLabel(53,772,Book.Path.IsEmpty()?TEXT("Gjest   /   Egne økter og favoritter beholdes til utlogging."):TEXT("Bruk hjulet eller piltastene for å bla. Enter velger økta."),15,Muted,0,628);
    D.RawLabel(1387,772,TEXT("TSS og kcal er anslag. Hold pekeren over grafen for å se hvert trinn."),15,Muted,0,675,2);
}

void SDrivLobby::PaintBuilder(FInk& D)const{
    const auto& P=WDraft;
    if(!P.Steps.IsValidIndex(WLine))return;
    const auto& S=P.Steps[WLine];
    const int Ftp=U2::Ftp();
    const U2::FEstimate E(P,Ftp);
    D.RawLabel(51,125,TEXT("Øktbygger"),35,Paper,2,232);
    D.RawButton(295,103,477,45,P.Name,TEXT("wp:name"),2,19);
    D.RawButton(783,103,191,45,P.Description.IsEmpty()?TEXT("+ Beskrivelse"):TEXT("Beskrivelse"),TEXT("wp:description"),0,16);
    D.RawButton(985,103,184,45,WConfirm?TEXT("Forkast økta"):TEXT("Avbryt"),TEXT("wp:cancel"),0,17);
    D.RawButton(1180,103,208,45,TEXT("Lagre økt"),TEXT("wp:save"),1,18);
    D.Block(51,163,1337,190);
    D.RawLabel(76,190,TEXT("WATTPROFIL   /   FTP ")+I(Ftp)+TEXT(" W"),14,Blue,1,340);
    D.RawLabel(1363,190,WorkoutTime(E.Seconds,E.Approx)+TEXT("    /    ")+I(E.Reps)+TEXT(" drag    /    ")+I(E.Tss)+TEXT(" TSS    /    ")+I(E.Kcal)+TEXT(" kcal"),17,Paper,1,890,2);
    PaintWChart(D,P,76,211,1287,117,WLine);
    D.Block(51,368,667,376);
    D.RawLabel(73,397,TEXT("Trinn ")+I(WLine+1)+TEXT(" av ")+I(P.Steps.Num()),18,Paper,1,198);
    D.RawLabel(254,397,TEXT("Dra radene for å flytte dem"),15,Muted,0,238);
    D.RawButton(506,381,92,32,TEXT("Forrige"),WTop?TEXT("wp:prev"):TEXT(""),0,15);
    D.RawButton(605,381,91,32,TEXT("Neste"),WTop+7<P.Steps.Num()?TEXT("wp:next"):TEXT(""),0,15);
    D.Seg(72,422,698,422,Line);
    for(int J=0;J<7 && P.Steps.IsValidIndex(WTop+J);++J){
        const int K=WTop+J;
        const auto& B=P.Steps[K];
        const float Y=429+42.f*J,CY=Y+19;
        const FString Id=TEXT("wpstep:")+I(K);
        const bool Hover=D.Hit(66,Y,636,39,Id),Pick=K==WLine;
        if(Pick||Hover)D.Box(66,Y,636,39,Pick?Op(Blue,.18f):Panel,9);
        if(Hover && Pressed.StartsWith(TEXT("wpstep:")) && Pressed!=Id)D.Box(68,Y-2,630,3,Mint,1);
        for(int Q=0;Q<3;++Q)D.Seg(77,CY-4+4*Q,87,CY-4+4*Q,Muted,1.5f);
        D.RawLabel(98,CY,I(K+1),15,Muted,1,38);
        D.Box(137,CY-10,4,20,B.Kind==5?Muted:U2::ZoneColor(B.Target(Ftp,.5)),2);
        D.RawLabel(153,CY,B.Label(),16,Pick?Blue:Paper,1,140);
        D.RawLabel(304,CY,B.Span(),16,Paper,0,115);
        D.RawLabel(436,CY,WorkoutTarget(B),16,Paper,1,125);
        D.RawLabel(573,CY,B.Erg?TEXT("ERG"):TEXT("SIM"),15,B.Erg?Mint:Muted,1,51);
        D.RawLabel(689,CY,TEXT("S")+I(B.Series),15,Muted,1,52,2);
    }
    D.Block(732,368,656,376);
    D.RawLabel(755,397,TEXT("Sett inn etter trinn ")+I(WLine+1),16,Blue,1,220);
    D.RawButton(1008,380,104,34,TEXT("Kopier"),TEXT("wp:dup"),0,15);
    D.RawButton(1120,380,147,34,TEXT("Gjenta serie"),TEXT("wp:repeat"),0,15);
    D.RawButton(1275,380,91,34,TEXT("Fjern"),P.Steps.Num()>1?TEXT("wp:remove"):TEXT(""),0,15);
    const TCHAR* Kinds[]={TEXT("Oppvarm."),TEXT("Drag"),TEXT("Pause"),TEXT("Seriepause"),TEXT("Nedkjør."),TEXT("Fri")};
    for(int J=0;J<6;++J)D.RawButton(754+103*J,423,97,34,Kinds[J],TEXT("wp:add")+I(J),2,15);
    D.Seg(755,469,1366,469,Line);
    D.RawLabel(755,490,TEXT("TYPE"),13,Muted,1);
    D.RawLabel(916,490,TEXT("STYRING"),13,Muted,1);
    D.RawLabel(1076,490,S.Unit==1?TEXT("METER"):S.Unit==0?TEXT("SEKUNDER"):TEXT("SEGMENT"),13,Muted,1);
    D.RawLabel(1232,490,TEXT("SERIE"),13,Muted,1);
    const TCHAR* UnitNames[]={TEXT("Tid"),TEXT("Distanse"),TEXT("Til bakken"),TEXT("Til toppen"),TEXT("Ned til start"),TEXT("Til mål")};
    D.RawButton(754,505,153,40,S.Label(),TEXT("wp:kind"),0,16);
    D.RawButton(915,505,153,40,UnitNames[S.Unit],TEXT("wp:unit"),0,16);
    D.RawButton(1076,505,148,40,S.Unit<2?I(S.Length):FString(TEXT("Fra rute")),S.Unit<2?TEXT("wp:length"):TEXT(""),0,17);
    D.RawButton(1232,505,134,40,I(S.Series),TEXT("wp:series"),0,17);
    const bool Free=S.Kind==5;
    D.RawLabel(755,569,TEXT("EFFEKT"),13,Muted,1);
    D.RawLabel(916,569,S.Range?TEXT("LAV / HØY"):TEXT("START / SLUTT"),13,Muted,1);
    D.RawLabel(1076,569,TEXT("MÅLTYPE"),13,Muted,1);
    D.RawLabel(1232,569,TEXT("KADENS"),13,Muted,1);
    D.RawButton(754,584,153,40,Free?TEXT("Fritt"):S.Pct?TEXT("% av FTP"):TEXT("Watt"),Free?TEXT(""):TEXT("wp:pct"),0,16);
    D.RawButton(915,584,73,40,Free?FString(TEXT("–")):I(S.A),Free?TEXT(""):TEXT("wp:a"),0,17);
    D.RawButton(995,584,73,40,Free?FString(TEXT("–")):I(S.B),Free?TEXT(""):TEXT("wp:b"),0,17);
    D.RawButton(1076,584,148,40,S.Range?TEXT("Område"):TEXT("Lineært"),Free?TEXT(""):TEXT("wp:range"),0,16);
    D.RawButton(1232,584,134,40,S.Rpm?I(S.Rpm)+TEXT(" o/min"):FString(TEXT("Av")),TEXT("wp:rpm"),0,16);
    D.RawButton(754,641,153,42,S.Erg?TEXT("ERG på"):TEXT("SIM"),Free?TEXT(""):TEXT("wp:erg"),S.Erg?1:0,16);
    D.RawButton(915,641,153,42,Free?TEXT("Fritt"):TEXT("Fast mål"),Free?TEXT(""):TEXT("wp:flat"),0,16);
    D.RawLabel(1080,662,WorkoutTarget(S)+TEXT("   /   ")+S.Span(),16,Mint,1,285);
    D.RawLabel(755,711,S.Range?TEXT("ERG bruker midtpunktet. Velg SIM for å styre innenfor området selv."):
        S.Unit>=2?TEXT("Segmentene følger start, topp og retur på valgt rute."):
        TEXT("Klikk på et tall for å endre det. Ulike start- og sluttmål gir en rampe."),15,Muted,0,611);
    D.RawLabel(53,774,U2::Book().Path.IsEmpty()?TEXT("Gjest   /   Egne økter beholdes til utlogging."):
        TEXT("Velg en serie ved å klikke på et drag. Gjenta serie legger til en seriepause."),15,Muted,0,780);
    D.RawLabel(1387,774,TEXT("TSS og kcal er anslag. Enter lagrer økta."),15,Muted,0,532,2);
}
