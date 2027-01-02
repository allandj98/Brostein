// Training settings belong to the current account. Weight and height reuse
// the original service paths so the rider rig, physics and diary stay in sync.
bool SDrivLobby::ActU2Profile(const FString& K,const FString& V){
    if(K==TEXT("u2profile")&&Yes(Data,TEXT("login"))){Go(Page::TrainingProfile);return true;}
    if(Current!=Page::TrainingProfile)return false;
    const int N=FCString::Atoi(*V);
    if(K==TEXT("u2tab")){U2ProfileTab=FMath::Clamp(N,0,2);return true;}
    auto& C=U2::Settings();
    auto Before=C;
    auto FieldValue=[&](const FString& Name)->int*{
        if(Name==TEXT("u2ftp"))return &C.Ftp;
        if(Name==TEXT("u2max"))return &C.MaxHR;
        if(Name==TEXT("u2rest"))return &C.Rest;
        if(Name==TEXT("u2threshold"))return &C.Threshold;
        if(Name.StartsWith(TEXT("u2wzone")))return &C.Power[FMath::Clamp(FCString::Atoi(*Name.Mid(7)),0,5)];
        if(Name.StartsWith(TEXT("u2hzone")))return &C.Heart[FMath::Clamp(FCString::Atoi(*Name.Mid(7)),0,3)];
        return nullptr;
    };
    if(K==TEXT("u2edit")){
        int* P=FieldValue(V);
        if(P){Field=V;Entry=I(*P);Modal=TEXT("edit");ResetText=true;}
        return true;
    }
    if(K==TEXT("accept") && Modal==TEXT("edit") && Field.StartsWith(TEXT("u2"))){
        int* P=FieldValue(Field);
        if(!P)return true;
        *P=FCString::Atoi(*Entry);
        if(Field.StartsWith(TEXT("u2wzone")))C.OwnPower=true;
        if(Field.StartsWith(TEXT("u2hzone")))C.OwnHeart=true;
        C.Defaults();
        if(!C.Valid()){
            C=Before;ResetText=true;
            if(Field==TEXT("u2ftp"))Note(TEXT("Velg en FTP fra 50 til 700 W."),true);
            else if(Field.Contains(TEXT("zone")))Note(TEXT("Grensene må stige fra sone til sone. Høyeste pulsgrense skal være under makspuls."),true);
            else Note(TEXT("Makspuls 100–250. Hvilepuls må være minst 20 og under terskelpuls, som må være under makspuls."),true);
            return true;
        }
        Field.Empty();Modal.Empty();
    }else if(K==TEXT("u2default")){
        if(N==1)C.OwnHeart=false;else C.OwnPower=false;
        C.Defaults();
    }else if(K==TEXT("u2view"))C.View=FMath::Clamp(N,0,4);
    else if(K==TEXT("u2slot")){U2Slot=FMath::Clamp(N,0,5);return true;}
    else if(K==TEXT("u2metric")){
        C.Custom[U2Slot]=FMath::Clamp(N,0,19);
        C.View=4;U2Slot=(U2Slot+1)%6;
    }else return false;
    if(!U2::SaveProfile()){C=Before;Note(TEXT("Kunne ikke lagre treningsprofilen."),true);}
    else if(C.Ftp!=Before.Ftp)Send(TEXT("diaryftp"),I(C.Ftp));
    return true;
}

