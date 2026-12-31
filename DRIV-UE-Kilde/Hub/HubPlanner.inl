int SDrivLobby::PlanningWatts()const{
    if(PlanW>=0)return PlanW;
    if(Txt(Data,TEXT("mode"))==TEXT("manual"))return int(Num(Data,TEXT("watts"),250.));
    return 250;
}

// Estimate one pass at steady power. Each profile segment is solved with the
// selected bike's resistance, rolling coefficients, weight and drivetrain loss.
// Wind, traffic, drafting, turns and acceleration are intentionally excluded.
FString SDrivLobby::Estimate(const Obj& O)const{
    const auto& Profile=Items(O,TEXT("profile"));
    const double Length=Num(O,TEXT("length"));
    const int W=PlanningWatts();
    if(Length<=0. || Profile.Num()<2 || W<=0 || Yes(O,TEXT("free")))return TEXT("—");
    const auto Bike=FDrivBikePhysics::For(BikeIndex());
    const double Mass=Bike.Kg+FMath::Clamp(FCString::Atod(*Txt(Data,TEXT("kg"))),35.,200.);
    const double Dx=Length/(Profile.Num()-1);
    double Sec=0.;
    for(int32 j=1;j<Profile.Num();++j){
        const double Grade=(Profile[j]->AsNumber()-Profile[j-1]->AsNumber())/Dx;
        const bool Loose=Route==TEXT("kopparen")?Kopparen::IsGravel(Dx*(j-.5)):(Gravel && CanChooseSurface(Route));
        double Low=0.,High=24.;
        for(int32 n=0;n<18;++n){
            const double V=.5*(Low+High);
            if(Bike.Resistance(Mass,Grade,V,Loose)*V<.972*W)Low=V;else High=V;
        }
        Sec+=Dx/(.5*(Low+High));
    }
    // Calibrate the preview profile to a full 2 m pass at 220 W/90 kg,
    // including curve braking and inertial losses. Preserve the selected power,
    // mass and bicycle response above for all other planning inputs.
    const FString PlanId=Txt(O,TEXT("id"));
    if(PlanId==TEXT("calpecosta"))Sec*=63.8/59.572;
    if(PlanId==TEXT("calpevall"))Sec*=119.0167/109.623;
    if(PlanId==TEXT("calperates"))Sec*=182.9333/163.316;
    if(Sec<60.)return I(FMath::RoundToInt32(Sec))+TEXT(" s");
    const int Min=FMath::RoundToInt32(Sec/60.);
    return (Min>=60?I(Min/60)+(English()?TEXT(" h "):TEXT(" t ")):FString())+I(Min%60)+TEXT(" min");
}

static void DrawFavorite(FInk& D,float X,float Y,float Radius,Col Tint,bool Filled){
    TArray<FVector2f> Shape;
    for(int n=0;n<=10;n++){
        const float A=UE_PI*.2f*n;
        const float R=Radius*(n%2?.47f:1.f);
        Shape.Emplace(X+R*FMath::Sin(A),Y-R*FMath::Cos(A));
    }
    if(Filled){
        D.Box(X-Radius*.52f,Y-Radius*.52f,Radius*1.04f,Radius*1.04f,Tint,Radius);
        for(int i=0;i<10;i+=2)D.Seg(X,Y,Shape[i].X,Shape[i].Y,Tint,Radius*.32f);
    }
    D.Path(MoveTemp(Shape),Tint,1.7f);
}

