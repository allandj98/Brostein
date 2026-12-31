// Decoded on selection, outside Slate paint. Keep only the current pair.
struct FRouteGallery {
    FString Id,Requested;
    int Zoom=0;
    FSlateBrush Photo[2];
    TStrongObjectPtr<UTexture2D> Texture[2];
    void Select(const FString& Key,const FString& FamilyKey){
        if(Requested==Key)return;
        Requested=Key;
        LoadPair(Key);
        if(Key!=FamilyKey && (!Texture[0].IsValid() || !Texture[1].IsValid()))LoadPair(FamilyKey);
    }
    void LoadPair(const FString& Key){
        Id=Key;Zoom=0;
        for(int K=0;K<2;++K){
            Photo[K].SetResourceObject(nullptr);
            Texture[K].Reset();
            if(Id.IsEmpty() || Id.Len()>50 || Id.Contains(TEXT("..")) || Id!=FPaths::GetCleanFilename(Id))continue;
            const FString File=FPaths::ProjectContentDir()/TEXT("Rides/RoutePhotos")/(Key+TEXT("-")+I(K+1)+TEXT(".jpg"));
            TArray<uint8> Bytes;
            if(IFileManager::Get().FileSize(*File)>600000 || !FFileHelper::LoadFileToArray(Bytes,*File))continue;
            UTexture2D* Tex=FImageUtils::ImportBufferAsTexture2D(Bytes);
            if(!Tex || Tex->GetSizeX()!=640 || Tex->GetSizeY()!=320)continue;
            Texture[K].Reset(Tex);
            Photo[K].SetResourceObject(Tex);
            Photo[K].DrawAs=ESlateBrushDrawType::Image;
        }
    }
    void Draw(FInk& D,int K,float X,float Y,float W)const{
        if(Texture[K].IsValid())
            FSlateDrawElement::MakeBox(D.List,++D.Layer,D.Rect(X,Y,W,W*.5f),&Photo[K],ESlateDrawEffect::None,Col::White);
    }
    void Pair(FInk& D)const{
        const bool Over=Texture[0].IsValid() && D.Hit(680,249,386,193,TEXT("photo:1"));
        D.Box(678,247,390,197,Over?Blue:Panel,4);
        Draw(D,0,680,249,386);
        if(Texture[1].IsValid()){
            const bool Second=D.Hit(953,379,102,51,TEXT("photo:2"));
            D.Box(951,377,106,55,Second?Blue:Paper,3);
            Draw(D,1,953,379,102);
        }
        D.Box(692,397,62,32,Op(Ink,.82f),9);
        D.RawLabel(723,413,TEXT("1 / 2"),15,Paper,1,54,1);
    }
    void Enlarge(FInk& D,const FString& Name)const{
        D.Zones.Reset();
        D.Box(-D.X0,-D.Y0,1440+2*D.X0,810+2*D.Y0,Op(Ink,.94f));
        D.Hit(0,0,1440,810,TEXT("photo:0"));
        D.Label(120,69,Name,34,Paper,1,836);
        D.Label(1010,69,I(Zoom)+TEXT(" / 2"),20,Muted,1);
        D.Button(1110,43,210,51,English()?TEXT("Close"):TEXT("Lukk"),TEXT("photo:0"),2);
        Draw(D,Zoom-1,120,112,1200);
        D.Button(38,377,57,70,TEXT("‹"),TEXT("photo:")+I(3-Zoom),2,34);
        D.Button(1345,377,57,70,TEXT("›"),TEXT("photo:")+I(3-Zoom),2,34);
        for(int K=1;K<=2;++K)D.Box(674+32*(K-1),745,26,5,Zoom==K?Blue:Muted,2);
    }
};

