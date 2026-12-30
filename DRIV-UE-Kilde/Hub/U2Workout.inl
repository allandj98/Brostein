// Included inside SDrivLobby. The edit buffer never changes the active ride or a preset.
    TArray<U2::FPlan> WLibrary;
    U2::FPlan WDraft;
    FString WorkoutPrompt;
    int WGroup=15,WMinutes=0,WIntensity=0,WReps=0,WLoad=0,WFocus=0,WFirst=0,WLine=0,WTop=0;
    bool WOnlyStars=false,WEdit=false,WConfirm=false;
    void PaintWorkouts(FInk& D)const;
    void PaintBuilder(FInk& D)const;
    void PaintWChart(FInk& D,const U2::FPlan& P,float X,float Y,float W,float H,int Focus=-1)const;
    void WRebuild(){
        WLibrary=U2::Catalog();
        WLibrary.Append(U2::Book().Mine);
    }
    void WResetFilters(){
        WGroup=15;WMinutes=WIntensity=WReps=WLoad=WFirst=WFocus=0;WOnlyStars=false;
    }
    void ResetWorkouts(const FString& Folder){
        U2::Book().Open(Folder);WRebuild();WResetFilters();
        WEdit=WConfirm=false;WDraft=U2::FPlan();WLine=WTop=0;
    }
    static int WTiers(double Value,double A,double B,double C){
        return Value<=A?1:Value<=B?2:Value<=C?3:4;
    }
    TArray<int> WList()const{
        TArray<int> Result;
        const auto& Book=U2::Book();
        for(int J=0;J<WLibrary.Num();++J){
            const auto& P=WLibrary[J];
            if(WGroup<12 && WGroup!=P.Category)continue;
            if(WGroup==12 && !P.Id.StartsWith(TEXT("local-")))continue;
            if((WOnlyStars || WGroup==13) && !Book.Stars.Contains(P.Id))continue;
            if(WGroup==14 && !Book.History.Contains(P.Id))continue;
            if(WMinutes || WReps || WLoad || WIntensity){
                const U2::FEstimate E(P,U2::Ftp());
                if(WMinutes && WTiers(E.Seconds,1800,3600,5400)!=WMinutes)continue;
                if(WIntensity && WTiers(E.Intensity,.65,.8,.95)!=WIntensity)continue;
                if(WReps && WTiers(E.Reps,1,5,10)!=WReps)continue;
                if(WLoad && WTiers(E.Tss,40,70,100)!=WLoad)continue;
            }
            Result.Add(J);
        }
        if(WGroup==14)Result.StableSort([this,&Book](int A,int B){
            return Book.History.IndexOfByKey(WLibrary[A].Id)<Book.History.IndexOfByKey(WLibrary[B].Id);
        });
        return Result;
    }
    static void WView(int Index,int Count,int Limit,int& First){
        First=FMath::Clamp(First,FMath::Max(0,Index-Limit+1),FMath::Max(0,FMath::Min(Index,Count-Limit)));
    }
    void ScrollWorkouts(int N){
        if(WEdit){
            WLine=FMath::Clamp(WLine+N,0,FMath::Max(0,WDraft.Steps.Num()-1));
            WView(WLine,WDraft.Steps.Num(),7,WTop);WConfirm=false;
        }else{
            const int Count=WList().Num();
            WFocus=FMath::Clamp(WFocus+N,0,FMath::Max(0,Count-1));
            WView(WFocus,Count,7,WFirst);
        }
    }
    void DropWorkout(const FString& From,const FString& To){
        if(!WEdit || !From.StartsWith(TEXT("wpstep:")) || !To.StartsWith(TEXT("wpstep:")))return;
        const int A=FCString::Atoi(*From.Mid(7)), B=FCString::Atoi(*To.Mid(7));
        auto& Rows=WDraft.Steps;
        if(!Rows.IsValidIndex(A) || !Rows.IsValidIndex(B) || A==B)return;
        auto Copy=Rows[A];
        Rows.RemoveAt(A);Rows.Insert(Copy,B);
        WLine=B;ScrollWorkouts(0);
    }
    void WSave(bool AsCopy){
        auto& Book=U2::Book();
        auto Plan=WDraft;
        if(AsCopy || !Plan.Id.StartsWith(TEXT("local-"))){
            Plan.Id=TEXT("local-")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
            if(AsCopy)Plan.Name=Plan.Name.Left(56)+TEXT(" · kopi");
        }
        if(!Plan.Valid()){Note(TEXT("Sjekk navn, mål og varighet før du lagrer."),true);return;}
        const int N=Book.Mine.IndexOfByPredicate([&](const U2::FPlan& P){return Plan.Id==P.Id;});
        if(N<0 && Book.Mine.Num()>=256){Note(TEXT("Biblioteket har plass til 256 egne økter."),true);return;}
        const auto Before=Book.Mine;
        if(N<0)Book.Mine.Add(Plan);else Book.Mine[N]=Plan;
        if(!Book.Save()){
            Book.Mine=Before;
            Note(TEXT("Kunne ikke lagre økta. Den gamle filen er bevart."),true);return;
        }
        if(Plan.Id==U2::Selected().Id)U2::Selected()=Plan;
        WResetFilters();WRebuild();WEdit=false;WGroup=12;
        WFocus=N<0?Book.Mine.Num()-1:N;ScrollWorkouts(0);
        Note(Book.Path.IsEmpty()?TEXT("Gjesteøkt lagret fram til utlogging."):TEXT("Lagret i Egne økter."));
    }
    void WField(const TCHAR* Key,const TCHAR* Prompt,const FString& Value){
        Field=TEXT("wp-")+FString(Key);WorkoutPrompt=Prompt;
        Entry=Value;ResetText=true;Modal=TEXT("edit");
    }
    bool WAccept(){
        if(!WEdit || !WDraft.Steps.IsValidIndex(WLine))return false;
        auto& S=WDraft.Steps[WLine];
        const int V=FCString::Atoi(*Entry);
        if(Field==TEXT("wp-name")){
            if(Entry.TrimStartAndEnd().IsEmpty()){Note(TEXT("Skriv inn et navn."),true);return true;}
            WDraft.Name=Entry.TrimStartAndEnd();
        }else if(Field==TEXT("wp-description"))WDraft.Description=Entry.TrimStartAndEnd();
        else{
            auto Candidate=S;
            if(Field==TEXT("wp-length"))Candidate.Length=V;
            if(Field==TEXT("wp-a"))Candidate.A=V;
            if(Field==TEXT("wp-b"))Candidate.B=V;
            if(Field==TEXT("wp-rpm"))Candidate.Rpm=V;
            if(Field==TEXT("wp-series"))Candidate.Series=V;
            if(Field==TEXT("wp-flat"))Candidate.B=Candidate.A=V;
            if(Entry.IsEmpty() || !Candidate.Valid()){
                Note(TEXT("Ugyldig verdi. Sjekk grensene og at nedre wattmål er lavest."),true);return true;
            }
            S=Candidate;
        }
        Modal.Empty();Field.Empty();Entry.Empty();ToastUntil=0.;return true;
    }
    void WDuplicate(bool Whole){
        auto& Rows=WDraft.Steps;
        int Begin=WLine,End=WLine+1;
        const int Series=Rows[WLine].Series;
        auto Belongs=[&](int N){
            return Rows.IsValidIndex(N) && Rows[N].Series==Series && (Rows[N].Kind==1 || Rows[N].Kind==2 || Rows[N].Kind==5);
        };
        if(Whole){
            if(!Belongs(WLine)){Note(TEXT("Velg et drag eller en pause i serien."),true);return;}
            while(Belongs(Begin-1))--Begin;
            while(Belongs(End))++End;
        }
        if(Rows.Num()+End-Begin+int(Whole)>U2::PlanLimit){
            Note(TEXT("Maks 256 trinn per økt."),true);return;
        }
        if(Whole){
            for(int J=Begin;J<Rows.Num();++J)if(Rows[J].Series>=99){
                Note(TEXT("Maks 99 serier."),true);return;
            }
            for(int J=End;J<Rows.Num();++J)if(Rows[J].Series>=Series)++Rows[J].Series;
        }
        TArray<U2::FStep> Copies;
        if(Whole)Copies.Add(U2::MakeStep(3,300,50,0,Series));
        for(int J=Begin;J<End;++J){
            auto Item=Rows[J];if(Whole)++Item.Series;Copies.Add(Item);
        }
        Rows.Insert(Copies,End);WLine=End+int(Whole);ScrollWorkouts(0);
    }
    void WEditAction(const FString& V){
        if(!WDraft.Steps.IsValidIndex(WLine))return;
        auto& S=WDraft.Steps[WLine];
        if(V==TEXT("save")){WSave(false);return;}
        if(V==TEXT("copy")){WSave(true);return;}
        if(V==TEXT("name"))WField(TEXT("name"),TEXT("Navn på økta"),WDraft.Name);
        else if(V==TEXT("description"))WField(TEXT("description"),TEXT("Beskrivelse og formål"),WDraft.Description);
        else if(V==TEXT("series"))WField(TEXT("series"),TEXT("Serie fra 1 til 99"),I(S.Series));
        else if(V==TEXT("rpm"))WField(TEXT("rpm"),TEXT("Kadens 0–220 · 0 slår av målet"),I(S.Rpm));
        else if(V==TEXT("length") && S.Unit<2)WField(TEXT("length"),S.Unit?TEXT("Meter fra 1 til 500 000"):TEXT("Sekunder fra 1 til 86 400"),I(S.Length));
        else if(V==TEXT("flat") || V==TEXT("a") || V==TEXT("b")){
            WField(*V,S.Pct?TEXT("Prosent av FTP fra 1 til 400"):TEXT("Watt fra 1 til 2 000"),I(V==TEXT("b")?S.B:S.A));
        }else if(V==TEXT("kind")){
            S.Kind=(S.Kind+1)%6;S.Erg=S.Kind!=5;
        }else if(V==TEXT("unit")){
            S.Unit=(S.Unit+1)%6;
            S.Length=S.Unit==0?300:S.Unit==1?1000:S.EstimateSec();
        }else if(V==TEXT("pct")){
            const double K=S.Pct?U2::Ftp()*.01:100./FMath::Max(1,U2::Ftp());
            const int A=FMath::Max(1,FMath::RoundToInt(S.A*K)),B=FMath::Max(1,FMath::RoundToInt(S.B*K));
            if(FMath::Max(A,B)>(S.Pct?2000:400)){Note(TEXT("Målet blir for høyt etter omregning."),true);return;}
            S.Pct=!S.Pct;S.A=A;S.B=B;
        }else if(V==TEXT("range")){
            S.Range=!S.Range;if(S.Range && S.A>S.B)Swap(S.A,S.B);
        }else if(V==TEXT("erg") && S.Kind!=5)S.Erg=!S.Erg;
        else if(V==TEXT("dup"))WDuplicate(false);
        else if(V==TEXT("repeat"))WDuplicate(true);
        else if(V==TEXT("remove") && WDraft.Steps.Num()>1){
            WDraft.Steps.RemoveAt(WLine);ScrollWorkouts(0);
        }else if(V.StartsWith(TEXT("add"))){
            if(WDraft.Steps.Num()>=U2::PlanLimit){Note(TEXT("Maks 256 trinn per økt."),true);return;}
            const int Kind=FMath::Clamp(FCString::Atoi(*V.Mid(3)),0,5);
            auto AddedStep=U2::MakeStep(Kind,Kind==2?180:Kind==4?600:300,Kind==1?100:Kind==4?65:50,
                Kind==0?75:Kind==4?40:0,FMath::Min(99,S.Series+int(S.Kind==3)));
            WDraft.Steps.Insert(AddedStep,WLine+1);++WLine;ScrollWorkouts(0);
        }
    }
    bool ActWorkout(const FString& K,const FString& V){
        if(K==TEXT("training") && Yes(Data,TEXT("login")) && Modal.IsEmpty()){
            Go(Page::Training);ScrollWorkouts(0);
            if(U2::Book().ReadOnly)Note(TEXT("Egen øktfil kan ikke leses. Originalfilen er skrivebeskyttet."),true);
            return true;
        }
        if(Current!=Page::Training)return false;
        if(K==TEXT("accept") && Field.StartsWith(TEXT("wp-")))return WAccept();
        if(!Modal.IsEmpty())return false;
        if(K==TEXT("wpstep") && WEdit){
            WLine=FCString::Atoi(*V);ScrollWorkouts(0);return true;
        }
        if(WEdit && (K==TEXT("back") || (K==TEXT("wp") && V==TEXT("cancel")))){
            if(!WConfirm){WConfirm=true;Note(TEXT("Trykk en gang til for å forkaste endringene."));}
            else {WEdit=WConfirm=false;ToastUntil=0.;}
            return true;
        }
        WConfirm=false;
        if(K!=TEXT("wp"))return false;
        if(V==TEXT("next") || V==TEXT("prev")){ScrollWorkouts(V==TEXT("next")?7:-7);return true;}
        if(WEdit){WEditAction(V);return true;}
        if(V.StartsWith(TEXT("group"))){WGroup=FMath::Clamp(FCString::Atoi(*V.Mid(5)),0,15);WFocus=WFirst=0;return true;}
        if(V==TEXT("reset")){WResetFilters();return true;}
        if(V==TEXT("mins") || V==TEXT("if") || V==TEXT("reps") || V==TEXT("load") || V==TEXT("stars")){
            if(V==TEXT("mins"))WMinutes=(WMinutes+1)%5;
            if(V==TEXT("if"))WIntensity=(WIntensity+1)%5;
            if(V==TEXT("reps"))WReps=(WReps+1)%5;
            if(V==TEXT("load"))WLoad=(WLoad+1)%5;
            if(V==TEXT("stars"))WOnlyStars=!WOnlyStars;
            WFocus=WFirst=0;return true;
        }
        if(V==TEXT("free")){U2::Selected()=U2::FPlan();Go(Page::Routes);Note(TEXT("Fri sykling uten øktplan."));return true;}
        if(V==TEXT("new")){
            WDraft=U2::FPlan();WDraft.Category=12;WDraft.Name=TEXT("Ny økt");
            WDraft.Steps.Add(U2::MakeStep(0,600,45,70));WLine=WTop=0;WEdit=true;return true;
        }
        const auto List=WList();
        if(!List.IsValidIndex(WFocus))return true;
        const auto& P=WLibrary[List[WFocus]];
        if(V==TEXT("edit") || V==TEXT("clone")){
            WDraft=P;
            if(!P.Id.StartsWith(TEXT("local-")) || V==TEXT("clone")){
                WDraft.Id.Empty();
                WDraft.Name=P.Name.Left(56)+TEXT(" · kopi");
            }
            WEdit=true;WLine=WTop=0;
        }else if(V==TEXT("use")){
            U2::Selected()=P;
            Go(Page::Routes);Note(TEXT("Valgt økt   ·   ")+P.Name+TEXT("   /   Velg rute og start."));
        }else if(V==TEXT("star")){
            auto& Book=U2::Book();
            const auto Before=Book.Stars;
            if(!Book.Stars.Remove(P.Id))Book.Stars.Add(P.Id);
            if(!Book.Save()){Book.Stars=Before;Note(TEXT("Kunne ikke lagre favoritten."),true);}
            ScrollWorkouts(0);
        }else{
            const int Found=List.IndexOfByPredicate([&](int Index){return WLibrary[Index].Id==V;});
            if(Found>=0){WFocus=Found;ScrollWorkouts(0);}
        }
        return true;
    }
