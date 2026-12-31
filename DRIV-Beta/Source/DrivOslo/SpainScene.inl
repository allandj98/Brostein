#include "SpainLandscape.inl"
#include "SpainPlaces.inl"
#include "SpainGreen.inl"
#include "SpainSigns.inl"
#include "CalpeSigns.inl"


namespace DrivAxarquia
{
    // Build tarmac between the surveyed stations and the shoulder
    // geometry. Use the same road crown and UV channels as the Oslo rides.
    static void Pave(UProceduralMeshComponent* Part,const TArray<FVector>& Path,int32 Start,int32 End,const uint8* Info,bool SeparateSetts=false)
    {
        constexpr double Stations[]={-3.68,-3.34,-2.98,-2.64,-2.26,-1.52,-1.09,-.7,0.,
                                    .7,1.09,1.52,2.26,2.64,2.98,3.34,3.68};
        constexpr int32 Stride=UE_ARRAY_COUNT(Stations);
        const FVector Up=FVector::UpVector;
        Kopparen::RoadSection Deck;
        const double UVBase=FMath::FloorToDouble(Start*2./5.12);
        for(int32 I=Start;I<=End;++I)
        {
            const FVector Along=(Path[I<Path.Num()-1?I+1:1]-Path[I>0?I-1:Path.Num()-2]).GetSafeNormal();
            const FVector Right=FVector::CrossProduct(Up,Along).GetSafeNormal();
            const int32 Row=Deck.Positions.Num();
            const double S=I*2.;
            for(double D0:Stations)
            {
                const double D=D0*(Info[12+4*(I%(Path.Num()-1))+3]*.02/3.68);
                const double A=FMath::Abs(D0);
                // Road cross sections have a 5.152 cm drop where the asphalt meets the gutter.
                const double H=-2.8*FMath::Square(FMath::Min(A,3.35)/3.35)-2.352*FMath::Max(0.,A-3.35)/.33;
                const FVector N=FVector::CrossProduct(Along,Right-Up*(.056*D/(3.35*3.35))).GetSafeNormal();
                const double Shift=.07*FMath::Sin(.18*S+D);
                const double Wear=1.-FMath::SmoothStep(.04,.5,FMath::Abs(FMath::Abs(A-1.85-Shift)-.77));
                const double Dust=FMath::SmoothStep(3.,3.78,A+.06*FMath::Sin(.63*S+D));
                const double Batch=.5+.25*FMath::Sin(.078*S+D*.27)+.25*FMath::Cos(.031*S-.64*D);
                const double Ridge=FMath::SmoothStep(95.,370.,Path[I].Z*.01);
                const double Sweep=.53*FMath::Sin(.21*S+.67*D)+.35*FMath::Cos(.037*S-.31*D);
                const double L=.84+.27*Batch-.15*Wear+.034*FMath::Sin(S*.53+D*4.23)+.048*Sweep;
                const FColor Color(uint8((82.+61.*Dust+Ridge*6.)*L),uint8((83.+46.*Dust+Ridge*2.)*L),
                                   uint8((86.+13.*Dust-6.*Ridge)*L));
                Deck.Vertex(Path[I]+Right*(D*100.)+Up*H,Along,N,Color,S/5.12-UVBase+.095*Sweep,
                    D/5.12+.118*FMath::Sin(.129*S+.26*D),-.027-.056*Batch+.165*Wear-.089*Dust-.021*Ridge);
            }
            if(I<End && !(SeparateSetts && Info[12+4*I]))for(int32 J=0;J<Stride-1;++J)
            {
                const int32 A=Row+J;
                Deck.Quad(A,A+1,A+Stride+1,A+Stride);
            }
        }
        Deck.Submit(Part,1,Part->GetMaterial(1));
    }
    // AXR3. Per-station classifications follow the connected way chosen by
    // courses.py. The fourth byte stores the interpolated half width in 2cm units.
    constexpr int32 TileLength=160,Slots=8;
    static bool CheckRoad(const TArray<uint8>& Bytes,int32 Count)
    {
        if(Bytes.Num()<12 || Count<500 || Count>100000)return false;
        const uint8* B=Bytes.GetData();
        if(Town::U32(B)!=0x33525841u || Town::U32(B+4)!=uint32(Count))return false;
        const uint32 Islands=Town::U32(B+8);
        if(Islands>400u || 12+Count*4+int32(Islands)*20!=Bytes.Num())return false;
        for(int32 K=0;K<Count;++K)
        {
            const uint8* S=B+12+4*K;
            if(S[0]>31 || S[1]>4 || S[2]>4 || S[3]<140 || S[3]>184)return false;
        }
        for(uint32 I=0;I<Islands;++I)
        {
            const uint8* S=B+12+Count*4+20*I;
            const double R=Town::Number(S+16);
            if(Town::U32(S)>=uint32(Count) || !Town::Bounded(Town::Point(S+4)) || !(R>1. && R<40.))return false;
        }
        return true;
    }

