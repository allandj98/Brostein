int SDrivLobby::PlanningWatts()const{
    if(PlanW>=0)return PlanW;
    if(Txt(Data,TEXT("mode"))==TEXT("manual"))return int(Num(Data,TEXT("watts"),250.));
    return 250;
}

// Previewing a different wattage must never modify the trainer's ERG target.
// Older routes have time curves simulated at build time on the 2 m lane; the
// network catalogue carries 2 m reference runs at 220/280/300 W for each ID.
// Interpolate the braking correction on the sampled profile for other inputs.
static double PlanProfile(const Obj& Course,double Rider,int Kit,int Watts,bool Dirt,double Until=0.){
    const auto& Profile=Items(Course,TEXT("profile"));
    const double Length=Num(Course,TEXT("length"));
    if(Length<=0. || Profile.Num()<2 || Watts<=0)return 0.;
    const auto Bike=FDrivBikePhysics::For(Kit);
    const double Mass=Bike.Kg+Rider;
    const FRouteSurface Road(Course,Dirt);
    const double Rolling=(Road.Loose*(Bike.GravelCrr-Bike.PavedCrr)+Road.Stone*.00345)/Length;
    const double Dx=Length/(Profile.Num()-1);
    double Sec=0.;
    for(int32 j=1;j<Profile.Num();++j){
        const double Step=Until>0.?FMath::Clamp(Until-(j-1)*Dx,0.,Dx):Dx;
        if(Step<=0.)break;
        const double Grade=(Profile[j]->AsNumber()-Profile[j-1]->AsNumber())/Dx;
        const double Load=Mass*9.80665*(Grade+Bike.PavedCrr+Rolling)/FMath::Sqrt(1.+Grade*Grade);
        const double Air=.605*.34*(1.-Bike.AeroPct*.01);
        double Low=0.,High=24.;
        for(int32 n=0;n<17;++n){
            const double V=.5*(Low+High);
            if((Load+Air*V*V)*V<.972*Watts)Low=V;else High=V;
        }
        Sec+=Step/(.5*(Low+High));
    }
    return Sec;
}
double SDrivLobby::SolvePlan(const Obj& Course,double Mass,int Bike,int W,bool Dirt)const{
    if(W<=0 || !Course || Yes(Course,TEXT("free")))return 0.;
    if(const auto* Sample=RouteSample(Course,Dirt)){
        const double M=FMath::Clamp(Mass,50.,140.);
        const int P=FMath::Clamp(W,80,700);
        int32 i=1,j=1;
        while(RiderSamples[i]<M)++i;
        while(PowerSamples[j]<P)++j;
        const double FM=(M-RiderSamples[i-1])/(RiderSamples[i]-RiderSamples[i-1]);
        const double FP=double(P-PowerSamples[j-1])/(PowerSamples[j]-PowerSamples[j-1]);
        const auto& Rows=Sample->Seconds[Bike];
        auto AtMass=[&](int32 Index){
            return Rows[Index][j-1]*(1.-FP)+Rows[Index][j]*FP;
        };
        const double Sec=AtMass(i-1)*(1.-FM)+AtMass(i)*FM;
        if(M==Mass && P==W)return Sec;
        const double Base=PlanProfile(Course,M,Bike,P,Dirt);
        return Base>0.?Sec*PlanProfile(Course,Mass,Bike,W,Dirt)/Base:Sec;
    }
    const double A=Num(Course,TEXT("seconds220"));
    const double B=Num(Course,TEXT("seconds280"));
    const double C=Num(Course,TEXT("seconds300"));
    if(Mass==90. && Bike==0){
        if(W==220 && A>0.)return A;
        if(W==280 && B>0.)return B;
        if(W==300 && C>0.)return C;
    }
    const double EstimateSec=PlanProfile(Course,Mass,Bike,W,Dirt);
    if(A<=0. || B<=0. || C<=0.)return EstimateSec;
    const int Lo=W<280?220:280,Hi=W<280?280:300;
    const double L=(Lo==220?A:B)/FMath::Max(1.,PlanProfile(Course,90.,0,Lo,false));
    const double H=(Hi==300?C:B)/FMath::Max(1.,PlanProfile(Course,90.,0,Hi,false));
    return EstimateSec*FMath::Lerp(L,H,FMath::Clamp(double(W-Lo)/(Hi-Lo),0.,1.));
}
double SDrivLobby::Warmup(const Obj& Course)const{
    const double Until=Num(Course,TEXT("warmup"));
    if(Until<=0.)return 0.;
    return PlanProfile(Course,RiderMass(),BikeIndex(),PlanningWatts(),false,Until);
}
FString SDrivLobby::Estimate(const Obj& O)const{
    return RouteDuration(TimeOf(O));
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
    else PinPoint(Points[0],Gold,Large?5.f:2.2f);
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
    const bool En=English(),Gasbu=Route==TEXT("hamar-gasbu"),Personal=PersonalTimesOnly();
    D.Block(304,116,832,586,1.f);
    D.RawLabel(343,169,TEXT("Ghost Rider"),38,Paper,2);
    D.Label(1096,167,Txt(Find(Items(Data,TEXT("routes")),Route),TEXT("title")),18,Blue,1,423,2);
    D.RawLabel(344,214,Gasbu?(En?TEXT("Compare on the 5.84 km climb, from the roundabout to the timing gate."):TEXT("Sammenlign 5,84 km opp Gåsbu fra rundkjøringa til målstreken.")):
        (En?TEXT("Timing starts at the start line and ends at the finish."):TEXT("Tidtakingen går fra startstreken til mål på ruta.")),17,Muted,0,755);
    const TCHAR* No[]={TEXT("Sykle uten motstander"),TEXT("Din raskeste gjennomføring"),TEXT("Sist du fullførte denne ruta"),TEXT("Sammenlign med draget før"),TEXT("Hold drag 1 fast som referanse"),TEXT("Fast effekt, bare tid og avstand")};
    const TCHAR* Eng[]={TEXT("Ride on your own"),TEXT("Your fastest completion"),TEXT("Your latest completion"),TEXT("Use the previous effort"),TEXT("Keep effort 1 as the reference"),TEXT("Target power, time and gap only")};
    for(int n=0;n<(Personal?5:6);++n){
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
    if(Personal){
        D.RawLabel(345,561,En?TEXT("Compare with your own rides on this route."):TEXT("Sammenlign med dine egne turer på denne ruten."),17,Paper,1,738);
    }else{
        D.RawLabel(345,561,En?TEXT("Pacer power"):TEXT("Effekt for fartsholder"),17,Paper,1);
        D.RawButton(586,537,125,48,I(RivalW)+TEXT(" W"),TEXT("rivalwatts"),GhostMode()==5?1:0,20);
    }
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
