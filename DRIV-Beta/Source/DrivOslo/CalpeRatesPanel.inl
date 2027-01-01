// Under the power gauge. Keep the road, the right-hand map and the workout
// target unobstructed. K pins the panel on either side of the timed climb.
if(ShowRates){
    const auto& Ranks=Bike->Rates;
    const auto& Attempt=Ranks.Clock;
    const bool Shared=Group.Active();
    const auto& Standings=Shared?Ranks.Room:Ranks.Local;
    const float TopRates=Simple?26.f:260.f;
    const float Depth=Standings.Num()?150.f+23.f*Standings.Num():174.f;
    const bool Timed=Attempt.Running || Attempt.Done;
    const bool BeforeGate=Bike->Metres<=Attempt.Start;
    const bool Eligible=!Bike->Session.bTogether && Ranks.SignedSensor && !Attempt.Interrupted && (!Timed || Attempt.Qualified);
    const auto Colour=Attempt.Done && Attempt.Qualified?Green:Gold;
    const auto FormatTime=[](int32 Ms){
        const int32 N=(Ms+5)/10;
        return FString::Printf(TEXT("%02d:%02d.%02d"),N/6000,(N/100)%60,N%100);
    };
    Box(28,TopRates,292,Depth,Ink,15);
    Box(45,TopRates+13,4,16,Colour,2);
    Label(57,TopRates+13,TEXT("COLL DE RATES"),Ice,15,152,false,true);
    Label(215,TopRates+14,FString::Printf(TEXT("%.2f km"),(Attempt.Finish-Attempt.Start)*.001),Gold,13,85,true,true);
    if(Timed){
        Digits(43,TopRates+39,FormatTime(Attempt.Milliseconds()),Colour,30);
        Label(192,TopRates+43,Whole(Attempt.Elapsed>0.?Attempt.Joules/Attempt.Elapsed:0.)+TEXT(" W"),Ice,18,110,true,true);
    }else{
        const double Left=BeforeGate?Attempt.Start-Bike->Metres:Attempt.Finish-Bike->Metres;
        Label(45,TopRates+38,BeforeGate?(English?TEXT("To start"):TEXT("Til start")):
            (English?TEXT("No split"):TEXT("Ingen tid")),Ice,21,136,false,true);
        if(Left>0.)Label(173,TopRates+39,Left>999.?Decimal(Left*.001)+TEXT(" km"):Whole(Left)+TEXT(" m"),Gold,21,131,true,true);
    }
    const float DonePart=FMath::Clamp(float((Bike->Metres-Attempt.Start)/(Attempt.Finish-Attempt.Start)),0.f,1.f);
    Box(45,TopRates+76,257,4,DrivMarine::Stroke,2);
    if(DonePart>0.f)Box(45,TopRates+76,257*DonePart,4,Colour,2);
    FString State;
    if(Attempt.Running)State=Whole(Attempt.Finish-Bike->Metres)+(English?TEXT(" m left"):TEXT(" m igjen"));
    else if(Attempt.Done)State=English?TEXT("Climb time"):TEXT("Klatretid");
    else State=TEXT("Parcent");
    const auto& PB=Bike->Session.Ghost.Personal;
    if(Timed && Eligible && PB.Points.Num()>=2){
        const double Delta=Attempt.Elapsed-PB.Sample(Bike->Metres-Attempt.Start,true);
        State=FString::Printf(TEXT("PB   %+.1f s"),Delta);
    }
    Label(45,TopRates+89,State,Ash,14,119);
    Label(161,TopRates+89,Eligible?(Attempt.Done?(English?TEXT("Completed"):TEXT("Fullført")):
        (English?TEXT("Sensor ride"):TEXT("Rulletur"))):(English?TEXT("Unranked"):TEXT("Uten rangering")),Eligible?Green:Ash,14,144,true,true);
    Box(45,TopRates+112,257,1,DrivMarine::Stroke);
    const TCHAR* Title=Bike->Session.bTogether?(English?TEXT("ASSISTED"):TEXT("ASSISTERT")):Shared?(Group.Connected()?(English?TEXT("PRIVATE ROOM"):TEXT("PRIVAT ROM")):
        (English?TEXT("DISCONNECTED"):TEXT("FRAKOBLET"))):(English?TEXT("ON THIS PC"):TEXT("PÅ DENNE PC-EN"));
    Label(45,TopRates+122,Title,Gold,12,147,false,true);
    Label(189,TopRates+122,Ranks.Pinned?(English?TEXT("K   Unpin"):TEXT("K   Løsne")):
        (English?TEXT("K   Pin"):TEXT("K   Fest")),Ash,12,110,true);
    if(!Standings.Num()){
        const bool Unavailable=Shared?!Group.Connected():Ranks.Unavailable;
        Label(45,TopRates+144,Unavailable?(English?TEXT("Standings unavailable"):TEXT("Resultatlisten er utilgjengelig")):
            (English?TEXT("No recorded times yet"):TEXT("Ingen registrerte tider ennå")),Ash,14,256);
    }
    int32 Place=0,LastMs=0;
    for(int32 RowIndex=0;RowIndex<Standings.Num();++RowIndex){
        const auto& Row=Standings[RowIndex];
        if(Row.Ms!=LastMs)Place=RowIndex+1;
        LastMs=Row.Ms;
        const float Line=TopRates+144+23*RowIndex;
        const auto Tone=Row.Self?Green:Ice;
        const FString RiderName=Row.Self?FString(English?TEXT("You"):TEXT("Du")):
            Shared?Row.Name:FString::Printf(TEXT("%s %02d"),English?TEXT("Rider"):TEXT("Rytter"),Row.Number);
        Label(45,Line,FString::FromInt(Place),Ash,14,23);
#if __has_include("DrivHub.h")
        Paint.RawCaption(68,Line,RiderName,Tone,15,132,false,Row.Self);
#else
        Label(68,Line,RiderName,Tone,15,132,false,Row.Self);
#endif
        Label(202,Line,FormatTime(Row.Ms),Tone,15,100,true,true);
    }
}