    static void RoadDetail(UProceduralMeshComponent* Part,const TArray<FVector>& Path,
                           int32 Start,int32 End,const uint8* Data,const FString& Course)
    {
        using namespace Town;
        Geometry G;
        const int32 Count=Path.Num()-1;
        const uint8* Rows=Data+12;
        const bool Blanca=Course.StartsWith(TEXT("calpe"));
        auto Signs=[&](const auto& Marks)
        {
            for(const Guide::Mark& M:Marks)
            {
                if(M.At<Start || M.At>=End || M.At<1 || M.At>=Count)continue;
                const V Along=(Path[M.At+1]-Path[M.At-1]).GetSafeNormal2D();
                const V Right=V::CrossProduct(Z,Along);
                const V Q=Path[M.At]*.01+Right*(4.23+M.Span*.5)+Z*2.14;
                const C EdgeColor=Tone(M.Summit?0xfaf6e9:0xbb3127);
                const C FaceColor=Tone(M.Summit?0x804325:0xfaf6e9);
                const C Ink=Tone(M.Summit?0xfffef5:0x1f2224);
                for(int32 Side:{-1,1})
                    G.Box(Q+Right*(Side*M.Span*.32)-Z*1.55,Right*.043,Along*.04,Z*1.4,Tone(0x959b9b));
                G.Box(Q,Right*(M.Span*.5+.04),Along*.048,Z*.34,EdgeColor);
                G.Panel(Q-Along*.055,Right*(M.Span*.5-.015),Z*.285,-Along,FaceColor,FaceColor);
                if(M.Summit && Course==TEXT("calperates")){
                    const V Mid=Path[M.At]*.01;
                    const double Span=Rows[4*M.At+3]*.02-.46;
                    const C Chalk=Tone(0xfbf6df), Charcoal=Tone(0x25303a);
                    for(int T=0;T<3;++T)for(int J=-12;J<12;++J){
                        const V A=Mid+Along*((T-1)*.215)+Right*(Span*J/12.)+Z*.022;
                        const V B=A+Right*(Span/12.);
                        const C Ink2=((J+T+12)%2)?Chalk:Charcoal;
                        G.Quad(A,B,B+Along*.216,A+Along*.216,Z,Ink2,Ink2);
                    }
                }
                Lettering(G,Q-Along*.06,-Along,M.Span-.10,.036,M.Data,M.Strokes,Ink);
            }
        };
        if(Course==TEXT("calpecosta"))Signs(Marina::calpecosta);
        else if(Course==TEXT("calpevall"))Signs(Marina::calpevall);
        else if(Course==TEXT("calperates"))Signs(Marina::calperates);
        else if(Course==TEXT("torrox-competa"))Signs(Guide::Competa);
        else if(Course==TEXT("torrox-gran-vuelta"))Signs(Guide::GranVuelta);
        else Signs(Guide::Frigiliana);
        for(uint32 I=0; I<U32(Data+8); ++I)
        {
            const uint8* Row=Rows+4*Count+20*I;
            const int32 Anchor=int32(U32(Row));
            if(Anchor<Start || Anchor>=End)continue;
            const V Center=Point(Row+4);
            const double R=Number(Row+16);
            if(R>6. && Center.Z<110.)Grove::Palm(G,Center+Z*.39,.82,Anchor*.17);
            const int32 Segs=2*FMath::Clamp(int32(R*1.8),12,46);
            for(int32 J=0;J<Segs;++J)
            {
                const double A=J*2.*PI/Segs,B=(J+1)*2.*PI/Segs;
                V U(FMath::Cos(A),FMath::Sin(A),0.),W(FMath::Cos(B),FMath::Sin(B),0.);
                V L=Center+Z*.12+R*U,H=Center+Z*.12+R*W;
                C Kerb=Tone((J/2)%2?0xe9e3d4:0xaf5340);
                G.Quad(L-Z*1.7,H-Z*1.7,H,L,U,Multiply(Kerb,.68),Kerb);
                G.Quad(L,H,H-W*.25,L-U*.25,Z,Kerb,Kerb);
                G.Tri(L-U*.25,H-W*.25,Center+Z*.39,Tone(R<4.?0xc9b69a:0x899b48),Z);
            }
        }
        V A=V::ZeroVector,R=V::ZeroVector;
        for(int32 I=Start;I<=End;++I)
        {
            const int32 J=I%Count;
            const V F=(Path[J+1]-Path[J?J-1:Count-1]).GetSafeNormal();
            V U=V::CrossProduct(Z,F).GetSafeNormal();
            V O=Path[J]*.01;
            if(I>Start)
            {
                const uint8* Attr=Rows+(I-1)*4;
                const int32 Kind=Attr[0];
                const double Width=Attr[3]*.02;
                const double Next=Rows[4*J+3]*.02;
                const double Bleach=.925+.047*FMath::Cos(I*.293)+.028*FMath::Sin(I*2.28);
                const C Line=Multiply(Tone(0xeeeae0),Bleach);
                const bool Junction=Attr[1]==4 || Attr[2]==4;
                if(!(Kind&1) && !Junction && ((Kind&2) || (I%6)<2))
                    G.Quad(A-R*.059+Z*.009,A+R*.059+Z*.009,O+U*.059+Z*.009,O-U*.059+Z*.009,Z,Line,Line);
                for(int32 Side:{-1,1})
                {
                    const V Out=Side*R,Out2=Side*U;
                    const int32 Edge=Attr[Side<0?1:2];
                    const V L=A+Width*Out-Z*.05152, H=O+Next*Out2-Z*.05152;
                    if(Edge!=4 && !(Kind&16) && (!(Kind&4) || Width>3.2))
                        G.Quad(L-Out*.34+Z*.036,H-Out2*.34+Z*.036,H-Out2*.213+Z*.029,L-Out*.213+Z*.029,Z,Line,Line);
                    const V E=A+4.5*Out-Z*.062,D=O+4.5*Out2-Z*.062;
                    const C Gravel=Tone(Edge==4?0x5b5f62:Kind&4?0xb6aa95:0xb6a27e);
                    G.Quad(L,H,D,E,Z,Gravel,Multiply(Gravel,.88));
                    G.Quad(E,D,D-Z*5.65,E-Z*5.65,Out,Multiply(Gravel,.91),Multiply(Gravel,.64));
                    if(Edge==1)
                    {
                        const C Lip=Tone(I%3?0xd5caba:0xccc2b3);
                        G.Quad(L,H,H+Z*.151,L+Z*.151,-Out,Multiply(Lip,.6),Lip);
                        G.Quad(L+Z*.151,H+Z*.151,D+Z*.169,E+Z*.169,Z,Lip,Tone(0xc5aa8d));
                        G.Quad(E,D,D+Z*.169,E+Z*.169,Out,Lip,Lip);
                        const V Joint=(H-L).GetSafeNormal()*.011;
                        const V Curb=L+Z*.153;
                        G.Quad(Curb-Joint,Curb+Joint,E+Joint+Z*.171,E-Joint+Z*.171,Z,Tone(0x81746b),Tone(0x968476));
                        G.Quad(L-Joint-Out*.003,L+Joint-Out*.003,Curb+Joint-Out*.003,Curb-Joint-Out*.003,
                               -Out,Tone(0x5e5b54),Tone(0x827768));
                    }
                    // Mediterranean roadsides in the Marina Alta and Axarquia. Keep clear of the
                    // marked junctions and entrances and keep every stem off the road.
                    if(!Junction && I>3 && I+3<Count && G.P.Num()<68000 &&
                       (U-R).SizeSquared()<.008 && (Kind&1)==0 &&
                       Rows[(I-3)*4+(Side<0?1:2)]==Edge && Rows[(I+2)*4+(Side<0?1:2)]==Edge){
                        const int32 Rhythm=I+(Side<0?5:0);
                        const V X=F.GetSafeNormal2D();
                        const V Kerb=E-Out*.29+Z*.17;
                        const bool Low=O.Z<(Blanca?100.:72.);
                        if(Edge==1 && Low && Width<3.55 && Rhythm%14==4){
                            const double Size=.59+.10*FMath::Cos(I*.43);
                            G.Box(Kerb,Out*.27,X*.45,Z*.055,Tone(0x997d67));
                            if(Blanca || Rhythm%42!=4)Grove::Palm(G,Kerb,Size,1.87*I);
                            else Grove::Canopy(G,Kerb,.78,1.58*I,3u,false);
                        }else if(Edge==1 && Rhythm%28==12){
                            const C Iron=Tone(0x475860);
                            G.Box(Kerb+Z*.34,Out*.103,X*.103,Z*.37,Iron);
                            Grove::Timber(G,Kerb,Kerb+Z*5.18,.067,.038,Iron,Tone(0x839197),6);
                            G.Box(Kerb+Z*5.19-Out*.49,Out*.54,X*.045,Z*.046,Iron);
                            G.Box(Kerb+Z*5.14-Out*.91,Out*.30,X*.15,Z*.066,Iron);
                            G.Box(Kerb+Z*5.067-Out*.91,Out*.26,X*.125,Z*.012,Tone(0xffebb3));
                        }else if((Edge==0 || Edge==3) && Low && Rhythm%8==0 && Width<3.53){
                            const V Shrub=E-Out*.22;
                            const double Sz=.38+.15*FMath::Sin(I*2.73);
                            Grove::Crown(G,Shrub+Z*Sz*.59,Sz*.97,Sz,I*.32,Tone(0x627136),6);
                            if(Rhythm%24==0)for(int Bl=0;Bl<5;++Bl){
                                const V Tip=Shrub+Z*Sz*(1.+.31*FMath::Sin(Bl*4.2))+X*(.127*(Bl-2))-Out*.22;
                                Grove::Crown(G,Tip,.106,.112,Bl*.27,Tone(Bl%2?0xc24476:0xe783a4),4);
                            }
                        }else if(Edge==0 && !Low && Width<3.58 && Rhythm%5==2){
                            // A rooted thyme / esparto tussock and exposed gravel.
                            // The entire clump fits outside even the widest asphalt.
                            const V Root=E-Out*.284-Z*.025;
                            const double Size=.21+.087*FMath::Cos(I*3.21);
                            Grove::Crown(G,Root+Z*Size*.6,Size,Size,I*.417,Tone(I%3?0x78824B:0x90914A),5);
                            for(int32 Blade=-2;Blade<=2;++Blade){
                                const V Stem=Root+X*(Blade*.068);
                                const V Tip=Stem+Z*(.28+Size*.7)+X*(Blade*.104)+Out*(Size*.64);
                                G.Tri(Stem-X*.045,Stem+X*.045,Tip,Tone(Blade%2?0xAB9F58:0x7C8745),-Out);
                            }
                            G.Box(Root+X*.36+Z*.039,Out*.108,X*.156,Z*.082,Tone(0xAD9779));
                            G.Box(Root+X*.57+Z*.021,Out*.071,X*.083,Z*.062,Tone(0xD5BF99));
                        }else if(Edge==0 && !Low && Rhythm%23==0){
                            const V Pst=E-Out*.28;
                            G.Box(Pst+Z*.40,Out*.053,X*.043,Z*.48,Tone(0xede8d4));
                            G.Box(Pst+Z*.70,Out*.056,X*.046,Z*.11,Tone(0x2e383e));
                            G.Box(Pst+Z*.70-X*.05,Out*.036,X*.012,Z*.066,Tone(Side>0?0xf0ac28:0xfcf8df));
                        }
                    }
                    if(Edge==2)
                    {
                        const V P=E-Out*.47,Q=D-Out2*.47;
                        if(I%2==0)
                        {
                            G.Box(P+Z*.29,Out*.06,F*.055,Z*.5,Tone(0x84898b));
                            if(I%10==0)G.Box(P+Z*.8,Out*.068,F*.024,Z*.062,Tone(0xf4b248));
                        }
                        const V Rail=(P+Q)*.5+Z*.61;
                        G.Box(Rail,(Q-P)*.506,Out*.052,Z*.132,Tone(0xa3a9aa));
                        G.Box(Rail+Z*.108,(Q-P)*.506,Out*.062,Z*.027,Tone(0xd3d6d2));
                    }
                    if(Edge==3)
                    {
                        const V P=E-Out*.25,Q=D-Out2*.25;
                        const double H1=1.25+.37*FMath::Sin((I-1)*.072);
                        const double H2=1.25+.37*FMath::Sin(I*.072);
                        const V P1=P+Z*H1,Q1=Q+Z*H2;
                        G.Quad(P-Z*.45,Q-Z*.45,Q1,P1,-Out,Tone(0x887660),Tone(0xb8a487));
                        G.Quad(P1,Q1,Q1+Out2*.4,P1+Out*.4,Z,Tone(0xd5c5a6),Tone(0xcab897));
                        G.Quad(E,D,Q1+Out2*.4,P1+Out*.4,Out,Tone(0x927e64),Tone(0xb59d7a));
                        // Staggered stone courses, mortar joints and mottled capstones.
                        const C Mortar=Tone(0x887258);
                        for(int32 Tier=0;Tier<3;++Tier){
                            const double X0=.25+.12*(Tier%2)+.073*FMath::Sin(I*4.41+Tier);
                            const double X1=.68+.108*(Tier%2)+.073*FMath::Cos(I*2.4+Tier);
                            const double Blocks[]={.0,X0,X1,1.};
                            const V Rise=Z*(Tier*.255);
                            for(int32 Block=0;Block<3;++Block){
                                const double T0=Blocks[Block]+.005,T1=Blocks[Block+1]-.005;
                                const V Base=P-Out*.012,Rim=Q-Out2*.012;
                                const V StoneA=Base+(Rim-Base)*T0+Rise;
                                const V StoneB=Base+(Rim-Base)*T1+Rise;
                                const C Ink=Multiply(Tone(Blanca?0xB39B80:0xB79273),
                                    .92+.125*FMath::Sin(I*4.666+Tier*3.27+Block*1.52));
                                G.Quad(StoneA,StoneB,StoneB+Z*.238,StoneA+Z*.238,-Out,Multiply(Ink,.87),Ink);
                            }
                        }
                        G.Quad(P1-Out*.018-Z*.127,Q1-Out2*.018-Z*.127,Q1-Out2*.018,P1-Out*.018,-Out,
                               Mortar,Tone(0xD4C5A9));
                        for(int32 K=1;K<=3;++K)
                        {
                            double Ht=.255*K-.017;
                            V M=P+Z*Ht-Out*.014,N=Q+Z*Ht-Out2*.014;
                            G.Quad(M,N,N+Z*.019,M+Z*.019,-Out,Tone(0x776853),Tone(0x8d7a60));
                        }
                    }
                }
            }
            A=O;R=U;
        }
        G.Submit(Part,0,Part->GetMaterial(0));
    }
}

