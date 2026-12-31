// Screen-level catalogue adapters. A row is a route family. A ride, a saved
// setup and a result always use the concrete course ID, including its variant.
#include "HubPlanData.inl"
static bool NorwayExtension(const FString& Id){
    return Id.StartsWith(TEXT("city-")) || Id.StartsWith(TEXT("troll-")) || Id.StartsWith(TEXT("geir-"));
}
static FString RouteFamily(const FString& Id){
    if(Id==TEXT("troll-short"))return TEXT("troll-classic");
    if(Id==TEXT("geir-return"))return TEXT("geir-sky");
    if(Id.StartsWith(TEXT("city-")) && Id.EndsWith(TEXT("-extra")))return Id.LeftChop(6);
    return Id;
}
static FString Family(const Obj& Course){
    const FString Parent=Txt(Course,TEXT("parent"));
    return Parent.IsEmpty()?RouteFamily(Txt(Course,TEXT("id"))):Parent;
}
static FString CountryOf(const Obj& Course){
    FString Key=Txt(Course,TEXT("country"));
    if(Key.IsEmpty())Key=Txt(Course,TEXT("region"));
    if(Key.Equals(TEXT("NO"),ESearchCase::IgnoreCase)||Key==TEXT("Norway"))return TEXT("Norge");
    if(Key.Equals(TEXT("BE"),ESearchCase::IgnoreCase)||Key==TEXT("Belgium"))return TEXT("Belgia");
    if(Key.Equals(TEXT("ES"),ESearchCase::IgnoreCase)||Key==TEXT("Spain"))return TEXT("Spania");
    if(Key.Equals(TEXT("FR"),ESearchCase::IgnoreCase)||Key==TEXT("France"))return TEXT("Frankrike");
    return Key;
}
static bool FrenchRoad(const Obj& Course){
    return CountryOf(Course)==TEXT("Frankrike");
}
static bool CanWarmUpIndoors(const FString& Id){
    return Id==TEXT("fr-galibier") || Id==TEXT("fr-galibier-valloire");
}
static FString AreaOf(const Obj& Course);
// Labels describe how the rider enters and leaves an itinerary. Parentage,
// inclusion, order, timing, map and surface are always read from the catalogue.
static FString OptionTitle(const Obj& Course){
    const bool En=English();
    const FString Id=Txt(Course,TEXT("id"));
    if(Id==TEXT("fr-champs"))return En?TEXT("5 laps"):TEXT("5 runder");
    if(Id==TEXT("fr-champs-4"))return En?TEXT("4 laps"):TEXT("4 runder");
    if(Id==TEXT("fr-grand-final"))return En?TEXT("3 + 3 laps"):TEXT("3 + 3 runder");
    if(Id==TEXT("fr-grand-seine"))return En?TEXT("Seine + 3 + 3 laps"):TEXT("Seinen + 3 + 3 runder");
    if(Id==TEXT("fr-enfer"))return En?TEXT("From Warlaing"):TEXT("Fra Warlaing");
    if(Id==TEXT("fr-arenberg"))return En?TEXT("From Arenberg"):TEXT("Fra Arenberg");
    if(Id==TEXT("fr-riviera"))return En?TEXT("Finish in Menton"):TEXT("Mål i Menton");
    if(Id==TEXT("fr-riviera-retour"))return En?TEXT("Return to Nice"):TEXT("Retur til Nice");
    if(Id==TEXT("fr-madone"))return En?TEXT("From Nice"):TEXT("Fra Nice");
    if(Id==TEXT("fr-madone-monaco"))return En?TEXT("From Port Hercule"):TEXT("Fra Port Hercule");
    if(AreaOf(Course)==TEXT("ventoux")){
        if(Id==Family(Course))return En?TEXT("Summit finish"):TEXT("Mål på toppen");
        return FString(En?TEXT("Descent to "):TEXT("Ned til "))+(
            Family(Course)==TEXT("fr-bedoin")?TEXT("Bédoin"):Family(Course)==TEXT("fr-sault")?TEXT("Sault"):TEXT("Malaucène"));
    }
    if(Id==TEXT("fr-telegraphe"))return En?TEXT("Pass finish"):TEXT("Mål på passet");
    if(Id==TEXT("fr-telegraphe-valloire"))return En?TEXT("Down to Valloire"):TEXT("Ned til Valloire");
    if(Id==TEXT("fr-telegraphe-galibier"))return TEXT("+ Galibier");
    if(Id==TEXT("fr-galibier"))return En?TEXT("Descent first"):TEXT("Nedkjøring først");
    if(Id==TEXT("fr-galibier-valloire"))return En?TEXT("From Valloire"):TEXT("Fra Valloire");
    if(Id==TEXT("fr-galibier-double"))return TEXT("Télégraphe + Galibier");
    return Txt(Course,TEXT("title"));
}
static FString AreaOf(const Obj& Course){
    const FString Id=Txt(Course,TEXT("id"));
    if(Id.StartsWith(TEXT("geir-")))return TEXT("geir");
    if(Id.StartsWith(TEXT("troll-")))return TEXT("troll");
    if(Id.StartsWith(TEXT("city-")))return TEXT("oslo");
    if(Id.StartsWith(TEXT("rvv")))return TEXT("flanders");
    if(Id.StartsWith(TEXT("hamar-")))return TEXT("hamar");
    if(Id.StartsWith(TEXT("calpe")))return TEXT("calpe");
    if(Id.StartsWith(TEXT("torrox-")))return TEXT("torrox");
    if(Id.Contains(TEXT("lysebotn")))return TEXT("sirdal");
    if(Id==TEXT("kopparen"))return TEXT("fosen");
    for(const TCHAR* Key:{TEXT("tryvann"),TEXT("oslo-3-kings"),TEXT("oslo-spesial"),TEXT("kongsveien"),TEXT("sorkedalen"),
            TEXT("maridalen"),TEXT("ring3"),TEXT("enebakk"),TEXT("ghettodromen"),TEXT("dawn-patrol")})
        if(Id==Key)return TEXT("oslo");
    const FString Area=Txt(Course,TEXT("area"));
    if(!Area.IsEmpty())return Area;
    const FString Old=Txt(Course,TEXT("region"));
    return Old==CountryOf(Course)?FString():Old;
}
static FString AreaTitle(const FString& Key){
    const bool En=English();
    if(Key.IsEmpty())return En?TEXT("All areas"):TEXT("Alle områder");
    if(Key==TEXT("oslo"))return En?TEXT("Greater Oslo"):TEXT("Oslo og omegn");
    if(Key==TEXT("troll"))return En?TEXT("Trollstigen and Valldal"):TEXT("Trollstigen og Valldal");
    if(Key==TEXT("geir"))return En?TEXT("Geiranger and Dalsnibba"):TEXT("Geiranger og Dalsnibba");
    if(Key==TEXT("hamar"))return TEXT("Hamar");
    if(Key==TEXT("sirdal"))return En?TEXT("Lysebotn and Sirdal"):TEXT("Lysebotn og Sirdal");
    if(Key==TEXT("fosen"))return TEXT("Fosen");
    if(Key==TEXT("calpe"))return TEXT("Calpe");
    if(Key==TEXT("torrox"))return TEXT("Torrox");
    if(Key==TEXT("flanders"))return En?TEXT("Flanders"):TEXT("Flandern");
    if(Key==TEXT("paris"))return En?TEXT("Paris and Montmartre"):TEXT("Paris og Montmartre");
    if(Key==TEXT("roubaix"))return En?TEXT("Roubaix and Arenberg"):TEXT("Roubaix og Arenberg");
    if(Key==TEXT("azur"))return En?TEXT("Nice, Monaco and Menton"):TEXT("Nice, Monaco og Menton");
    if(Key==TEXT("ventoux"))return TEXT("Mont Ventoux");
    if(Key==TEXT("oisans"))return En?TEXT("Alpe d’Huez and Oisans"):TEXT("Alpe d’Huez og Oisans");
    if(Key==TEXT("galibier"))return En?TEXT("Télégraphe and Galibier"):TEXT("Télégraphe og Galibier");
    return Key;
}
static FString MatchText(FString S){
    S.ToLowerInline();
    // FString's lower-casing varies across platforms. Fold uppercase accents
    // explicitly and support pasted text with decomposed combining marks.
    FString Plain;
    Plain.Reserve(S.Len());
    for(TCHAR Ch:S){
        if(Ch>=0x0300 && Ch<=0x036f)continue;
        switch(Ch){
        case 0x00e0:case 0x00e1:case 0x00e2:case 0x00e4:case 0x00c0:case 0x00c1:case 0x00c2:case 0x00c4:Ch='a';break;
        case 0x00e7:case 0x00c7:Ch='c';break;
        case 0x00e8:case 0x00e9:case 0x00ea:case 0x00eb:case 0x00c8:case 0x00c9:case 0x00ca:case 0x00cb:Ch='e';break;
        case 0x00ed:case 0x00ee:case 0x00ef:case 0x00cd:case 0x00ce:case 0x00cf:Ch='i';break;
        case 0x00f3:case 0x00f4:case 0x00f6:case 0x00d3:case 0x00d4:case 0x00d6:Ch='o';break;
        case 0x00f9:case 0x00fa:case 0x00fb:case 0x00fc:case 0x00d9:case 0x00da:case 0x00db:case 0x00dc:Ch='u';break;
        case 0x0152:case 0x0153:Plain+=TEXT("oe");continue;
        case 0x2010:case 0x2011:case 0x2013:case 0x2014:case 0x2018:case 0x2019:case 39:case 45:Ch=' ';break;
        default:break;
        }
        Plain.AppendChar(Ch);
    }
    S=MoveTemp(Plain);
    S.ReplaceInline(TEXT("ø"),TEXT("o"));S.ReplaceInline(TEXT("ö"),TEXT("o"));
    S.ReplaceInline(TEXT("æ"),TEXT("ae"));S.ReplaceInline(TEXT("å"),TEXT("a"));
    S.ReplaceInline(TEXT("aa"),TEXT("a"));
    return S;
}
static FString RouteWords(const Obj& Course){
    const FString Id=Txt(Course,TEXT("id"));
    FString Words=Id+TEXT(" ")+Txt(Course,TEXT("title"))+TEXT(" ")+Txt(Course,TEXT("description"))+TEXT(" ")+
        Txt(Course,TEXT("aliases"))+TEXT(" ")+AreaTitle(AreaOf(Course))+TEXT(" ")+CountryOf(Course);
    for(const auto& Guide:RideGuide)if(RouteFamily(Id)==Guide.Id){
        Words+=FString(TEXT(" "))+Guide.First+TEXT(" ")+Guide.Second+TEXT(" ")+Guide.EnFirst+TEXT(" ")+Guide.EnSecond;break;
    }
    if(Id.StartsWith(TEXT("city-"))){
        Words+=TEXT(" Oslo sentrum city centre gateritt Akershus festning Vippetangen Skur 33 Rådhusplassen Aker Brygge Vika Henrik Ibsens gate Slottet Karl Johans gate Karl Johan Domkirken Stortorvet Torggata Hausmanns gate Fredensborgveien Damstredet Akersveien Gamle Aker St. Hanshaugen Alexander Kiellands plass Grünerløkka Birkelunden Thorvald Meyers gate Olaf Ryes plass Grønlandsleiret Barcode Dronning Eufemias gate Munch Operaen Deichman Langkaia Kvadraturen Christiania torv Myntgata Kongens gate Kontraskjæret Rådhusgata Nedre Slottsgate Normandieplassen Bjørvika");
        if(!Id.StartsWith(TEXT("city-crit")))Words+=TEXT(" Kongsveien Gamlebyen Ekeberg");
    }
    if(Id.StartsWith(TEXT("troll-"))){
        Words+=TEXT(" Sogge bru Isterdalen Stigfossen Stigfossbrua Trollstigplatået Trollstigen");
        if(Id!=TEXT("troll-short"))Words+=TEXT(" Åndalsnes Rauma");
        if(Id==TEXT("troll-fjord")||Id==TEXT("troll-grand"))Words+=TEXT(" Alnesreset Gudbrandsjuvet Sylte");
        if(Id==TEXT("troll-grand"))Words+=TEXT(" Trollveggen Linge");
    }
    if(Id.StartsWith(TEXT("geir-"))){
        Words+=TEXT(" Geiranger Grande Homlong havna");
        if(Id==TEXT("geir-orne")||Id==TEXT("geir-double"))Words+=TEXT(" Ørnesvingen Ørnevegen Eagle Road");
        if(Id!=TEXT("geir-orne"))Words+=TEXT(" Flydalsjuvet");
        if(RouteFamily(Id)==TEXT("geir-sky"))Words+=TEXT(" Djupvatnet Djupvasshytta Nibbevegen Skywalk");
    }
    if(Id.StartsWith(TEXT("hamar-")))Words+=TEXT(" Gåsbu Gåsbubakken");
    if(FrenchRoad(Course)){
        Words+=TEXT(" France Frankrike ")+OptionTitle(Course);
        if(AreaOf(Course)==TEXT("roubaix"))Words+=TEXT(" Paris Roubaix Paris-Roubaix");
    }
    const FString Folded=MatchText(Words);
    return Folded+TEXT(" ")+Folded.Replace(TEXT(" "),TEXT(""));
}
static const FHubRidePlan* RouteSample(const Obj& Course,bool Dirt){
    const FString Id=Txt(Course,TEXT("id"));
    for(const auto& Sample:HubRidePlans)
        if(Id==Sample.Id && Sample.Gravel==Dirt && FMath::Abs(Num(Course,TEXT("length"))-Sample.Length)<1.)return &Sample;
    return nullptr;
}
struct FRouteSurface {
    double Paved=0.,Stone=0.,Loose=0.,Timber=0.,Concrete=0.,Climb=0.;
    bool ConcreteTrack=false;
    explicit FRouteSurface(const Obj& Course,bool Dirt){
        const double Length=Num(Course,TEXT("length"));
        if(Txt(Course,TEXT("id"))==TEXT("ghettodromen")){Timber=250.;return;}
        const auto* Sample=RouteSample(Course,Dirt);
        Stone=Sample?Sample->Stone:Num(Course,TEXT("cobbles"));
        Loose=Dirt?Length:Sample?Sample->Loose:Num(Course,TEXT("gravel"));
        Climb=Sample?Sample->Climb:Num(Course,TEXT("longest"));
        // Concrete on the summit promenade is a road surface. Only the
        // historic outdoor track in the Roubaix finale is a velodrome.
        Concrete=FMath::Clamp(Num(Course,TEXT("concrete")),0.,FMath::Max(0.,Length-Loose-Stone));
        ConcreteTrack=Concrete>0. && AreaOf(Course)==TEXT("roubaix") && Txt(Course,TEXT("type"))==TEXT("classic");
        Paved=FMath::Max(0.,Length-Loose-Stone-Concrete);
    }
    bool Matches(const FString& Key)const{
        if(Key==TEXT("paved"))return Paved>0.;
        if(Key==TEXT("stone"))return Stone>0.;
        if(Key==TEXT("gravel"))return Loose>0.;
        if(Key==TEXT("track"))return Timber>0. || ConcreteTrack;
        return true;
    }
    FString Summary()const{
        const bool En=English();
        FString S;
        auto Part=[&](double M,const TCHAR* Name){
            if(M<=0.)return;
            if(!S.IsEmpty())S+=TEXT("   ·   ");
            S+=Name;S+=TEXT(" ");
            S+=M<1000.?I(FMath::RoundToInt32(M))+TEXT(" m"):Decimal(M*.001)+TEXT(" km");
        };
        Part(Paved,En?TEXT("Road"):TEXT("Asfalt"));
        Part(Stone,En?TEXT("Cobbles"):TEXT("Brostein"));
        Part(Loose,En?TEXT("Gravel"):TEXT("Grus"));
        Part(Timber,En?TEXT("Track"):TEXT("Trebane"));
        Part(Concrete,ConcreteTrack?(En?TEXT("Concrete track"):TEXT("Betongbane")):(En?TEXT("Concrete"):TEXT("Betong")));
        Part(Climb,En?TEXT("Longest climb"):TEXT("Lengste bakke"));
        return S;
    }
};
static bool TripType(const Obj& Course,const FString& Key){
    if(Key.IsEmpty())return true;
    const FString Id=Txt(Course,TEXT("id"));
    if(Key==TEXT("long"))return Num(Course,TEXT("length"))>=50000.;
    if(FrenchRoad(Course)){
        const FString Kind=Txt(Course,TEXT("type"));
        return Kind==Key || (Key==TEXT("loop") && Kind==TEXT("crit"));
    }
    const bool City=Id.StartsWith(TEXT("city-"));
    if(Key==TEXT("crit"))return City;
    if(Key==TEXT("track"))return Id==TEXT("ghettodromen");
    if(Key==TEXT("tt"))return Id==TEXT("ring3") || Id==TEXT("maridalen") || Id==TEXT("enebakk") || Id==TEXT("tryvann") || Id==TEXT("hamar-gasbu");
    if(Key==TEXT("climb"))return !City && (Num(Course,TEXT("longest"))>=2000. || Id==TEXT("tryvann") ||
        Num(Course,TEXT("ascent"))>=350. || Id==TEXT("kongsveien") || NorwayExtension(Id));
    if(Key==TEXT("loop"))return City || Id.StartsWith(TEXT("calpe")) || Id.StartsWith(TEXT("torrox-")) ||
        Id.StartsWith(TEXT("rvv")) || Id.StartsWith(TEXT("hamar-")) || Id==TEXT("maridalen") ||
        Id==TEXT("ghettodromen") || Id==TEXT("kongsveien") || Id==TEXT("dawn-patrol") || Id==TEXT("enebakk");
    return false;
}
static FString TripName(const FString& Key){
    const bool En=English();
    if(Key==TEXT("crit"))return En?TEXT("Criterium"):TEXT("Gateritt");
    if(Key==TEXT("classic"))return En?TEXT("Classic"):TEXT("Klassiker");
    if(Key==TEXT("long"))return En?TEXT("Long ride"):TEXT("Langtur");
    if(Key==TEXT("climb"))return En?TEXT("Climb"):TEXT("Klatring");
    if(Key==TEXT("tt"))return En?TEXT("Time trial"):TEXT("Tempo");
    if(Key==TEXT("loop"))return En?TEXT("Circuit"):TEXT("Rundløype");
    if(Key==TEXT("track"))return En?TEXT("Track"):TEXT("Bane");
    if(Key==TEXT("paved"))return En?TEXT("Asphalt"):TEXT("Asfalt");
    if(Key==TEXT("gravel"))return En?TEXT("Gravel"):TEXT("Grus");
    if(Key==TEXT("stone"))return En?TEXT("Cobbles"):TEXT("Brostein");
    return En?TEXT("Any"):TEXT("Alle");
}
static FString RouteDuration(double Sec,bool Compact=false){
    if(Sec<=0. || Sec>604800.)return TEXT("—");
    if(Sec<60.)return I(FMath::RoundToInt32(Sec))+TEXT(" s");
    const int Min=FMath::CeilToInt32(Sec/60.);
    if(Compact || Min<60)return I(Min)+TEXT(" min");
    return I(Min/60)+(English()?TEXT(" h "):TEXT(" t "))+I(Min%60)+TEXT(" min");
}

