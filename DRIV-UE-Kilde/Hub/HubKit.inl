void SDrivLobby::PaintKit(FInk& D)const{
    TArray<FString> Cats;
    TArray<Obj> List;
    for(const auto& V:Items(Data,TEXT("equipment"))){
        const Obj Item=V->AsObject();
        if(Wearable(Item) && Cats.AddUnique(Txt(Item,TEXT("category")))==Category)List.Add(Item);
    }
    D.Label(55,144,TEXT("Garasje"),43,Paper,2);
    D.Button(1124,121,259,51,TEXT("Se verkstedfilmen"),TEXT("workshop"),2,18);
    D.Label(690,146,TEXT("Nivå ")+Txt(Data,TEXT("level"))+TEXT("   ·   ")+Txt(Data,TEXT("xp")),18,Blue,1,400,2);
    D.Block(53,196,657,543);
    for(int j=0;j<Cats.Num() && j<13;++j){
        float Y=217+38*j;
        bool Over=D.Hit(71,Y,163,36,TEXT("category:")+I(j));
        if(j==Category||Over)D.Box(71,Y,163,36,j==Category?Op(Blue,.17f):Panel,10);
        D.Label(84,Y+18,Cats[j],16,j==Category?Blue:Paper,1,148);
    }
    D.Seg(246,217,246,717,Line);
    FString Type=Cats.IsValidIndex(Category)?Cats[Category]:TEXT("");
    FString Slot=Type==TEXT("Trøyer")?TEXT("3"):Type==TEXT("Hjelmer")?TEXT("1"):Type==TEXT("Bukser")?TEXT("4"):TEXT("");
    int Count=Slot.Len()?6:7;
    int Start=FMath::Clamp(GearOffset,0,FMath::Max(0,List.Num()-Count));
    D.Label(267,239,Type,21,Paper,1,169);
    if(List.Num())D.Label(555,240,I(Start+1)+TEXT("–")+I(FMath::Min(Start+Count,List.Num()))+TEXT(" / ")+I(List.Num()),15,Muted,0,118,2);
    if(List.Num()>Count){
        D.Button(574,221,48,36,TEXT("↑"),TEXT("scroll:-6"));
        D.Button(632,221,48,36,TEXT("↓"),TEXT("scroll:6"));
    }
    for(int j=0;j<Count && List.IsValidIndex(Start+j);++j){
        Obj O=List[Start+j];
        float Y=270+64*j;
        bool Active=Yes(O,TEXT("active")),Owned=Yes(O,TEXT("owned"));
        FString Id=Txt(O,TEXT("id"));
        bool Hover=D.Hit(259,Y,432,59,Owned?TEXT("equip:")+Id:TEXT("locked:")+Id);
        if(Active||Hover)D.Box(259,Y,432,59,Active?Op(Blue,.14f):Panel,11);
        FString Hex=Txt(O,TEXT("color"));Hex.RemoveFromStart(TEXT("#"));
        Col Tone=Hex.Len()==6?Col::FromSRGBColor(FColor::FromHex(Hex)):Active?Blue:Line;
        D.Box(272,Y+14,7,31,Tone,4);
        D.Label(292,Y+19,Txt(O,TEXT("name")),17,Paper,1,272);
        D.Label(292,Y+42,Txt(O,TEXT("detail")),14,Muted,0,274);
        if(Active)D.TickMark(659,Y+30,Mint);
        else if(Owned)D.Label(670,Y+30,TEXT("Velg"),15,Blue,1,95,2);
        else D.Label(674,Y+30,TEXT("Låst"),15,Muted,1,100,2);
    }
    if(Type==TEXT("Sykler")){
        // Isolate the bike effect at the profile weight with neutral kit.
        const double RiderKg=FCString::Atod(*Txt(Data,TEXT("kg")));
        D.Seg(270,484,678,484,Line);
        D.Label(272,511,English()?TEXT("Flat road at 250 W"):TEXT("Flat vei ved 250 W"),16,Paper,1,190);
        D.Label(532,511,TEXT("Asfalt"),15,Blue,1,88,1);
        D.Label(632,511,TEXT("Grus"),15,Blue,1,88,1);
        for(int32 j=0;j<3 && List.IsValidIndex(j);++j){
            const auto Bike=FDrivBikePhysics::For(j);
            const float Y=544+30*j;
            const bool Active=Yes(List[j],TEXT("active"));
            D.Label(272,Y,Txt(List[j],TEXT("name")),16,Active?Mint:Muted,Active?1:0,205);
            for(int32 k=0;k<2;++k){
                const double Speed=Bike.FlatKmh(RiderKg,250.,k==1);
                D.Label(532+100*k,Y,Decimal(Speed),17,Active?Mint:Paper,1,82,1);
            }
        }
        D.Label(272,634,English()?TEXT("km/h · Your weight, standard kit, no wind"):TEXT("km/t · Din vekt, standardklær og vindstille"),14,Muted,0,402);
        D.Button(270,663,408,47,TEXT("Velg rute"),TEXT("routes"),1,18);
    }
    if(Slot.Len()){
        const TCHAR* Palette[]={TEXT("EFEEF1"),TEXT("191F30"),TEXT("FF733D"),TEXT("FFC747"),TEXT("1B739E"),TEXT("8057DE"),TEXT("C53052"),TEXT("21C9AE")};
        for(int j=0;j<8;++j){
            float X=271+40*j;
            D.Box(X,670,31,31,Col::FromSRGBColor(FColor::FromHex(Palette[j])),16);
            D.Hit(X,670,31,31,TEXT("color:")+Slot+TEXT(":")+Palette[j]);
        }
        D.Button(593,666,88,39,TEXT("Nullstill"),TEXT("color:")+Slot+TEXT(":reset"),0,14);
    }
    D.Label(1043,630,Txt(Data,Type==TEXT("Sykler")?TEXT("equipmentName"):TEXT("avatar")),30,Paper,2,480,1);
    D.Button(848,677,68,53,TEXT("‹"),TEXT("rotate:-0.52"),0,26);
    D.Button(927,677,228,53,Lens==0?TEXT("Vis rytter"):Lens==1?TEXT("Vis sykkel"):TEXT("Vis hele"),TEXT("lens"),2);
    D.Button(1166,677,68,53,TEXT("›"),TEXT("rotate:0.52"),0,26);
}
void SDrivLobby::PaintAccount(FInk& D)const{
    D.Label(55,144,TEXT("Min profil"),43,Paper,2);
    D.Block(53,211,625,514);
    const bool Guest=Yes(Data,TEXT("guest"));
    D.RawLabel(91,267,Guest&&English()?FString(TEXT("Guest")):Txt(Data,TEXT("name")),31,Paper,1,548);
    D.Label(91,311,Guest?(English()?TEXT("This session only"):TEXT("Kun denne økten")):(English()?TEXT("Personal profile on this PC"):TEXT("Personlig profil på denne PC-en")),17,Muted);
    D.Button(91,367,258,62,Txt(Data,TEXT("kg"))+TEXT(" kg"),TEXT("edit:kg"));
    D.Button(363,367,270,62,Txt(Data,TEXT("cm"))+TEXT(" cm"),TEXT("edit:height"));
    D.Label(91,478,TEXT("KROPPSBYGNING"),14,Blue,1);
    for(int j=0;j<3;++j){
        const TCHAR* Options[]={TEXT("Smal"),TEXT("Normal"),TEXT("Kraftig")};
        D.Button(91+184*j,504,174,50,Options[j],TEXT("profile:body:")+I(j),Txt(Data,TEXT("body"))==I(j)?1:0);
    }
    D.Button(91,625,259,55,TEXT("Åpne garasjen"),TEXT("garage"),1);
    D.Button(367,625,266,55,TEXT("Logg ut"),TEXT("logout"));
    D.Block(719,211,661,514);
    D.Label(758,269,TEXT("Konto og lagring"),28,Paper,1);
    D.Label(758,329,Guest?(English()?TEXT("Export your ride before leaving."):TEXT("Eksporter turen før du avslutter.")):(Yes(Data,TEXT("remember"))?TEXT("Husk meg er på for denne PC-en."):TEXT("Logg inn igjen neste gang du starter.")),19,Blue,0,580);
    D.Label(758,391,Guest?(English()?TEXT("Guest progress is temporary."):TEXT("Fremdrift for gjester er midlertidig.")):(English()?TEXT("Your rides and equipment stay on this PC."):TEXT("Turene og utstyret ditt lagres på denne PC-en.")),18,Paper,0,580);
    D.Label(758,435,TEXT("I dagboka kan du lagre hver tur som en FIT-fil."),18,Paper);
    D.Label(758,480,English()?TEXT("The browser game has separate progress."):TEXT("Nettleserspillet har egen fremdrift."),17,Muted,0,579);
    D.RawButton(758,625,274,55,English()?TEXT("Språk  /  Norsk"):TEXT("Language  /  English"),TEXT("language"),2);
    D.Button(1048,625,291,55,TEXT("Treningsdagbok"),TEXT("journal"),1);
}