bool ADrivPawn::LoadSpain()
{
    using namespace DrivAxarquia;
    const FString ModelFile=AxarquiaId+TEXT(".bin");
    FString Filename=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData")/ModelFile;
    if(!FPaths::FileExists(Filename)) Filename=FPaths::ProjectContentDir()/TEXT("DrivData")/ModelFile;
    const int32 Tiles=FMath::DivideAndRoundUp(Path.Num()-1,TileLength/2);
    if(Tiles<Slots || IFileManager::Get().FileSize(*Filename)>1000000 ||
       !FFileHelper::LoadFileToArray(SpainBytes,*Filename) || !CheckRoad(SpainBytes,Path.Num()-1))return false;
    UMaterialInterface* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    if(!Paint)return false;
    UMaterialInterface* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
    const FString Core=FDrivDetailStream::Base(AxarquiaId+TEXT("-places"));
    const bool Split=!Core.IsEmpty();
    if(!Horizon(Leaves.Get(),Path,Paint,InCalpe()) ||
       !LoadPlaces(AxarquiaId,SpainTownBytes,Tiles,Split,Leaves.Get(),Paint) ||
       !LoadGreen(AxarquiaId,SpainGreenBytes,Tiles,Split,Leaves.Get(),Paint))return false;
    if(Split){
        SceneryStream=MakeShared<FDrivDetailStream>();
        SceneryStream->Open(AxarquiaId,Core,Tiles,true);
    }
    SpainLoaded.Init(INDEX_NONE,Slots);
    for(int32 I=0;I<Slots;++I)
    {
        auto* Tile=NewObject<UProceduralMeshComponent>(this);
        Tile->SetupAttachment(GetRootComponent());
        Tile->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        for(int32 K:{0,3,4})Tile->SetMaterial(K,Paint);
        Tile->SetMaterial(1,Ground?Ground:Paint);
        Tile->RegisterComponent();
        SpainTiles.Add(Tile);
    }
    return true;
}