void SDrivLobby::PaintMap(FInk& D,const Obj& O,float X,float Y,float W,float H,bool Large)const{
    const bool Track=Txt(O,TEXT("id"))==TEXT("ghettodromen");
    const bool Hover=!Large && D.Hit(X,Y,W,H,TEXT("map"));
    const float Padding=Large?44.f:18.f;
    D.Box(X,Y,W,H,Hover?Blue:Line,9);
    D.Box(X+1,Y+1,W-2,H-2,Ink,8);
    TArray<FVector2f> Points;
    if(Track){
        for(int i=0;i<=100;++i){
            const FVector P=Velodrome::At(2.5*i);
            Points.Emplace(float(P.X*.01),float(P.Y*.01));
        }
    }else{
        for(const Val& V:Items(O,TEXT("routeMap"))){
            if(!V || V->Type!=EJson::Array)continue;
            const Arr& Pair=V->AsArray();
            if(Pair.Num()==2)Points.Emplace(float(Pair[0]->AsNumber()),float(-Pair[1]->AsNumber()));
        }
    }
    if(Points.Num()<2){
        D.RawLabel(X+W*.5f,Y+H*.5f,English()?TEXT("Map unavailable"):TEXT("Kart mangler"),15,Muted,1,W-16,1);return;
    }
    float MinX=Points[0].X,MinY=Points[0].Y,MaxX=MinX,MaxY=MinY;
    for(const auto& P:Points){
        MinX=FMath::Min(P.X,MinX);MinY=FMath::Min(P.Y,MinY);
        MaxX=FMath::Max(P.X,MaxX);MaxY=FMath::Max(P.Y,MaxY);
    }
    const float Scale=FMath::Min((W-2*Padding)/FMath::Max(1.f,MaxX-MinX),(H-2*Padding)/FMath::Max(1.f,MaxY-MinY));
    const FVector2f Mid((MaxX+MinX)*.5f,(MaxY+MinY)*.5f);
    const FVector2f Centre(X+W*.5f,Y+H*.5f);
    for(auto& P:Points)P=Centre+(P-Mid)*Scale;
    // Choose a physical grid interval, from 10 m to 10 km.
    float Metres=10.f;
    for(const float GridStep:{10.f,25.f,50.f,100.f,250.f,500.f,1000.f,2000.f,5000.f,10000.f}){
        Metres=GridStep;if(GridStep*Scale>=(Large?72.f:34.f))break;
    }
    const float Cell=Metres*Scale;
    for(float U=Centre.X-FMath::FloorToFloat(W*.5f/Cell)*Cell;U<X+W-4;U+=Cell)
        if(U>X+4)D.Seg(U,Y+4,U,Y+H-4,Op(Line,.33f));
    for(float V=Centre.Y-FMath::FloorToFloat(H*.5f/Cell)*Cell;V<Y+H-4;V+=Cell)
        if(V>Y+4)D.Seg(X+4,V,X+W-4,V,Op(Line,.33f));
    const FString MapRoute=Txt(O,TEXT("id"));
    const Col RouteTone=BelgianLoop(MapRoute)?LoopColour(MapRoute):Blue;
    D.Path(Points,Op(RouteTone,.16f),Large?14.f:8.f);
    D.Path(Points,RouteTone,Large?4.5f:2.7f);
    // Arrowheads indicate direction on out-and-back and loop routes.
    for(int n=1;n<4;++n){
        const int j=(Points.Num()-1)*n/4;
        const FVector2f P=Points[j];
        const FVector2f Along=(Points[FMath::Min(j+2,Points.Num()-1)]-P).GetSafeNormal();
        const FVector2f Right(-Along.Y,Along.X);
        const float Radius=Large?8.f:4.f;
        D.Path({P-Along*Radius-Right*Radius,P+Along*Radius,P-Along*Radius+Right*Radius},Paper,Large?2.8f:1.8f);
    }
    auto PinPoint=[&](FVector2f P,Col Tone,float R){
        D.Box(P.X-R-2,P.Y-R-2,R*2+4,R*2+4,Ink,R+2);
        D.Box(P.X-R,P.Y-R,R*2,R*2,Tone,R);
    };
    PinPoint(Points[0],Mint,Large?9.f:5.f);
    if((Points.Last()-Points[0]).Size()>12.f)PinPoint(Points.Last(),Gold,Large?9.f:5.f);
    const float Left=X+13,Bottom=Y+H-12;
    D.Box(Left-6,Bottom-26,Cell+13,32,Op(Ink,.76f),5);
    D.Path({{Left,Bottom-4},{Left,Bottom},{Left+Cell,Bottom},{Left+Cell,Bottom-4}},Muted,1.4f);
    D.RawLabel(Left,Bottom-14,Metres>=1000?I(int(Metres/1000))+TEXT(" km"):I(int(Metres))+TEXT(" m"),13,Paper,1);
    if(!Large){
        D.Box(X+W-39,Y+9,30,30,Hover?Blue:Panel,9);
        D.Seg(X+W-32,Y+24,X+W-16,Y+24,Hover?Ink:Paper,2);
        D.Seg(X+W-24,Y+16,X+W-24,Y+32,Hover?Ink:Paper,2);
    }
}