void SDrivLobby::PaintU2Profile(FInk& D)const{
    const auto& C=U2::Settings();
    D.Label(55,143,TEXT("Treningsprofil"),40,Paper,2);
    D.Label(57,183,Yes(Data,TEXT("guest"))?TEXT("Gjestevalg gjelder fram til utlogging."):TEXT("Endringer lagres automatisk på profilen din."),17,Muted);
    const TCHAR* Tabs[]={TEXT("Rytter"),TEXT("Soner"),TEXT("Datafelt")};
    for(int j=0;j<3;j++)D.Button(865+j*176,122,165,51,Tabs[j],TEXT("u2tab:")+I(j),U2ProfileTab==j?1:0,18);
    if(U2ProfileTab==0){
        D.Block(53,211,614,510);D.Block(683,211,704,510);
        D.Label(85,258,TEXT("Kropp og kapasitet"),25,Paper,1);
        const TCHAR* Rows[]={TEXT("Kroppsvekt"),TEXT("Høyde"),TEXT("FTP"),TEXT("Makspuls"),TEXT("Hvilepuls"),TEXT("Terskelpuls")};
        const FString Values[]={Txt(Data,TEXT("kg"))+TEXT(" kg"),Txt(Data,TEXT("cm"))+TEXT(" cm"),I(C.Ftp)+TEXT(" W"),
            I(C.MaxHR)+TEXT(" bpm"),I(C.Rest)+TEXT(" bpm"),I(C.Threshold)+TEXT(" bpm")};
        const TCHAR* Actions[]={TEXT("edit:kg"),TEXT("edit:height"),TEXT("u2edit:u2ftp"),TEXT("u2edit:u2max"),TEXT("u2edit:u2rest"),TEXT("u2edit:u2threshold")};
        for(int j=0;j<6;j++){
            float Y=312+j*65;D.Label(87,Y+2,Rows[j],19,Muted,1);
            D.Button(359,Y-22,272,48,Values[j],Actions[j],2,20);
        }
        D.Label(720,258,TEXT("Effekt og intensitet"),25,Paper,1);
        const double MassKg=FCString::Atod(*Txt(Data,TEXT("kg")));
        D.Label(720,328,MassKg>0?FString::Printf(TEXT("%.2f W/kg"),double(C.Ftp)/MassKg):FString(TEXT("–")),40,Mint,2);
        D.Label(720,375,TEXT("Terskeleffekt per kilo kroppsvekt"),18,Muted,0,618);
        for(int j=0;j<7;j++){
            const float X=720+j*90;
            D.Box(X,432-j*5.f,85,12+j*5.f,U2::Tint(j),5.f);
            D.Label(X+40,469,TEXT("S")+I(j+1),16,U2::Tint(j),1,82,1);
        }
        D.Label(720,522,TEXT("FTP skalerer øktene i biblioteket og brukes til IF og TSS."),18,Paper,0,625);
        D.Label(720,557,TEXT("Makspuls setter grensene for de fem pulssonene."),18,Paper,0,625);
        D.Label(720,592,TEXT("Egne sonegrenser beholdes når du endrer FTP eller makspuls."),17,Muted,0,625);
        D.Button(720,632,296,53,TEXT("Juster soner"),TEXT("u2tab:1"),1,18);
        D.Button(1031,632,315,53,TEXT("Velg datafelt"),TEXT("u2tab:2"),2,18);
        return;
    }
    if(U2ProfileTab==1){
        const TCHAR* Names[]={TEXT("Aktiv restitusjon"),TEXT("Utholdenhet"),TEXT("Tempo"),TEXT("Terskel"),TEXT("VO2 maks"),TEXT("Anaerob kapasitet"),TEXT("Sprint")};
        for(int side=0;side<2;side++){
            const float X=53+676*side;
            D.Block(X,211,658,522);
            const int Count=side?5:7;
            const int* Limits=side?C.Heart:C.Power;
            const bool Own=side?C.OwnHeart:C.OwnPower;
            const FString Unit=side?TEXT(" bpm"):TEXT(" W");
            D.Label(X+28,251,side?TEXT("Pulssoner"):TEXT("Wattsoner"),25,Paper,1);
            D.Label(X+628,251,Own?FString(TEXT("Egne grenser")):side?I(C.MaxHR)+TEXT(" bpm maks"):I(C.Ftp)+TEXT(" W FTP"),17,Mint,1,260,2);
            D.Label(X+29,290,TEXT("Sone"),16,Muted);D.Label(X+342,290,TEXT("Fra"),16,Muted);D.Label(X+495,290,TEXT("Til og med"),16,Muted);
            for(int j=0;j<Count;j++){
                const float Y=329+j*49;
                D.Box(X+28,Y-14,5,28,U2::Tint(j),2);
                D.Label(X+47,Y,(side?TEXT("I-"):TEXT("S"))+I(j+1),18,U2::Tint(j),1,52);
                D.Label(X+111,Y,side?I(FMath::RoundToInt(100.*(j?Limits[j-1]+1:1)/C.MaxHR))+TEXT("–")+I(FMath::RoundToInt(100.*(j==Count-1?C.MaxHR:Limits[j])/C.MaxHR))+TEXT(" %"):FString(Names[j]),18,Paper,1,215);
                D.Label(X+342,Y,I(j?Limits[j-1]+1:side?1:0)+Unit,18,Muted,0,116);
                if(j<Count-1)D.Button(X+464,Y-20,164,40,I(Limits[j])+Unit,(side?TEXT("u2edit:u2hzone"):TEXT("u2edit:u2wzone"))+I(j),2,17);
                else D.Label(X+546,Y,TEXT("og høyere"),17,Muted,0,161,1);
            }
            if(side){
                D.Label(X+28,594,TEXT("Standard følger fem norske intensitetssoner."),17,Muted);
                D.Label(X+28,620,TEXT("Også puls under 55 % regnes med i I-1."),17,Muted);
            }
            D.Button(X+28,659,600,46,side?TEXT("Tilbakestill etter makspuls"):TEXT("Tilbakestill etter FTP"),TEXT("u2default:")+I(side),2,17);
        }
        return;
    }
    D.Block(53,211,1334,518);
    D.Label(82,248,TEXT("Visning ved start"),23,Paper,1);
    D.Label(1356,248,TEXT("F3 bytter visning under turen"),17,Muted,1,450,2);
    for(int j=0;j<5;j++)D.Button(82+j*257,278,248,48,U2::Views(j),TEXT("u2view:")+I(j),C.View==j?1:2,18);
    D.Label(82,374,TEXT("Egendefinerte felt"),22,Paper,1);
    D.Label(1356,374,TEXT("Velg plassering og deretter målingen du vil se."),17,Muted,0,695,2);
    for(int j=0;j<6;j++)D.Button(82+j*214,402,205,51,I(j+1)+TEXT("   ")+U2::Caption(C.Custom[j],English()),TEXT("u2slot:")+I(j),U2Slot==j?1:0,17);
    for(int j=0;j<20;j++)D.Button(82+(j%5)*257,489+(j/5)*52,248,44,U2::Caption(j,English()),TEXT("u2metric:")+I(j),C.Custom[U2Slot]==j?1:2,17);
}