bool ADrivPawn::BuildSpainTile(int32 TileIndex,UProceduralMeshComponent* Destination)
{
    using namespace DrivAxarquia;
    const int32 Begin=TileIndex*(TileLength/2);
    const int32 End=FMath::Min(Path.Num()-1,Begin+TileLength/2);
    if(InNetwork()){NetworkTile(TileIndex,Destination);return true;}
    if(InFlanders()){BuildFlanders(TileIndex,Destination);return true;}
    Pave(Destination,Path,Begin,End,SpainBytes.GetData());
    RoadDetail(Destination,Path,Begin,End,SpainBytes.GetData(),AxarquiaId);
    if(SceneryStream){
        if(const auto* Detail=SceneryStream->Get(TileIndex)){
            if(Places(SpainTownBytes,TileIndex,Destination,Detail) && Green(SpainGreenBytes,TileIndex,Destination,Detail)){
                SceneryStream->Used(TileIndex,int32(Metres));
                return true;
            }
            // Malformed optional art cannot take down the training session.
            if(!SceneryStream->Signal.IsEmpty())SceneryStream->Events+=TEXT("invalid-detail\n");
        }else SceneryStream->Used(TileIndex,int32(Metres));
    }
    return Places(SpainTownBytes,TileIndex,Destination) && Green(SpainGreenBytes,TileIndex,Destination);
}

