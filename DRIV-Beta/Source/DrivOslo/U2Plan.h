#pragma once
#include "CoreMinimal.h"
#include "Misc/Base64.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Dom/JsonObject.h"

// Versioned, flattened workout exchange format. Each step runs exactly once.
// Importers can expand nested repeat groups before validating with FromJson.
namespace U2 {
constexpr int32 PlanLimit = 256;
struct FStep {
    // Kind: warmup, work, recovery, set recovery, cooldown, free.
    // Unit: seconds, metres, approach, climb, descent, finish.
    int32 Kind=1, Unit=0, Length=300, A=100, B=100, Rpm=0, Series=1;
    bool Pct=true, Range=false, Erg=true;
    int32 Start(int32 Ftp) const {return Pct?FMath::RoundToInt(Ftp*A*.01):A;}
    int32 End(int32 Ftp) const {return Pct?FMath::RoundToInt(Ftp*B*.01):B;}
    int32 Target(int32 Ftp,double Progress) const {
        if(Kind==5)return 0;
        return FMath::RoundToInt(Start(Ftp)+(End(Ftp)-Start(Ftp))*(Range?.5:FMath::Clamp(Progress,0.,1.)));
    }
    FString Label() const {
        static const TCHAR* Names[]={TEXT("Oppvarming"),TEXT("Arbeidsdrag"),TEXT("Pause"),TEXT("Seriepause"),TEXT("Nedkjøring"),TEXT("Fri sykling")};
        return Names[FMath::Clamp(Kind,0,5)];
    }
    FString Span() const {
        static const TCHAR* Units[]={TEXT("Tid"),TEXT("Distanse"),TEXT("Til bakken"),TEXT("Til toppen"),TEXT("Ned til start"),TEXT("Til mål")};
        return Unit==0?FString::Printf(TEXT("%d:%02d"),Length/60,Length%60):Unit==1?FString::FromInt(Length)+TEXT(" m"):FString(Units[FMath::Clamp(Unit,0,5)]);
    }
    int32 EstimateSec() const {
        // Non-time steps use indicative times for the chart only.
        const int32 Estimates[]={Length,FMath::Max(1,FMath::RoundToInt(Length*.12)),1080,1200,540,1440};
        return Estimates[FMath::Clamp(Unit,0,5)];
    }
    bool Valid() const {
        const int32 MaxPower=Pct?400:2000;
        return Kind>=0 && Kind<6 && Unit>=0 && Unit<6 && Length>0 && Length<=(Unit==1?500000:86400)
            && A>=1 && B>=1 && A<=MaxPower && B<=MaxPower && (!Range || A<=B)
            && Rpm>=0 && Rpm<=220 && Series>=1 && Series<=99 && !(Erg && Kind==5);
    }
};
struct FPlan {
    FString Id,Name,Description;
    int32 Category=0;
    TArray<FStep> Steps;
    bool Valid() const {
        if(Id.IsEmpty() || Id.Len()>64 || Name.TrimStartAndEnd().IsEmpty() || Name.Len()>64 ||
           Description.Len()>220 || Category<0 || Category>12 || Steps.IsEmpty() || Steps.Num()>PlanLimit)return false;
        for(const auto& S:Steps)if(!S.Valid()) return false;
        return true;
    }
};
struct FEstimate {
    int32 Seconds=0,Reps=0,Peak=0,Low=0,High=0,Kcal=0,Tss=0;
    bool Approx=false;
    double Intensity=0.;
    FEstimate(const FPlan& P,int32 Ftp){
        double Power4=0.,Joules=0.;
        for(const auto& S:P.Steps){
            const int32 Sec=S.EstimateSec();
            Seconds+=Sec;
            Approx|=(S.Unit!=0 || S.Kind==5);
            const int32 V=S.Kind==5?FMath::RoundToInt(Ftp*.65):S.Target(Ftp,.5);
            Peak=FMath::Max(Peak,S.Kind==5?V:FMath::Max(S.Start(Ftp),S.End(Ftp)));
            Joules+=double(V)*Sec;
            if(S.Kind==1){
                ++Reps;
                const int32 First=FMath::Min(S.Start(Ftp),S.End(Ftp));
                Low=Reps==1?First:FMath::Min(First,Low);
                High=FMath::Max(High,FMath::Max(S.Start(Ftp),S.End(Ftp)));
            }
            // Forecast only, using the integral of relative power^4 on linear ramps.
            const double X=double(S.Kind==5 || S.Range?V:S.Start(Ftp))/FMath::Max(Ftp,1);
            const double Y=double(S.Kind==5 || S.Range?V:S.End(Ftp))/FMath::Max(Ftp,1);
            Power4+=Sec*(X*X*X*X+X*X*X*Y+X*X*Y*Y+X*Y*Y*Y+Y*Y*Y*Y)/5.;
        }
        Kcal=FMath::RoundToInt(Joules/(.24*4184.));
        Intensity=FMath::Sqrt(FMath::Sqrt(Power4/FMath::Max(1,Seconds)));
        Tss=FMath::RoundToInt(FMath::Min(1.e8,Intensity*Intensity*Seconds/36.));
    }
};

using PlanObject=TSharedPtr<FJsonObject>;
using PlanValues=TArray<TSharedPtr<FJsonValue>>;
inline PlanObject ToJson(const FPlan& P){
    auto O=MakeShared<FJsonObject>();
    O->SetNumberField(TEXT("v"),1);O->SetStringField(TEXT("id"),P.Id);O->SetStringField(TEXT("name"),P.Name);
    O->SetStringField(TEXT("description"),P.Description);O->SetNumberField(TEXT("category"),P.Category);
    PlanValues Rows;
    for(const auto& S:P.Steps){
        PlanValues Row;
        for(int32 V:{S.Kind,S.Unit,S.Length,S.A,S.B,S.Rpm,S.Series,int32(S.Pct),int32(S.Range),int32(S.Erg)})
            Row.Add(MakeShared<FJsonValueNumber>(V));
        Rows.Add(MakeShared<FJsonValueArray>(Row));
    }
    O->SetArrayField(TEXT("steps"),Rows);
    return O;
}
inline bool FromJson(const PlanObject& O,FPlan& Out){
    FPlan P;
    const PlanValues* Rows=nullptr;
    int32 Version=0;
    if(!O || !O->TryGetNumberField(TEXT("v"),Version) || Version!=1 || !O->TryGetStringField(TEXT("id"),P.Id)
        || !O->TryGetStringField(TEXT("name"),P.Name) || !O->TryGetStringField(TEXT("description"),P.Description)
        || !O->TryGetNumberField(TEXT("category"),P.Category) || !O->TryGetArrayField(TEXT("steps"),Rows)
        || Rows->Num()>PlanLimit)return false;
    for(const auto& Row:*Rows){
        const PlanValues* Parts=nullptr;
        if(!Row || !Row->TryGetArray(Parts) || Parts->Num()!=10)return false;
        int32 V[10];
        for(int32 J=0;J<10;++J){
            double N=0.;
            if(!(*Parts)[J] || !(*Parts)[J]->TryGetNumber(N) || !FMath::IsFinite(N) || N<0 || N>500000 || int32(N)!=N || (J>=7 && N>1))return false;
            V[J]=int32(N);
        }
        P.Steps.Add(FStep{V[0],V[1],V[2],V[3],V[4],V[5],V[6],V[7]!=0,V[8]!=0,V[9]!=0});
    }
    if(!P.Valid())return false;
    Out=MoveTemp(P);
    return true;
}
inline FString PlanJson(const PlanObject& O){
    FString Body;
    auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Body);
    if(O)FJsonSerializer::Serialize(O.ToSharedRef(),Writer);
    return Body;
}
inline FString Encode(const FPlan& P){return P.Valid()?FBase64::Encode(PlanJson(ToJson(P))):FString();}
inline bool Decode(const FString& Text,FPlan& Out){
    FString Body;
    if(Text.Len()>65536 || !FBase64::Decode(Text,Body))return false;
    PlanObject O;
    auto Reader=TJsonReaderFactory<>::Create(Body);
    return FJsonSerializer::Deserialize(Reader,O) && FromJson(O,Out);
}
inline FPlan& Selected(){static FPlan Value;return Value;}
inline const TCHAR* PlanCategory(int32 Index){
    static const TCHAR* Names[]={TEXT("Restitusjon"),TEXT("Rolig langkjøring"),TEXT("Utholdenhet"),TEXT("Tempo"),
        TEXT("Sweetspot"),TEXT("Terskel"),TEXT("VO2 maks"),TEXT("Anaerob kapasitet"),TEXT("Sprint"),TEXT("Styrketråkk"),
        TEXT("Bakkedrag"),TEXT("FTP-tester"),TEXT("Egne økter"),TEXT("Favoritter"),TEXT("Nylig gjennomført"),TEXT("Alle økter")};
    return Names[FMath::Clamp(Index,0,15)];
}
inline FStep MakeStep(int32 Kind,int32 Length,int32 A,int32 B=0,int32 Series=1,int32 Rpm=0,bool Erg=true,int32 Unit=0,bool Pct=true){
    return FStep{Kind,Unit,Length,A,B?B:A,Rpm,Series,Pct,false,Erg && Kind!=5};
}
inline TArray<FPlan> Catalog(){
    TArray<FPlan> Plans;
    auto Add=[&](const TCHAR* Id,const TCHAR* Name,int32 Category,const TCHAR* Description)->FPlan&{
        FPlan& P=Plans.AddDefaulted_GetRef();
        P.Id=Id;P.Name=Name;P.Description=Description;P.Category=Category;
        return P;
    };
    auto Steady=[&](const TCHAR* Id,const TCHAR* Name,int32 Category,int32 Mins,int32 Effort,const TCHAR* Info){
        auto& P=Add(Id,Name,Category,Info);
        P.Steps.Add(MakeStep(0,300,40,Effort));
        P.Steps.Add(MakeStep(1,(Mins-10)*60,Effort));
        P.Steps.Add(MakeStep(4,300,Effort,40));
    };
    auto Set=[&](const TCHAR* Id,const TCHAR* Name,int32 Category,int32 Reps,int32 Work,int32 Rest,int32 Power,
                 const TCHAR* Info,int32 Sets=1,int32 Rpm=0,bool Erg=true){
        auto& P=Add(Id,Name,Category,Info);
        P.Steps.Add(MakeStep(0,900,45,75));
        for(int32 S=1;S<=Sets;++S){
            if(S>1)P.Steps.Add(MakeStep(3,300,45,0,S-1));
            for(int32 K=0;K<Reps;++K){
                if(K)P.Steps.Add(MakeStep(2,Rest,48,0,S));
                P.Steps.Add(MakeStep(1,Work,Power,0,S,Rpm,Erg));
            }
        }
        P.Steps.Add(MakeStep(4,600,65,40,Sets));
    };
    Set(TEXT("vo5"),TEXT("5 × 5 min VO2 maks"),6,5,300,180,115,TEXT("Fem jevne drag med tre minutters rolig tråkk mellom. Hold effekten helt til siste drag."));
    Set(TEXT("vo4"),TEXT("6 × 4 min VO2 maks"),6,6,240,180,118,TEXT("Fire minutter om gangen med høy aerob belastning."));
    Set(TEXT("vo3"),TEXT("8 × 3 min VO2 maks"),6,8,180,150,120,TEXT("Bygg kapasitet gjennom korte drag med høy fart i beina."));
    Set(TEXT("v3015"),TEXT("30/15 · 3 serier"),6,13,30,15,120,TEXT("Tretten drag per serie. Hold trykk i pedalene gjennom de korte pausene."),3);
    Set(TEXT("v4020"),TEXT("40/20 · 3 serier"),6,10,40,20,118,TEXT("Tre serier på ti drag med fem minutter mellom seriene."),3);
    Set(TEXT("v3030"),TEXT("30/30 · 2 serier"),6,12,30,30,125,TEXT("Veksle mellom hardt og lett hvert halvminutt for å øve på fartsendringer."),2);
    Steady(TEXT("r20"),TEXT("20 min løsne opp"),0,20,46,TEXT("Lett bevegelse i beina med gradvis oppstart."));
    Steady(TEXT("r30"),TEXT("30 min restitusjon"),0,30,50,TEXT("Hold et mykt og uanstrengt tråkk hele veien."));
    Steady(TEXT("r45"),TEXT("45 min restitusjon"),0,45,52,TEXT("Trill lett med jevn kadens i den laveste wattsonen."));
    Steady(TEXT("e60"),TEXT("60 min rolig"),1,60,60,TEXT("En time med lav intensitet og stabil belastning."));
    Steady(TEXT("e90"),TEXT("90 min rolig"),1,90,62,TEXT("Hold deg på et behagelig nivå gjennom halvannen time."));
    Steady(TEXT("e120"),TEXT("120 min rolig"),1,120,63,TEXT("To timer jevn langkjøring. Øv på å holde samme effekt også mot slutten."));
    Steady(TEXT("e180"),TEXT("180 min langkjøring"),1,180,60,TEXT("Tre timer på jevn, lav belastning for å bygge utholdenhet."));
    Steady(TEXT("base"),TEXT("75 min utholdenhet"),2,75,70,TEXT("Samle tid med moderat tråkk uten avbrudd."));
    Set(TEXT("cad"),TEXT("6 × 6 min høy kadens"),2,6,360,120,68,TEXT("Lett motstand og raske bein. Sikt mot 105 omdreininger i minuttet."),1,105);
    Set(TEXT("base15"),TEXT("4 × 15 min utholdenhet"),2,4,900,180,74,TEXT("Fire lange bolker med tre minutters avlastning mellom."));
    Set(TEXT("tempo20"),TEXT("3 × 20 min tempo"),3,3,1200,300,82,TEXT("Hold et stødig tempo gjennom tre lange drag."));
    Set(TEXT("tempo10"),TEXT("4 × 10 min tempo"),3,4,600,120,85,TEXT("Korte pauser gir sammenhengende tempotrening."));
    Set(TEXT("ss15"),TEXT("3 × 15 min sweetspot"),4,3,900,300,91,TEXT("Jobb jevnt under terskel med fem minutter mellom dragene."));
    Set(TEXT("ss8"),TEXT("4 × 8 min sweetspot"),4,4,480,180,93,TEXT("Tren jevn watt på litt kortere drag under terskel."));
    Set(TEXT("ss25"),TEXT("2 × 25 min sweetspot"),4,2,1500,360,90,TEXT("To lange drag for å øve på vedvarende kraft."));
    Set(TEXT("th20"),TEXT("2 × 20 min terskel"),5,2,1200,420,98,TEXT("Bygg utholdenhet tett på terskel. Hold første drag kontrollert."));
    Set(TEXT("th10"),TEXT("4 × 10 min terskel"),5,4,600,180,100,TEXT("Fire drag ved FTP med tre minutter lett sykling mellom."));
    Set(TEXT("th8"),TEXT("5 × 8 min terskel"),5,5,480,120,100,TEXT("Korte pauser og jevnt trykk rundt terskel."));
    Set(TEXT("ana60"),TEXT("6 × 1 min kapasitet"),7,6,60,240,145,TEXT("Ett minutt hardt med god tid til å få tilbake kraften."));
    Set(TEXT("ana45"),TEXT("2 × 5 × 45 sek"),7,5,45,135,150,TEXT("Fem harde drag to ganger. Bruk seriepausen til å hente deg inn."),2);
    Set(TEXT("ana90"),TEXT("5 × 90 sek kapasitet"),7,5,90,240,132,TEXT("Lengre anaerobe drag med fire minutter aktiv pause."));
    Set(TEXT("s10"),TEXT("8 × 10 sek makssprint"),8,8,10,230,220,TEXT("Spurt i SIM med valgfritt gir. Oppgitt effekt er veiledende."),1,0,false);
    Set(TEXT("s15"),TEXT("6 × 15 sek akselerasjon"),8,6,15,285,190,TEXT("Bygg fart fra lav kadens i SIM. Ta god pause mellom spurtene."),1,0,false);
    Set(TEXT("s6"),TEXT("2 × 4 × 6 sek hurtighet"),8,4,6,174,200,TEXT("Korte spurter i SIM. Hold god teknikk i begge serier."),2,0,false);
    Set(TEXT("g5"),TEXT("6 × 5 min styrketråkk"),9,6,300,150,83,TEXT("Sitt rolig i setet og hold omtrent 60 omdreininger i minuttet."),1,60);
    Set(TEXT("g8"),TEXT("4 × 8 min styrketråkk"),9,4,480,180,85,TEXT("Lengre drag med jevn belastning og lav kadens."),1,65);
    Set(TEXT("climb"),TEXT("4 × 12 min bakketempo"),10,4,720,300,93,TEXT("Finn riktig gir i SIM og hold et kontrollert tempo i bakken."),1,80,false);
    {
        auto& P=Add(TEXT("hill"),TEXT("4 × bakke · Gåsbu"),10,TEXT("Velg Gåsbu. Varm opp fra Vikingskipet, kjør fire drag fra rundkjøringen og returner til hallen."));
        P.Steps.Add(MakeStep(0,1080,50,72,1,0,false,2));
        for(int32 J=0;J<4;++J){
            if(J)P.Steps.Add(MakeStep(2,540,50,0,1,0,false,4));
            P.Steps.Add(MakeStep(1,1200,98,0,1,0,false,3));
        }
        P.Steps.Add(MakeStep(4,1440,60,42,1,0,false,5));
    }
    {
        auto& P=Add(TEXT("progress"),TEXT("3 × 12 min progressivt"),3,TEXT("Begynn kontrollert og øk effekten trinnløst opp mot terskel på hvert drag."));
        P.Steps.Add(MakeStep(0,720,45,75));
        for(int32 J=0;J<3;++J){
            if(J)P.Steps.Add(MakeStep(2,180,50));
            P.Steps.Add(MakeStep(1,720,78,100));
        }
        P.Steps.Add(MakeStep(4,480,65,42));
    }
    {
        auto& P=Add(TEXT("pyramid"),TEXT("Pyramide · 1 til 5 min"),6,TEXT("Øk lengden til fem minutter og forkort deretter dragene. De korteste dragene går hardest."));
        P.Steps.Add(MakeStep(0,900,45,75));
        for(int32 J=0;J<9;++J){
            const int32 N=5-FMath::Abs(J-4);
            if(J)P.Steps.Add(MakeStep(2,120,50));
            P.Steps.Add(MakeStep(1,N*60,127-4*N));
        }
        P.Steps.Add(MakeStep(4,600,65,45));
    }
    {
        auto& P=Add(TEXT("ftp20"),TEXT("20 minutters FTP-test"),11,TEXT("Kjør testdraget i SIM. 95 % av snitteffekten i 20 minutter gir et grovt FTP-anslag."));
        P.Steps={MakeStep(0,1200,45,80),MakeStep(1,300,110,0,1,0,false),MakeStep(2,600,50),
            MakeStep(1,1200,105,0,1,0,false),MakeStep(4,900,65,40)};
    }
    {
        auto& P=Add(TEXT("ramp"),TEXT("Rampetest"),11,TEXT("Ett minutt per trinn. Avslutt testen når du ikke holder kadensen. Vurder resultatet før du endrer FTP."));
        P.Steps.Add(MakeStep(0,600,40,55));
        for(int32 R=60;R<=170;R+=5)P.Steps.Add(MakeStep(1,60,R));
        P.Steps.Add(MakeStep(4,600,60,40));
    }
    {
        auto& P=Add(TEXT("five"),TEXT("5 × 5 min · 420 W"),6,TEXT("Fast watt. Varm opp fra 150 til 250 W. Kjør fem drag med tre minutters pause på 150 W mellom."));
        P.Steps.Add(MakeStep(0,1200,150,250,1,0,true,0,false));
        for(int32 J=0;J<5;++J){
            if(J)P.Steps.Add(MakeStep(2,180,150,0,1,0,true,0,false));
            P.Steps.Add(MakeStep(1,300,420,0,1,0,true,0,false));
        }
        P.Steps.Add(MakeStep(4,900,200,100,1,0,true,0,false));
    }
    {
        auto& P=Add(TEXT("check"),TEXT("Funksjonstest · 24 sek"),0,TEXT("Prøv tre korte drag og to pauser med manuell testwatt. Sjekk trinnskifte og nedtelling."));
        P.Steps={MakeStep(1,6,55),MakeStep(2,3,45),MakeStep(1,6,60),MakeStep(2,3,45),MakeStep(1,6,65)};
    }
    return Plans;
}