struct FRouteText {const TCHAR* Id;const TCHAR* First;const TCHAR* Second;const TCHAR* EnFirst;const TCHAR* EnSecond;};
static const FRouteText RideGuide[]={
    {TEXT("calpecosta"),TEXT("Følg kysten fra Calp til La Fustera og ta CV-745 opp til Benissa."),
          TEXT("Etter toppen går det utfor tilbake til Calp."),TEXT("Ride from Calp to La Fustera and climb to Benissa on the CV-745."),TEXT("Descend to Calp after the summit.")},
        {TEXT("calpevall"),TEXT("Følg småbuktene til Moraira og klatre mot Teulada."),
          TEXT("Sving inn i Vall de Pop via Gata, Llíber og Xaló."),TEXT("Follow the coves to Moraira and climb towards Teulada."),TEXT("Turn into Vall de Pop via Gata, Llíber and Xaló.")},
        {TEXT("calperates"),TEXT("Ta tiden opp Coll de Rates fra Parcent. Trykk K for å vise listen."),
          TEXT("6,5 km fra 29,73 km. Kun innloggede sensorturer teller på listen."),TEXT("Time the Coll de Rates from Parcent. Press K to see results."),TEXT("6.5 km from km 29.73. Ranked rides require a profile and a power sensor.")},
        {TEXT("rvvblue"),TEXT("Fra Centrum Ronde van Vlaanderen i Oudenaarde og tilbake."),
     TEXT("På brostein over Oude Kwaremont, Paterberg, Koppenberg og Taaienberg."),
     TEXT("Start and finish at Centrum Ronde van Vlaanderen in Oudenaarde."),
     TEXT("Take on the cobbles of Oude Kwaremont, Paterberg, Koppenberg and Taaienberg.")},
    {TEXT("rvvyellow"),TEXT("Fra Centrum Ronde van Vlaanderen i Oudenaarde via Wannegem-Lede."),
     TEXT("Finn rytmen på Paddestraat og spar krefter til Volkegemberg."),
     TEXT("Leave Centrum Ronde van Vlaanderen in Oudenaarde for Wannegem-Lede."),
     TEXT("Settle into a rhythm on Paddestraat and save something for Volkegemberg.")},
    {TEXT("rvvred"),TEXT("Fra Oudenaarde til kapellet på Muur van Geraardsbergen."),
     TEXT("Bosberg, Berendries og Eikenberg venter på vei tilbake til museet."),
     TEXT("Ride from Oudenaarde to the chapel on the Muur van Geraardsbergen."),
     TEXT("Climb Bosberg, Berendries and Eikenberg on the return to the museum.")},
    {TEXT("hamar-gasbu"),TEXT("Start inne i Vikingskipet, sykle opp til Gåsbu og tilbake til hallen."),
     TEXT("Velg «Ta ett drag til» eller trykk E før rundkjøringa på vei ned."),
     TEXT("Start inside Vikingskipet, climb to Gåsbu and ride back to the arena."),
     TEXT("Select “One more climb” or press E before the roundabout on the way down.")},
    {TEXT("hamar-tangen"),TEXT("Fra Vikingskipet gjennom Stange til Tangen."),
     TEXT("Sving innom Romedal og klatre til Gåsbu før mål inne i hallen."),
     TEXT("Start in Vikingskipet and ride through Stange to Tangen."),TEXT("Pass through Romedal and climb to Gåsbu before finishing in the arena.")},
    {TEXT("torrox-frigiliana"),TEXT("Følg kysten fra Camping El Pino til Nerja."),
     TEXT("Klatre til Frigiliana og trill ned mot Torrox på vei tilbake."),
     TEXT("Follow the coast from Camping El Pino to Nerja."),TEXT("Climb to Frigiliana and descend towards Torrox on your way back.")},
    {TEXT("torrox-competa"),TEXT("Start på Camping El Pino og følg kysten vestover til Algarrobo."),
     TEXT("Klatre gjennom Sayalonga til Cómpeta før utforkjøringen mot Torrox."),
     TEXT("Ride west along the coast from Camping El Pino to Algarrobo."),TEXT("Climb through Sayalonga to Cómpeta and descend towards Torrox.")},
    {TEXT("torrox-gran-vuelta"),TEXT("Fra El Pino via Nerja og Frigiliana til Alto del Portichuelo og Cómpeta."),
     TEXT("Kjør ned via Sayalonga til Algarrobo og følg kysten hjem."),
     TEXT("Ride via Nerja and Frigiliana to Alto del Portichuelo and Cómpeta."),TEXT("Descend through Sayalonga to Algarrobo and follow the coast home.")},
    {TEXT("tryvann"),TEXT("Fra Gressbanen forbi Holmenkollbakken til Tryvannstårnet."),
     TEXT("Ta tiden på klatringen og trill ned via parkeringsplassen."),TEXT("Climb past the Holmenkollen ski jump to Tryvann Tower."),TEXT("Time your climb and roll back down through the car park.")},
    {TEXT("kongsveien"),TEXT("Start ved Operaen og følg trikkeskinnene opp Kongsveien."),
     TEXT("Over Ekeberg får du en rask utforkjøring hjem til Bjørvika."),TEXT("Start by the Opera House and follow the tram up Kongsveien."),TEXT("Cross Ekeberg and descend into Bjørvika.")},
    {TEXT("sorkedalen"),TEXT("Fra Bogstad langs vannet til Skansebakken og tilbake."),
     TEXT("Klatre Olaf Bulls vei og Tryvann. Returen går ned til Ankerveien."),TEXT("Follow the lake from Bogstad to Skansebakken and back."),TEXT("Climb Olaf Bulls vei and Tryvann. Cool down to Ankerveien.")},
    {TEXT("maridalen"),TEXT("Følg Maridalsvannet fra Teknisk museum via Hammeren til Skar."),
     TEXT("På vei tilbake passerer du kirkeruinene før neste runde."),TEXT("Follow the lake from the museum through Hammeren to Skar."),TEXT("Pass the church ruins on the way back for another lap.")},
    {TEXT("oslo-free"),TEXT("Velg startsted og vei underveis."),TEXT("Bruk pilene eller styret før hvert kryss."),TEXT("Pick a starting point and ride freely."),TEXT("Choose your turn with the arrows or handlebars.")},
    {TEXT("enebakk"),TEXT("Bilfri rittløype fra Skullerud via Rælingen og Ytre Enebakk."),
     TEXT("Du sykler alene. Spar litt til Skullerudknekkeren."),TEXT("Traffic-free from Skullerud via Rælingen and Ytre Enebakk."),TEXT("Ride solo and save something for the last climb.")},
    {TEXT("dawn-patrol"),TEXT("Fra Dildonissen opp Kongsveien og via Kolbotn til Svartskog."),
     TEXT("Følg fjorden forbi Ingierstrand og ta Solveien tilbake til start."),TEXT("Climb Kongsveien from Dildonissen and head for Svartskog via Kolbotn."),TEXT("Follow the fjord past Ingierstrand and return along Solveien.")},
    {TEXT("ring3"),TEXT("Fra Gressbanen via Smestad og Ullevaal til Teknisk museum."),
     TEXT("Hold høyrefila gjennom tunnelene mens trafikken passerer til venstre."),TEXT("Ride from Gressbanen past Smestad and Ullevaal to the museum."),TEXT("Keep right through the tunnels as traffic passes to your left.")},
    {TEXT("oslo-3-kings"),TEXT("Start i Olaf Bulls vei. Ta Tryvann før du følger Ring 3 til Muselunden."),
     TEXT("Mål på Grefsenkollen. Fortsett 21,2 km tilbake til Ankerveien om du vil."),TEXT("Climb Olaf Bulls vei and Tryvann, then take Ring 3 to Muselunden."),TEXT("Finish on Grefsenkollen. The optional ride back covers 21.2 km.")},
    {TEXT("oslo-spesial"),TEXT("Fra Operaen opp Kongsveien og Ekebergbakken, så til Grefsenkollen."),
     TEXT("Ta Ring 3 vestover, klatre Tryvann og avslutt på toppen av Olaf Bulls vei."),TEXT("Start by the Opera House. Climb Kongsveien, Ekeberg and Grefsenkollen."),TEXT("Head west on Ring 3. Ride up Tryvann and finish atop Olaf Bulls vei.")},
    {TEXT("kopparen"),TEXT("Fra Fosenhallen gjennom Botngård mot masta på Kopparen."),
     TEXT("Etter 4,67 km går asfalten over i grus. Spar krefter til den bratte toppen."),TEXT("Ride from Fosenhallen through Botngård towards the summit mast."),TEXT("Gravel starts at 4.67 km. Save your legs for the steep finish.")},
    {TEXT("ghettodromen"),TEXT("Kjør så mange runder du vil på trebanen på Valle Hovin."),
     TEXT("Fire runder gir én kilometer. Du får rundetid ved hver passering."),TEXT("Ride as many laps as you like on the timber track at Valle Hovin."),TEXT("Four laps make a kilometre. Get a split each time you cross the line.")},
    {TEXT("lysebotn-opp"),TEXT("Rett fra fjorden inn i tunnelen og opp hårnålssvingene."),
     TEXT("Hold jevnt trykk i bakken helt til mål ved Øygardstøl."),TEXT("Leave the fjord, enter the tunnel and climb the switchbacks."),TEXT("Hold a steady effort to the finish at Øygardstøl.")},
    {TEXT("sirdal-lysebotn"),TEXT("Start i Sirdal og følg fjellveien vestover til Øygardstøl."),
     TEXT("Avslutt med hårnålssvinger, tunnel og mål nede ved Lysefjorden."),TEXT("Cross the high plateau west from Sirdal to Øygardstøl."),TEXT("Descend the switchbacks and tunnel to finish by the fjord.")},
    {TEXT("lysebotn-sirdal"),TEXT("Klatre fra Lysefjorden gjennom tunnelen til Øygardstøl."),
     TEXT("Etter hårnålssvingene venter den åpne fjellveien over til Sirdal."),TEXT("Climb from Lysefjorden through the tunnel to Øygardstøl."),TEXT("Leave the hairpins for the open mountain road across to Sirdal.")},
};