bool ADrivPawn::StreamSpain()
{
    using namespace DrivAxarquia;
    const int32 Count=FMath::DivideAndRoundUp(Path.Num()-1,TileLength/2);
    if(Count<(InNetwork()?1:Slots) || !FMath::IsFinite(Metres)) return false;
    const int32 Visible47=FMath::Min(Count,Slots);
    double Station=InNetwork()?Metres:FMath::Fmod(Metres,RouteLength());
    if(Station<0.) Station+=RouteLength();
    const int32 Center=FMath::Min(Count-1,int32(FMath::FloorToInt(Station/TileLength)));
    if(SceneryStream)SceneryStream->Tick(*this,Center);
    else if(Center==SpainCenter) return true;

    // Adjacent windows share five meshes. Mark expired slots first, including
    // when travelling through the start point or jumping between viewpoints.
    const int32 First=InNetwork()?FMath::Clamp(Center-(bReturning?5:2),0,Count-Visible47):(Center+Count-2)%Count;
    for(int32& Id: SpainLoaded)
        if(Id!=INDEX_NONE && (Id-First+Count)%Count>=Slots) Id=INDEX_NONE;
    bool Refreshed=false;
    for(int32 J=0;J<Visible47;++J)
    {
        const int32 Id=(First+J)%Count;
        const bool Detail=SceneryStream && SceneryStream->Get(Id);
        const int32 Key=Id+(Detail?Count:0);
        if(SpainLoaded.Contains(Key))continue;
        int32 Slot=Detail?SpainLoaded.IndexOfByKey(Id):INDEX_NONE;
        if(Slot!=INDEX_NONE){
            if(Refreshed)continue;
            Refreshed=true;
        }else Slot=SpainLoaded.IndexOfByKey(INDEX_NONE);
        if(Slot==INDEX_NONE || !BuildSpainTile(Id,SpainTiles[Slot].Get())) return false;
        SpainLoaded[Slot]=Key;
    }
    SpainCenter=Center;
    return true;
}
