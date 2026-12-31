// The outer dimensions use the existing HUD coordinate system, including ultrawide.
if(!Bike->bShowcase && Bike->Session.IsOpen() && !AudioPopup){
    const auto& R2=U2::Coach();
    const auto& T2=U2Trainer::Get();
    const float LX=W*.5f-319.f,TY=Simple?102.f:26.f;
    const auto Sky2=FLinearColor::FromSRGBColor(FColor(116,220,255)),Accent2=FLinearColor::FromSRGBColor(FColor(117,244,193));
    const bool Test2=!Bike->bSensorOnly && !Bike->bLive && !Bike->bDropped;
    const bool NoControl2=Bike->bSensorOnly && (!Bike->Session.ControlsGrade() || (T2.Erg?!T2.Available:!T2.SimAvailable));
    const bool Guide2=U2::TrainerGuideUntil()>FPlatformTime::Seconds();
    const FString Mode2=Bike->bDropped?(English?TEXT("SIGNAL LOST"):TEXT("SIGNAL BRUTT")):
        NoControl2?(English?TEXT("READ ONLY"):TEXT("KUN MÅLING")):
        T2.Relief?(English?TEXT("RELIEF"):TEXT("AVLASTER")):
        T2.Erg?(Test2?TEXT("TEST · ERG"):TEXT("ERG")):
        (English?FString::Printf(TEXT("Natural %d%%"),T2.Difficulty):FString::Printf(TEXT("Naturlig %d %%"),T2.Difficulty));
    const FString Hint2=Bike->bDropped?FString(English?TEXT("F6   Reconnect trainer"):TEXT("F6   Koble til rulla igjen")):
        NoControl2?FString(English?TEXT("No resistance control    ·    F4  Trainer help"):TEXT("Ingen motstandsstyring    ·    F4  Rullehjelp")):
        Bike->bPausedRide?FString(English?TEXT("Space  Resume     W  Natural / ERG     F4  Trainer help"):TEXT("Mellomrom  Fortsett     W  Naturlig / ERG     F4  Rullehjelp")):
        T2.Bars?T2.Name(U2Trainer::Plus)+TEXT(" / ")+T2.Name(U2Trainer::Minus)+(T2.Erg?TEXT("   Watt"):English?TEXT("   Gears"):TEXT("   Gir"))+TEXT("    W  ")+(T2.Erg?(English?TEXT("Natural"):TEXT("Naturlig")):TEXT("ERG"))+(English?TEXT("    F4  Help"):TEXT("    F4  Hjelp")):
        R2.Active()?FString(English?TEXT("W  Natural / ERG    Pg↑↓  ±1 %    Home  +30 s    End  Next    F4  Help"):TEXT("W  Naturlig / ERG    Pg↑↓  ±1 %    Home  +30 s    End  Neste    F4  Hjelp")):
        T2.Erg?(English?FString::Printf(TEXT("↑↓  ±%d W    W  Natural    F4  Help    F3  Data"),T2.Step):FString::Printf(TEXT("↑↓  ±%d W    W  Naturlig    F4  Hjelp    F3  Data"),T2.Step)):
        FString(English?TEXT("W  ERG    , / .  Slope feel    F4  Help    F3  Data"):TEXT("W  ERG    , / .  Bakkefølelse    F4  Hjelp    F3  Data"));
    const auto State2=Bike->bDropped || NoControl2?Rose:T2.Relief?Gold:T2.Erg?Accent2:Sky2;
    if(!R2.Active() || Simple){
        if(!Simple || T2.Erg || R2.Structured() || Test2 || Guide2 || Bike->bSensorOnly){
            Box(LX,TY,638,40,Ink,13);
            Label(LX+7,TY+11,Mode2,State2,14,121,true,true);
            FString Summary2=Hint2;
            if(R2.DoneAll())Summary2=FString::Printf(TEXT("Økt ferdig    ·    %.0f %% gjennomført     /     Fri sykling"),R2.Percent());
            else if(R2.Active())Summary2=R2.Step().Label()+TEXT("   /   ")+(R2.Goal>0?FString::FromInt(R2.Goal)+TEXT(" W"):FString(TEXT("Fri")))+TEXT("    ·    ")+FString::FromInt(FMath::CeilToInt(R2.Remain))+(R2.Step().Unit && !R2.Arrived?TEXT(" m"):TEXT(" s"));
            else if(T2.Erg && !NoControl2 && !Bike->bDropped)Summary2=FString::FromInt(T2.Target)+TEXT(" W   /   ")+Hint2;
            else if(Test2 && Simple)Summary2=TEXT("TEST   ·   ")+Hint2;
            const bool RideKeys=!Bike->bPausedRide && !R2.Active() && !R2.DoneAll() && !Bike->bDropped && !NoControl2;
            if(RideKeys){
                Label(LX+134,TY+10,Summary2,Ice,15,326,true,true);
                Label(LX+471,TY+10,English?TEXT("Tab  Map"):TEXT("Tab  Kart"),Bike->MapIsVisible()?Accent2:Ice,15,76,true,true);
                Label(LX+551,TY+10,English?TEXT("L  Light"):TEXT("L  Lykt"),Bike->bHeadlamp?Accent2:Ice,15,73,true,true);
            }else Label(LX+134,TY+10,Summary2,Ice,15,492,true,true);
        }
    }else{
        const auto& S2=R2.Step();
        const auto& Steps2=R2.Plan.Steps;
        const bool Timed2=S2.Unit==0 || R2.Arrived;
        const int32 Rem2=FMath::Max(0,FMath::CeilToInt(R2.Remain));
        const FString Clock2=Timed2?FString::Printf(TEXT("%d:%02d"),Rem2/60,Rem2%60):FString::FromInt(Rem2)+TEXT(" m");
        int32 Effort2=0,Count2=0;
        for(int32 J2=0;J2<Steps2.Num();++J2)if(Steps2[J2].Kind==1){++Count2;if(J2<=R2.Index)++Effort2;}
        const auto TargetText2=R2.Goal<0?FString(TEXT("Fri")):S2.Range?FString::Printf(TEXT("%d–%d W"),R2.Watts(S2.Start(R2.FTP)),R2.Watts(S2.End(R2.FTP))):
            FString::FromInt(R2.Goal)+TEXT(" W");
        const auto Part2=S2.Kind==1?FString::Printf(TEXT("Drag %d / %d"),Effort2,Count2):S2.Label();
        Box(LX,TY,638,157,Ink,17);
        Box(LX+14,TY+14,5,20,State2,2);
        Label(LX+27,TY+14,Mode2,State2,14,113,false,true);
        Label(LX+147,TY+12,Part2+FString::Printf(TEXT("    ·    Serie %d"),S2.Series),Ice,18,280,false,true);
        Label(LX+426,TY+13,FString::Printf(TEXT("%d %%   /   %.0f %% ferdig"),R2.Intensity,R2.Percent()),Sky2,16,204,true,true);
        const auto Cell2=[&](float X2,float Span2,const TCHAR* Header2,const FString& Value2,FLinearColor Colour2){
            Label(LX+X2,TY+42,Header2,Ash,13,Span2,true,true);
            Label(LX+X2,TY+60,Value2,Colour2,Span2>125?29:23,Span2,true,true);
        };
        Cell2(10,143,TEXT("IGJEN"),Clock2,Timed2 && Rem2<=5?Gold:Ice);
        Cell2(154,139,TEXT("MÅL"),TargetText2,R2.Goal>0?U2::ZoneColor(R2.Goal):Ice);
        Cell2(294,108,TEXT("SNITT"),R2.Age>0.?FString::FromInt(FMath::RoundToInt(R2.Energy/R2.Age))+TEXT(" W"):FString(TEXT("–")),Ice);
        Cell2(403,110,TEXT("SNITTPULS"),R2.HeartTime>0.?FString::FromInt(FMath::RoundToInt(R2.Beats/R2.HeartTime)):FString(TEXT("–")),Rose);
        Cell2(514,114,S2.Rpm?TEXT("MÅL RPM"):TEXT("RPM"),FString::FromInt(S2.Rpm?S2.Rpm:FMath::RoundToInt(Bike->Rpm)),Ice);
        float X2=LX+16.f;
        for(int32 J2=0;J2<Steps2.Num();++J2){
            const float Width2=float(606.*Steps2[J2].EstimateSec()/FMath::Max(1.,R2.Total));
            const auto Tone2=U2::ZoneColor(Steps2[J2].Target(R2.FTP,.5));
            Box(X2,TY+99,FMath::Max(.5f,Width2-1.f),6,J2<R2.Index?Tone2:Tone2.CopyWithNewOpacity(.32f),1);
            if(J2==R2.Index){
                if(R2.Fraction>.001)Box(X2,TY+99,float(Width2*R2.Fraction),6,Tone2,1);
                Box(X2+float(Width2*R2.Fraction)-1,TY+96,3,12,Ice,1);
            }
            X2+=Width2;
        }
        FString Next2=TEXT("Deretter   /   Fri sykling");
        if(Steps2.IsValidIndex(R2.Index+1)){
            const auto& N2=Steps2[R2.Index+1];
            Next2=TEXT("Neste   /   ")+N2.Label()+TEXT("   ")+N2.Span();
            if(N2.Kind!=5)Next2+=FString::Printf(TEXT("  ·  %d W"),FMath::RoundToInt32(.01*R2.Intensity*N2.Start(R2.FTP)));
        }
        Label(LX+17,TY+111,Next2,Sky2,15,379,false,true);
        FString Info2;
        if(T2.Erg && !Test2)Info2=T2.Applied>0?FString::Printf(TEXT("Rulle   %d W"),T2.Applied):FString(TEXT("Venter på bekreftelse"));
        if((Test2 || !T2.Erg || T2.Applied>0) && S2.Kind==1 && R2.LastWork>=0. && R2.Age>0.)Info2=FString::Printf(TEXT("%+.0f W fra forrige"),R2.Energy/R2.Age-R2.LastWork);
        Label(LX+400,TY+111,Info2,Accent2,15,217,true,true);
        Label(LX+12,TY+134,Hint2,Ash,14,614,true);
    }
    if(Guide2 && !Bike->bDropped && !Bike->Dock.Asking()){
        const float YGuide2=TY+(Simple?52.f:R2.Active()?170.f:99.f);
        Box(LX,YGuide2,638,80,Ink,14);
        const FString Heading2=NoControl2?(English?TEXT("Resistance control unavailable"):TEXT("Motstandsstyring er ikke tilgjengelig")):
            T2.Erg?(English?FString::Printf(TEXT("ERG   ·   Target %d W   ·   ↑ ↓ to adjust"),T2.Target):FString::Printf(TEXT("ERG   ·   Mål %d W   ·   Juster med ↑ ↓"),T2.Target)):
            (English?FString::Printf(TEXT("Natural   ·   Uphill %d%%   ·   Downhill %d%%   ·   , / .   ±5%%"),T2.Difficulty,FMath::RoundToInt32(T2.Difficulty*T2.Downhill*.01)):FString::Printf(TEXT("Naturlig   ·   Oppover %d %%   ·   Nedover %d %%   ·   , / .   ±5 %%"),T2.Difficulty,FMath::RoundToInt32(T2.Difficulty*T2.Downhill*.01)));
        Label(LX+15,YGuide2+13,Heading2,State2,18,608,true,true);
        const FString Meaning2=NoControl2?(English?TEXT("Check trainer control under Bluetooth."):TEXT("Sjekk rullemotstand under Bluetooth.")):
            T2.Erg?(English?TEXT("The trainer holds your target. Press W to follow the road."):TEXT("Rulla holder målwatten. Trykk W for å følge terrenget.")):
            (English?TEXT("100% in gear 12 follows the grade from −2% to +16% where supported. W for ERG."):
                TEXT("100 % følger bakken i gir 12, fra −2 til +16 % hvis rulla støtter det. W for ERG."));
        Label(LX+15,YGuide2+45,Meaning2,Ice,15,608,true,true);
    }
}