struct FBook {
    FString Path;
    TArray<FString> Stars,History;
    TArray<FPlan> Mine;
    bool ReadOnly=false;
    bool Save() const {
        if(Path.IsEmpty())return true;
        if(ReadOnly)return false;
        auto O=MakeShared<FJsonObject>();
        O->SetNumberField(TEXT("version"),1);
        auto Strings=[](const TArray<FString>& Names){
            PlanValues Out;
            for(const auto& Name:Names)Out.Add(MakeShared<FJsonValueString>(Name));
            return Out;
        };
        O->SetArrayField(TEXT("stars"),Strings(Stars));O->SetArrayField(TEXT("history"),Strings(History));
        PlanValues Plans;
        for(const auto& P:Mine)Plans.Add(MakeShared<FJsonValueObject>(ToJson(P)));
        O->SetArrayField(TEXT("mine"),Plans);
        const FString Body=PlanJson(O);
        const FString Tmp=Path+TEXT(".tmp");
        return !Body.IsEmpty() && FFileHelper::SaveStringToFile(Body,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) &&
            IFileManager::Get().Move(*Path,*Tmp,true,false,false,true);
    }
    void Open(const FString& Folder){
        *this=FBook();
        Selected()=FPlan();
        if(Folder.IsEmpty())return;
        Path=Folder/TEXT("workouts-v1.json");
        if(!FPaths::FileExists(Path))return;
        ReadOnly=true;
        FString Body;
        if(IFileManager::Get().FileSize(*Path)>8*1024*1024 || !FFileHelper::LoadFileToString(Body,*Path))return;
        auto Reader=TJsonReaderFactory<>::Create(Body);
        PlanObject O;
        const PlanValues* Plans=nullptr;
        int32 Version=0;
        if(!FJsonSerializer::Deserialize(Reader,O) || !O || !O->TryGetNumberField(TEXT("version"),Version) || Version!=1
            || !O->TryGetStringArrayField(TEXT("stars"),Stars) || !O->TryGetStringArrayField(TEXT("history"),History)
            || !O->TryGetArrayField(TEXT("mine"),Plans) || Plans->Num()>256)return;
        for(const auto& Row:*Plans){
            const PlanObject* Item=nullptr;
            FPlan P;
            if(!Row || !Row->TryGetObject(Item) || !FromJson(*Item,P) || !P.Id.StartsWith(TEXT("local-")))return;
            Mine.Add(MoveTemp(P));
        }
        ReadOnly=false;
    }
};
inline FBook& Book(){static FBook Value;return Value;}
inline bool Completed(const FString& Id){
    if(Id.IsEmpty())return false;
    auto& B=Book();
    B.History.Remove(Id);
    B.History.Insert(Id,0);
    if(B.History.Num()>12)B.History.SetNum(12);
    return B.Save();
}
}