FString SDrivLobby::RivalName(int Choice)const{
    const TCHAR* No[]={TEXT("Av"),TEXT("Personlig rekord"),TEXT("Forrige tur"),TEXT("Forrige drag"),TEXT("Første drag"),TEXT("Fartsholder")};
    const TCHAR* En[]={TEXT("Off"),TEXT("Personal best"),TEXT("Last ride"),TEXT("Last effort"),TEXT("First effort"),TEXT("Pacer")};
    return English()?En[FMath::Clamp(Choice,0,5)]:No[FMath::Clamp(Choice,0,5)];
}
void SDrivLobby::PaintRival(FInk& D)const{
    const bool En=English(),Gasbu=Route==TEXT("hamar-gasbu");
    D.Block(304,116,832,586,1.f);
    D.RawLabel(343,169,TEXT("Ghost Rider"),38,Paper,2);
    D.Label(1096,167,Txt(Find(Items(Data,TEXT("routes")),Route),TEXT("title")),18,Blue,1,423,2);
    D.RawLabel(344,214,Gasbu?(En?TEXT("Compare on the 5.84 km climb, from the roundabout to the timing gate."):TEXT("Sammenlign 5,84 km opp Gåsbu fra rundkjøringa til målstreken.")):
        (En?TEXT("Timing starts at the start line and ends at the finish."):TEXT("Tidtakingen går fra startstreken til mål på ruta.")),17,Muted,0,755);
    const TCHAR* No[]={TEXT("Sykle uten motstander"),TEXT("Din raskeste gjennomføring"),TEXT("Sist du fullførte denne ruta"),TEXT("Sammenlign med draget før"),TEXT("Hold drag 1 fast som referanse"),TEXT("Fast effekt, bare tid og avstand")};
    const TCHAR* Eng[]={TEXT("Ride on your own"),TEXT("Your fastest completion"),TEXT("Your latest completion"),TEXT("Use the previous effort"),TEXT("Keep effort 1 as the reference"),TEXT("Target power, time and gap only")};
    for(int n=0;n<6;++n){
        const float X=343+(n%2)*384,Y=252+(n/2)*91;
        const bool Selected=GhostMode()==n;
        const bool Over=D.Hit(X,Y,368,81,TEXT("rivalmode:")+I(n));
        D.Box(X,Y,368,81,Selected||Over?Blue:Line,13);
        D.Box(X+1,Y+1,366,79,Selected?Panel:Card,12);
        D.Box(X+18,Y+20,17,17,Selected?Blue:Line,9);
        D.Box(X+22,Y+24,9,9,Selected?Ink:Card,5);
        D.RawLabel(X+47,Y+28,RivalName(n),20,Selected?Blue:Paper,1,302);
        D.RawLabel(X+47,Y+55,En?Eng[n]:No[n],16,Muted,0,302);
    }
    D.RawLabel(345,561,En?TEXT("Pacer power"):TEXT("Effekt for fartsholder"),17,Paper,1);
    D.RawButton(586,537,125,48,I(RivalW)+TEXT(" W"),TEXT("rivalwatts"),GhostMode()==5?1:0,20);
    D.RawLabel(345,627,En?TEXT("Trainer and manual records are kept separate."):TEXT("Rulle og manuell test har egne rekorder."),16,Muted,0,472);
    D.RawLabel(345,654,En?TEXT("Complete one effort to record a ghost."):TEXT("Fullfør ett drag for å spille det av på neste."),16,Muted,0,472);
    D.RawButton(850,607,245,57,En?TEXT("Done"):TEXT("Ferdig"),TEXT("rivaldone"),1,21);
}

void SDrivLobby::PaintRecovery(FInk& D,bool Expanded)const{
    const bool En=English();
    const FString Id=Txt(Data,TEXT("resumeRoute"));
    const FString Info=Decimal(Num(Data,TEXT("resumeMeters"))*.001)+TEXT(" km    /    ")+
        (Yes(Data,TEXT("resumeManual"))?I(int(Num(Data,TEXT("resumeWatts"))))+TEXT(" W    /    ")+(En?TEXT("Manual"):TEXT("Manuell")):(En?FString(TEXT("Trainer")):FString(TEXT("Rulle"))));
    const float X=Expanded?395.f:774.f,Y=Expanded?226.f:468.f,W=Expanded?650.f:610.f;
    D.Block(X,Y,W,Expanded?321.f:255.f,1.f);
    D.RawLabel(X+31,Y+37,En?TEXT("INTERRUPTED RIDE"):TEXT("AVBRUTT ØKT"),15,Gold,1);
    D.Label(X+29,Y+82,Txt(Find(Items(Data,TEXT("routes")),Id),TEXT("title"),Id),31,Paper,2,W-60);
    D.RawLabel(X+31,Y+124,Info,19,Muted,1);
    if(Expanded)
        D.RawLabel(X+31,Y+166,En?TEXT("Resume the ride, or save it before starting a new one."):TEXT("Fortsett økta eller lagre den før du starter en ny tur."),17,Muted,0,W-62);
    const float BY=Y+(Expanded?207.f:169.f);
    D.RawButton(X+30,BY,W*.5f-37,56,En?TEXT("Save to diary"):TEXT("Lagre i dagboka"),TEXT("saveInterrupted"),0,18);
    D.RawButton(X+W*.5f+7,BY,W*.5f-37,56,En?TEXT("Resume ride"):TEXT("Fortsett økt"),TEXT("resume"),1,19);
    if(Expanded)D.Button(X+W-144,Y+15,112,42,TEXT("Tilbake"),TEXT("back"),2,16);
}
