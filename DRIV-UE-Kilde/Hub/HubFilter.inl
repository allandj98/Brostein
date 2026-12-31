// Included inside SDrivLobby. Only view state lives here. Filtering, search and
// planning never send a service, ERG or trainer command.
    FString Region,Collection,Area,Query,RideKind,Surface,LastPick;
    bool PavedOnly=false,HasStones=false,Unfinished=false,CompletedOnly=false,Downloaded=false;
    int32 Minutes=0,SavedOffset=0,FilterPage=0,CountryScroll=0;
    TMap<FString,FString> Variants,RecentChoices;
    mutable TMap<FString,double> TimeMemo;
    mutable TMap<FString,FString> SearchMemo;
    mutable int32 MemoWatts=-1,MemoBike=-1;
    mutable double MemoKg=0.;
    mutable bool MemoGravel=false,MemoEn=false;
    double RiderMass()const{
        const double Kg=FCString::Atod(*Txt(Data,TEXT("kg")).Replace(TEXT(","),TEXT(".")));
        return Kg>0.?FMath::Clamp(Kg,35.,200.):90.;
    }
    double SolvePlan(const Obj& Course,double Mass,int Bike,int W,bool Dirt)const;
    double Warmup(const Obj& Course)const;
    double TimeOf(const Obj& Course)const{
        if(!Course)return 0.;
        const int W=PlanningWatts(),Bike=BikeIndex();
        const double Kg=RiderMass();
        if(W!=MemoWatts || Kg!=MemoKg || Bike!=MemoBike || Gravel!=MemoGravel){
            TimeMemo.Reset();MemoWatts=W;MemoKg=Kg;MemoBike=Bike;MemoGravel=Gravel;
        }
        const FString Id=Txt(Course,TEXT("id"));
        if(const double* Res=TimeMemo.Find(Id))return *Res;
        double Sec=SolvePlan(Course,Kg,Bike,W,Gravel && CanChooseSurface(Id));
        if(Sec>0. && CanWarmUpIndoors(Id))Sec+=FrWarmup;
        TimeMemo.Add(Id,Sec);
        return Sec;
    }
    struct FRouteOrder {
        FString Key;
        bool Descending=false;
    };
    FRouteOrder CountryOrder{TEXT("length"),true},RecentOrder,NearOrder{TEXT("near"),false};
    bool ClosestFirst=false;
    const FRouteOrder& DisplayOrder()const{
        if(Collection==TEXT("recent"))return RecentOrder;
        if(Minutes && ClosestFirst)return NearOrder;
        return CountryOrder;
    }
    void RestoreOrder(const FString& Order){
        CountryOrder={TEXT("length"),Order!=TEXT("shortest")};
        if(Order==TEXT("climb") || Order==TEXT("leastClimb"))CountryOrder={TEXT("ascent"),Order==TEXT("climb")};
        if(Order==TEXT("name") || Order==TEXT("nameReverse"))CountryOrder={TEXT("title"),Order==TEXT("nameReverse")};
        if(Order==TEXT("minutes") || Order==TEXT("minutesReverse"))CountryOrder={TEXT("time"),Order==TEXT("minutesReverse")};
        if(Order==TEXT("done") || Order==TEXT("undone"))CountryOrder={TEXT("done"),Order==TEXT("done")};
    }
    FString OrderValue()const{
        const bool Desc=CountryOrder.Descending;
        if(CountryOrder.Key==TEXT("title"))return Desc?TEXT("nameReverse"):TEXT("name");
        if(CountryOrder.Key==TEXT("ascent"))return Desc?TEXT("climb"):TEXT("leastClimb");
        if(CountryOrder.Key==TEXT("done"))return Desc?TEXT("done"):TEXT("undone");
        if(CountryOrder.Key==TEXT("time"))return Desc?TEXT("minutesReverse"):TEXT("minutes");
        return Desc?TEXT("longest"):TEXT("shortest");
    }
    bool ExtraFilters()const{return !RideKind.IsEmpty()||!Surface.IsEmpty()||PavedOnly||HasStones||Unfinished||CompletedOnly||Downloaded;}
    void ClearFilters(){
        Area.Empty();Query.Empty();RideKind.Empty();Surface.Empty();
        PavedOnly=HasStones=Unfinished=CompletedOnly=Downloaded=false;Minutes=0;
        ClosestFirst=false;
        if(Field==TEXT("query"))Field.Empty();
    }
    void ResetRouteOrder(){
        ClearFilters();
        RestoreOrder(FPlatformMisc::GetEnvironmentVariable(TEXT("DRIV_ROUTE_ORDER")));
        RecentOrder={};SavedOffset=0;Variants.Reset();RecentChoices.Reset();LastPick.Empty();Region.Empty();Collection.Empty();
        TimeMemo.Reset();SearchMemo.Reset();FilterPage=CountryScroll=0;
    }
    TArray<FString> Countries()const{
        TArray<FString> Names;
        for(const auto& It:Items(Data,TEXT("routes"))){
            const Obj Course=It->AsObject();
            const FString Key=CountryOf(Course);
            if(!Key.IsEmpty() && Txt(Course,TEXT("id"))!=TEXT("oslo-free") && Family(Course)==Txt(Course,TEXT("id")) && !Yes(Course,TEXT("hidden")))Names.AddUnique(Key);
        }
        // The four initial folders retain their familiar order. Any additional
        // countries from the signed catalogue appear after them, without gaps.
        TArray<FString> Sorted;
        for(const TCHAR* Key:{TEXT("Norge"),TEXT("Belgia"),TEXT("Spania"),TEXT("Frankrike")})
            if(Names.Contains(Key))Sorted.Add(Key);
        for(const auto& Key:Names)Sorted.AddUnique(Key);
        return Sorted;
    }
    // Keep the area popup, quick choices and route list in the same geographic order.
    // Areas not yet in the menu stay accessible when a new catalog is installed.
    static int32 AreaRank(const FString& Key){
        static const TArray<FString> Order={
            TEXT("oslo"),TEXT("hamar"),TEXT("fosen"),TEXT("sirdal"),TEXT("troll"),TEXT("geir"),
            TEXT("flanders"),TEXT("calpe"),TEXT("torrox"),TEXT("paris"),TEXT("roubaix"),
            TEXT("azur"),TEXT("ventoux"),TEXT("oisans"),TEXT("galibier")};
        const int32 Idx=Order.IndexOfByKey(Key);
        return Idx==INDEX_NONE?Order.Num():Idx;
    }
    static FString AreaLabel(const FString& Key){
        if(Key.IsEmpty())return English()?TEXT("All"):TEXT("Alle");
        if(Key==TEXT("oslo"))return TEXT("Oslo");
        if(Key==TEXT("troll"))return TEXT("Trollstigen");
        if(Key==TEXT("geir"))return TEXT("Geiranger");
        if(Key==TEXT("sirdal"))return TEXT("Lysebotn");
        if(Key==TEXT("paris"))return TEXT("Paris");
        if(Key==TEXT("roubaix"))return TEXT("Roubaix");
        if(Key==TEXT("azur"))return TEXT("Nice");
        if(Key==TEXT("ventoux"))return TEXT("Ventoux");
        if(Key==TEXT("oisans"))return TEXT("Oisans");
        if(Key==TEXT("galibier"))return TEXT("Galibier");
        return AreaTitle(Key);
    }
    static TArray<FString> FolderAreas(const TArray<Obj>& Courses){
        TArray<FString> Keys;
        for(const auto& It:Courses){
            const FString Name=AreaOf(It);
            if(!Name.IsEmpty())Keys.AddUnique(Name);
        }
        Keys.Sort([](const FString& A,const FString& B){
            const int32 Left=AreaRank(A),Right=AreaRank(B);
            return Left==Right?A.Compare(B)<0:Left<Right;
        });
        return Keys;
    }
    int VentouxProgress()const{
        TArray<FString> Climbed;
        for(const auto& It:Items(Data,TEXT("routes"))){
            const Obj Item=It->AsObject();
            if(AreaOf(Item)==TEXT("ventoux") && Yes(Item,TEXT("done"))){
                const FString Side=Family(Item);
                if(Side==TEXT("fr-sault") || Side==TEXT("fr-bedoin") || Side==TEXT("fr-malaucene"))Climbed.AddUnique(Side);
            }
        }
        return Climbed.Num();
    }
    bool FitsTime(const Obj& Course)const{
        return !Minutes || (TimeOf(Course)>0. && TimeOf(Course)<=Minutes*60.);
    }
    bool OtherFiltersMatch(const Obj& Course)const{
        if(!TripType(Course,RideKind))return false;
        if(Unfinished && Yes(Course,TEXT("done")))return false;
        if(CompletedOnly && !Yes(Course,TEXT("done")))return false;
        if(Downloaded && !Yes(Course,TEXT("installed")))return false;
        if(PavedOnly || HasStones || !Surface.IsEmpty()){
            const FRouteSurface Road(Course,Gravel && CanChooseSurface(Txt(Course,TEXT("id"))));
            if(!Road.Matches(Surface) || (HasStones && Road.Stone<=0.) ||
               (PavedOnly && (Road.Stone>0. || Road.Loose>0. || Road.Concrete>0. || Road.Paved<=0.)))return false;
        }
        return true;
    }
    // Keep the most recent concrete variant in Recent, independently of the
    // configuration shown on another country's card.
    TArray<Obj> RouteList(bool AreaCounts=false)const{
        TArray<Obj> List;
        const Arr& Courses=Items(Data,TEXT("routes"));
        TArray<FString> Terms;
        if(!AreaCounts && !Query.IsEmpty())MatchText(Query).ParseIntoArrayWS(Terms);
        if(MemoEn!=English()){MemoEn=English();SearchMemo.Reset();}
        for(const auto& It:Courses){
            Obj Course=It->AsObject();
            const FString Key=Txt(Course,TEXT("id"));
            if(Key==TEXT("oslo-free") || Key.IsEmpty() || Family(Course)!=Key || Yes(Course,TEXT("hidden")))continue;
            if(Collection.IsEmpty()){
                if(!Region.IsEmpty() && CountryOf(Course)!=Region)continue;
            }else if(Collection==TEXT("favorites")){
                if(!Favorites.Contains(Key))continue;
            }else if(!Recent.Contains(Key))continue;
            const FString Target=Collection==TEXT("recent")?RecentChoices.FindRef(Key):Variants.FindRef(Key);
            if(!Target.IsEmpty()){
                const Obj Variant=Find(Courses,Target);
                if(Variant && Family(Variant)==Key)Course=Variant;
            }
            if(AreaCounts){List.Add(Course);continue;}
            if(!Area.IsEmpty() && AreaOf(Course)!=Area)continue;
            if(!Terms.IsEmpty()){
                if(!SearchMemo.Contains(Key)){
                    FString FamilyWords=RouteWords(It->AsObject());
                    for(const auto& Ref:Courses){
                        const Obj ChildRoute=Ref->AsObject();
                        if(Family(ChildRoute)==Key && Txt(ChildRoute,TEXT("id"))!=Key)FamilyWords+=TEXT(" ")+RouteWords(ChildRoute);
                    }
                    SearchMemo.Add(Key,MoveTemp(FamilyWords));
                }
                const FString& Words=SearchMemo.FindChecked(Key);
                if(Terms.ContainsByPredicate([&Words](const FString& Term){return !Words.Contains(Term);}))continue;
            }
            if(!FitsTime(Course) || !OtherFiltersMatch(Course)){
                // The list can suggest another configuration. Do not store it
                // or enable Start until the rider explicitly selects that row.
                if(Collection==TEXT("recent"))continue;
                Obj Alternative;
                for(const auto& Other:Courses){
                    const Obj Candidate=Other->AsObject();
                    if(Family(Candidate)!=Key || !FitsTime(Candidate) || !OtherFiltersMatch(Candidate))continue;
                    if(!Alternative || TimeOf(Candidate)>TimeOf(Alternative))Alternative=Candidate;
                }
                if(!Alternative)continue;
                Course=Alternative;
            }
            List.Add(Course);
        }
        if(AreaCounts)return List;
        const auto& Order=DisplayOrder();
        if(Collection==TEXT("recent"))List.StableSort([this](const Obj& A,const Obj& B){
            return Recent.IndexOfByKey(Family(A))<Recent.IndexOfByKey(Family(B));
        });
        if(Collection==TEXT("recent"))return List;
        if(Order.Key==TEXT("title")){
            List.StableSort([&](const Obj& A,const Obj& B){
                const int Result=Txt(A,TEXT("title")).Compare(Txt(B,TEXT("title")),ESearchCase::IgnoreCase);
                return Order.Descending?Result>0:Result<0;
            });
        }else if(!Order.Key.IsEmpty()){
            auto Value=[&](const Obj& O){
                if(Order.Key==TEXT("done"))return double(Yes(O,TEXT("done")));
                if(Order.Key==TEXT("time"))return TimeOf(O);
                if(Order.Key==TEXT("near"))return FMath::Abs(Minutes*60.-TimeOf(O));
                return Num(O,*Order.Key);
            };
            List.StableSort([&](const Obj& A,const Obj& B){
                return Order.Descending?Value(A)>Value(B):Value(A)<Value(B);
            });
        }
        // A stable pass groups each route family without altering the rider's
        // choice of length, altitude, time or name inside an area. Recent stays chronological.
        if(List.Num()>1 && Area.IsEmpty()){
            const auto Nations=Countries();
            const auto Districts=FolderAreas(List);
            TMap<FString,int32> Ranks;
            for(const Obj& It:List){
                const int32 C=Nations.IndexOfByKey(CountryOf(It));
                const int32 A=Districts.IndexOfByKey(AreaOf(It));
                Ranks.Add(Txt(It,TEXT("id")),(C==INDEX_NONE?Nations.Num():C)*(Districts.Num()+1)
                    +(A==INDEX_NONE?Districts.Num():A));
            }
            List.StableSort([&Ranks](const Obj& A,const Obj& B){
                return Ranks.FindRef(Txt(A,TEXT("id")))<Ranks.FindRef(Txt(B,TEXT("id")));
            });
        }
        return List;
    }
    int32 SelectionIndex(const TArray<Obj>& List)const{
        return List.IndexOfByPredicate([this](const Obj& O){return Txt(O,TEXT("id"))==Route;});
    }
    void RevealRoute(bool Reset=false){
        const auto List=RouteList();
        const int32 Limit=RoutesPerPage(),Selected=SelectionIndex(List);
        if(Reset || Selected<0)Offset=0;
        if(Selected>=0 && (Selected<Offset || Selected>=Offset+Limit)){
            Offset=Selected;
            // Opening a route directly should show its neighbours in the same area.
            if(Reset && Collection!=TEXT("recent")){
                const FString Key=AreaOf(List[Selected]);
                while(Offset>0 && Selected-Offset+1<Limit && AreaOf(List[Offset-1])==Key)--Offset;
            }
        }
        Offset=FMath::Clamp(Offset,0,FMath::Max(0,List.Num()-Limit));
    }
    void StepRoute(int32 Delta){
        const auto List=RouteList();
        if(List.IsEmpty())return;
        const int32 Index=SelectionIndex(List);
        const int32 N=Index<0?(Delta>RoutesPerPage()?List.Num()-1:0):FMath::Clamp(Index+Delta,0,List.Num()-1);
        SelectCourse(Txt(List[N],TEXT("id")));
        if(N<Offset)Offset=N;
        if(N>=Offset+RoutesPerPage())Offset=N-RoutesPerPage()+1;
        RevealRoute();
    }
    bool FilterAction(const FString& K,const FString& V);
    void PaintFilters(FInk& D)const;
    void PaintSelector(FInk& D,const TArray<Obj>& List)const;

