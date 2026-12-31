// Lives inside ADrivHUD::DrawHUD. Input is handled before the ride controls.
if(U3::Get().Open){
    const auto& S=U3::Get();
    const float Left=(W-740.f)*.5f,Top=(H-650.f)*.5f;
    Box(Left,Top,740,650,DrivMarine::Card,22);
    Label(Left+34,Top+25,TEXT("BROSTEIN    /    INNSTILLINGER"),Ice,24,550,false,true);
    Label(Left+576,Top+30,TEXT("F9    Lukk"),Gold,16,132,true,true);
    const TCHAR* Tabs[]={TEXT("Lys og vær"),TEXT("Kamera"),TEXT("Skjerm"),TEXT("Detaljer"),TEXT("Lyd")};
    for(int I=0;I<5;++I){
        const float X=Left+30+I*137;
        Box(X,Top+77,132,46,I==S.Tab?DrivMarine::Primary:DrivMarine::Soft,9);
        Label(X,Top+90,Tabs[I],I==S.Tab?Ice:Ash,16,132,true,true);
    }
    for(int I=0;I<S.Count();++I){
        const float Y=Top+143+I*45;
        if(I==S.Row)Box(Left+25,Y,690,42,DrivMarine::Hot,8);
        Label(Left+47,Y+11,S.RowName(I),I==S.Row?Ice:Ash,17,334,false,true);
        if(S.Tab==4){
            Box(Left+330,Y+17,208,8,DrivMarine::Stroke,4);
            if(S.Volume[I]>.01f)Box(Left+330,Y+17,208*S.Volume[I],8,Green,4);
        }
        Label(Left+480,Y+11,S.Value(I),I==S.Row?Green:Ice,17,200,true,true);
        if(I==S.Row){
            Label(Left+452,Y+10,TEXT("<"),Gold,20,24,true,true);
            Label(Left+674,Y+10,TEXT(">"),Gold,20,24,true,true);
        }
    }
    if(S.Tab==0){
        const TCHAR* Hint=S.TimeMode==2?TEXT("Lyset følger dato og sted. Endre tid på døgnet for fast lys."):
            S.TimeMode==1?TEXT("Lyset følger tiden du har syklet. Klokka stopper ved pause."):
            TEXT("Lyset holder seg stabilt gjennom hele turen.");
        Label(Left+43,Top+380,Hint,Gold,16,660);
        Label(Left+43,Top+415,TEXT("Værvalget påvirker syn og lyd. Motstanden er uendret."),Ash,16,660);
        if(Bike->InSpain() && S.Weather==7)Label(Left+43,Top+450,TEXT("På kysten i Spania vises lett regn i stedet for snø."),Ash,16,660);
    }
    if(S.Tab==1)Label(Left+43,Top+470,TEXT("C bytter kamera mens du sykler. Film får fast utsnitt uten bevegelse."),Ash,15,660);
    if(S.Tab==2)Label(Left+43,Top+530,TEXT("TSR skalerer bildet når intern oppløsning er under 100 %."),Ash,15,660);
    Box(Left+35,Top+570,670,1,DrivMarine::Stroke,0);
    Label(Left+40,Top+595,TEXT("PgUp / PgDn   Fane         Opp / ned   Velg         Venstre / høyre   Endre"),Gold,16,660,true,true);
    return;
}
