if(Bike->InNetwork() && Bike->PanelMode!=2 && !Bike->bShowcase){
    const auto& N=*Bike->Network;
    const double S=Bike->Metres, Left47=End-S;
    const bool En47=DrivHub::English();
    const auto& Road47=N.At(S);
    FString Name47=Road47.Street, Detail47;
    if(Road47.Rock){
        Name47=FString::Printf(TEXT("%s  ·  %d/5"),*Road47.Street,Road47.Rock);
        Detail47=(En47?TEXT("Cobbles   "):TEXT("Brostein   "))+Whole(FMath::Max(0.,Road47.B-S))+TEXT(" m");
    }else if(Down)Detail47=En47?TEXT("Descending to the start"):TEXT("Ned til segmentstart");
    else{
        int Bend=0;
        for(double Turn:N.Turns){
            ++Bend;
            if(Turn<S-12.)continue;
            if(Turn-S<=390.) Detail47=FString::Printf(TEXT("%s %d   \u00b7   %.0f m"),En47?TEXT("Turn"):TEXT("Sving"),1+(Bend-1)%11,FMath::Max(0.,Turn-S));
            break;
        }
    }
    const FNetwork47::Split* Active47=nullptr;
    for(auto& T:N.Times)if(!Down && T.A<=S && S<T.B && T.Began>=0. && (!Active47 || T.B-T.A<Active47->B-Active47->A))Active47=&T;
    if(Active47){
        const auto& T=*Active47;
        if(!Road47.Rock)Name47=T.Name;
        if(Detail47.IsEmpty()) Detail47=SplitTime(Bike->Seconds-T.Began)+TEXT("    ·    ")+Whole(T.B-S)+TEXT(" m");
        if(T.PB>0. && !Road47.Rock)Detail47+=TEXT("    PB  ")+SplitTime(T.PB);
    }
    if(N.City && Left47<=1000.){
        Name47=En47?TEXT("Last lap"):TEXT("Siste runde");
        Detail47=Whole(FMath::Max(0.,Left47))+TEXT(" m   ·   ")+(Left47<300.?(En47?TEXT("Final sprint"):TEXT("Spurt til mål")):TEXT("Akershus"));
    }
    if(!N.Story.IsEmpty() && Bike->Seconds-N.LastStory<5.5 && Left47>5.) Name47=N.Story;
    if(Left47<.15 && !Down){
        Name47=N.Ferry?TEXT("Linge   →   Eidsdal"):(En47?TEXT("Finish   ·   "):TEXT("Mål   ·   "))+SplitTime(Bike->Seconds);
        Detail47=N.Ferry?(En47?TEXT("Enter    Skip ferry"):TEXT("Enter    Hopp over ferge")):
            N.Classic()?(En47?TEXT("E   Repeat     F   Valldal"):TEXT("E   Ta ett drag til     F   Valldal")):
            N.Id==TEXT("troll-grand")?(En47?TEXT("F   Ferry to Eidsdal"):TEXT("F   Ferge til Eidsdal")):
            (En47?TEXT("Esc   Finish ride"):TEXT("Esc   Avslutt tur"));
    }
    if(Detail47.IsEmpty()) Detail47=Whole(FMath::Max(0.,Road47.B-S))+TEXT(" m");
    if(N.French){
        FString Lower48;
        double StoneTime48=0.;
        int Lap48=0,Laps48=0,Mont48=0;
        const FNetwork47::Split* Next48=nullptr;
        for(const auto& Part:N.Times){
            if(Part.Key.StartsWith(TEXT("pave-"))){
                StoneTime48+=Part.Result>0.?Part.Result:Part.Began>=0. && S<Part.B?Bike->Seconds-Part.Began:0.;
                if(!Next48 && Part.A>S && Part.A-S<400.)Next48=&Part;
            }
            if(Part.Key.StartsWith(TEXT("lap-"))){Laps48++;if(Part.A<=S)Lap48++;}
            if(Part.Key==TEXT("climb-montmartre") && S<Part.B)Mont48++;
        }
        if(Laps48){
            Lower48=FString::Printf(TEXT("%s %d/%d"),En47?TEXT("Lap"):TEXT("Runde"),Lap48,Laps48);
            if(Mont48>0)Lower48+=FString::Printf(TEXT("   ·   Montmartre × %d"),Mont48);
            if(Lap48==Laps48 && Left47<1001. && Left47>0.)Lower48=FString::Printf(TEXT("%s   %.0f m"),En47?TEXT("Final sprint"):TEXT("Sluttspurt"),Left47);
        }
        if(N.Map==TEXT("roubaix48")){
            Lower48=(En47?TEXT("Total pavé  "):TEXT("Brostein totalt  "))+SplitTime(StoneTime48);
            if(Next48 && !Road47.Rock){
                Name47=Next48->Name;
                Detail47=FString::Printf(TEXT("Pavé %s   ·   %.0f m   ·   %d/5"),*Next48->Key.Mid(5),Next48->A-S,N.At(Next48->A+3.).Rock);
            }
            if(Road47.Zone==TEXT("track")){
                Name47=TEXT("André-Pétrieux");
                Detail47=FString::Printf(TEXT("%s   %.0f m"),Left47>500.?(En47?TEXT("Bell in"):TEXT("Bjelle om")):(En47?TEXT("Last lap"):TEXT("Siste runde")),Left47>500.?Left47-500.:Left47);
            }
        }
        if(Active47 && !Down){
            const auto& T=*Active47;
            const double Elapsed=Bike->Seconds-T.Began;
            if(T.Key.StartsWith(TEXT("pave-"))){
                Name47=FString::Printf(TEXT("%s · %s"),*T.Key.Mid(5),*T.Name);
                Detail47=FString::Printf(TEXT("%d/5  ·  %.0f m   %s"),Road47.Rock,T.B-S,*SplitTime(Elapsed));
            }else if(T.Key.StartsWith(TEXT("climb-"))){
                Detail47=FString::Printf(TEXT("%s   %.2f km   +%.0f m"),*SplitTime(Elapsed),(T.B-S)*.001,FMath::Max(0.,Bike->ElevationAt(T.B)-Bike->ElevationAt(S)));
                if(T.PB>0.)Lower48=FString::Printf(TEXT("PB  %s   ·   %s %+.1f s"),*SplitTime(T.PB),En47?TEXT("pace"):TEXT("anslag"),Elapsed-T.PB*(S-T.A)/(T.B-T.A));
                if(T.Key==TEXT("climb-montmartre")){
                    for(const auto& Prev:N.Times)if(Prev.Key==T.Key && Prev.B<=T.A+.1 && Prev.Result>0.)
                        Lower48=FString::Printf(TEXT("%s %s   ·   PB %s"),En47?TEXT("Last"):TEXT("Forrige"),*SplitTime(Prev.Result),*SplitTime(T.PB));
                }
            }
        }
        if(!Down && Left47>1.){
            for(const auto& Mark:N.Places)if(Mark.Kind==TEXT("hairpin") && Mark.S>S-8. && Mark.S<S+160.){
                Name47=FString::Printf(TEXT("%s   ·   %.0f m   ·   %.0f %s"),*Mark.Name,FMath::Max(0.,Mark.S-S),Bike->ElevationAt(Mark.S),En47?TEXT("m asl"):TEXT("moh."));
                break;
            }
            if(!N.Story.IsEmpty() && Bike->Seconds-N.LastStory<4.5)Name47=N.Story;
        }
        if(N.Warmup>0.){
            Name47=En47?TEXT("Stationary warm-up"):TEXT("Stasjonær oppvarming");
            Detail47=FString::Printf(TEXT("%d:%02d   ·   %d W"),int(N.Warmup)/60,int(N.Warmup)%60,int(N.WarmW));
            Lower48=En47?TEXT("Distance starts on the road"):TEXT("Distanse starter på veien");
        }
        if(!Down && Left47<.15 && Bike->Session.bReturnValid){
            Detail47=N.CanRepeat()?(En47?TEXT("E   Repeat climb"):TEXT("E   Ta ett drag til")):TEXT("Esc   Meny");
            if(!N.Extension().IsEmpty())Lower48=En47?TEXT("F   Continue riding"):TEXT("F   Fortsett å sykle");
        }
        Box(28,259,305,Lower48.IsEmpty()?64:86,Ink,13);
        if(!Lower48.IsEmpty())Label(44,313,Lower48,Gold,14,275,false,true);
    }else Box(28,259,305,64,Ink,13);
    Label(44,267,Name47,Gold,15,275,false,true);
    Label(44,290,Detail47,Ice,16,275,false,true);
}
