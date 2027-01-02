// Project actual world XY in a local tangent plane with the travel heading up.
// Tab toggles the map. Shift+Tab changes scale.
const auto& Book=Bike->Journal;
const FLinearColor Azure(.038f,.72f,1.f,1.f), Mint(.19f,1.f,.54f,1.f), Amber(1.f,.52f,.035f,1.f);
const float CardY=240.f, CardX=W-332;
const bool AtFork=Bike->bFree && End-Bike->Metres<=195.;
if(!Bike->bShowcase && Book.Map){
    const bool Wide=Book.Map==2;
    const bool Indoor=Bike->bTrack;
    // Older scenery was authored in separate local frames. The new courses
    // start at nonzero map coordinates and share a georeferenced basemap.
    const bool Surveyed=Scenic && Bike->MapPoint(0.).SizeSquared2D()>10000.;
    const TCHAR* AreaKey=Bike->InNetwork()?*Bike->Network->Map:Bike->InCalpe()?TEXT("calpe"):Bike->InFlanders()?TEXT("belgia"):Bike->bTrack?TEXT("track"):
        Bike->bHamar?(Surveyed && !Bike->bHamarLong?TEXT("gasbu"):TEXT("hamar")):
        Bike->InSpain()?(Surveyed?TEXT("torrox"):Bike->SpainMapId()):
        Bike->bKopparen?TEXT("kopparen"):Bike->bLyse?TEXT("lyse"):TEXT("oslo");
    const double Ratio=284./(Indoor?(Wide?600.:150.):(Wide?5000.:600.));
    const FVector Focus=Bike->MapPoint(Bike->Metres);
    const double ForwardSign=Bike->bReturning?-1.:1.;
    FVector Ahead=(Bike->MapPoint(Bike->Metres+7.)-Bike->MapPoint(Bike->Metres-7.)).GetSafeNormal2D()*ForwardSign;
    if(Ahead.IsNearlyZero())Ahead=FVector::ForwardVector;
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Ahead);
    const FVector2D Anchor(CardX+152,CardY+141);
    auto ProjectRoad=[&](const FVector& WorldPoint){
        const FVector D=(WorldPoint-Focus)*.01;
        return Anchor+FVector2D(FVector::DotProduct(Side,D),-FVector::DotProduct(Ahead,D))*Ratio;
    };
    auto OnMap=[&](FVector2D Q){return FMath::Abs(Q.X-Anchor.X)<141. && Q.Y>CardY+38. && Q.Y<CardY+198.;};
    auto Line2D=[&](FVector2D A,FVector2D B,FLinearColor Colour,float Width){
        DrawLine(A.X*Scale,A.Y*Scale,B.X*Scale,B.Y*Scale,Colour,Width*Scale);
    };
    Box(CardX,CardY,304,236,Ink,15);
    Label(CardX+16,CardY+10,Wide?TEXT("OVERSIKT"):TEXT("MINIKART"),Ice,14.f,136,false,true);
    const TCHAR* Zoom=Indoor?(Wide?TEXT("600 m"):TEXT("150 m")):(Wide?TEXT("5 km"):TEXT("600 m"));
    Label(CardX+143,CardY+11,FString(TEXT("Shift+Tab   \u00b7   "))+Zoom,Ash,13.f,161,true);
    // Render the casing below all coloured segments, including tight bends.
    TArray<FVector2D,TInlineAllocator<288>> Guide;
    int32 Behind=0;
    const int GuideStep=Indoor?2:Wide?36:5;
    const int Back=Indoor?31:112, AheadCount=Indoor?94:138;
    for(int I=-Back;I<=AheadCount;I++){
        double Here=Bike->Metres+ForwardSign*I*GuideStep;
        if(Gasbu && Bike->bHamarAgain && Here>=DrivGasbu::Decision)
            Here=DrivGasbu::Repeat+(Here-DrivGasbu::Decision);
        if(!Indoor && !Bike->IsOsloLoop() && (Here<0. || Here>End))continue;
        Guide.Add(ProjectRoad(Bike->MapPoint(Here)));
        if(I<=0)Behind=Guide.Num()-1;
    }
    if(!StreetAtlas)StreetAtlas=MakeShared<FStreetAtlas>();
    const bool Mapped=StreetAtlas->PaintMap(AreaKey,Canvas,Scale,Anchor,Focus,Ahead,Side,Ratio,Wide,Guide,Label);
    const FLinearColor CourseBlue=Bike->FlandersId==TEXT("rvvred")?DrivMarine::Tint(0xd92838):Bike->FlandersId==TEXT("rvvyellow")?DrivMarine::Tint(0xf2a800):Mapped?DrivMarine::Tint(0x075eea):Azure;
    const FLinearColor Ridden=Mapped?DrivMarine::Tint(0x536b8a):Ash;
    const auto& Net=Bike->Roam;
    if(Bike->bFree){
        for(int I=0;I<Net.Edges.Num();I++){
            const auto& Road=Net.Edges[I];
            const bool Future=AtFork && Net.Exits[Net.Pick]==I;
            const int Stride=Wide?33:7;
            FVector2D Last=ProjectRoad(Net.Roads[Road.First]);
            for(int J=0;J<Road.Count-1;J+=Stride){
                const FVector2D Q=ProjectRoad(Net.Roads[Road.First+FMath::Min(J+Stride,Road.Count-1)]);
                if(OnMap(Q)&&OnMap(Last))Line2D(Last,Q,Future?Amber:FLinearColor(.22,.38,.49,.90),Future?4.5f:2.5f);
                Last=Q;
            }
        }
    }
    for(int Pass=0;Pass<2;Pass++)for(int I=1;I<Guide.Num();I++){
        const FVector2D A=Guide[I-1], B=Guide[I];
        if(!OnMap(A)||!OnMap(B))continue;
        const FLinearColor Tint=Pass?(I>Behind?CourseBlue:Ridden):(Mapped?Ice:Ink);
        Line2D(A,B,Tint,(Wide?3.7f:4.8f)+(Pass?0.f:2.7f));
    }
    auto Dot=[&](FVector2D Q,FLinearColor Tint,float R){
        if(!OnMap(Q))return;
        Box(Q.X-R-1,Q.Y-R-1,2*R+2,2*R+2,Ink,R+1);
        Box(Q.X-R,Q.Y-R,2*R,2*R,Tint,R);
    };
    if(Bike->bFree && AtFork)Dot(ProjectRoad(Bike->MapPoint(End)),Amber,5);
    if(Bike->GroupRide.Active()&&Bike->GroupRide.Connected())
        for(const auto& Peer:Bike->GroupRide.Peers)if(Peer.Present())Dot(ProjectRoad(Bike->MapPoint(Peer.Display)),Mint,4.f);

#if __has_include("DrivHub.h")
    if(Bike->Session.Ghost.Active && Bike->Session.Ghost.Mode!=5 && Bike->Session.bTrainer && !Bike->GroupRide.Active())
        Dot(ProjectRoad(Bike->MapPoint(Bike->Session.Ghost.Station)),Palette.Violet,6.5f);

#endif
    // Rider and orientation are drawn last to stay visible in a bunch.
    const FVector2D Nose=Anchor-FVector2D(0.,9.);
    Box(Anchor.X-13,Anchor.Y-13,26,26,Ink,13);
    Box(Anchor.X-11,Anchor.Y-11,22,22,CourseBlue,11);
    for(double S:{-1.,1.})Line2D(Nose+FVector2D(0.,3.),Anchor+FVector2D(5.*S,5.),Ice,3.5f);
    const double DistanceKey=Indoor&&!Wide?25.:Wide&&!Indoor?1000.:100.;
    const float Bar=DistanceKey*Ratio;
    const float BarX=CardX+18,BarY=CardY+193;
    Box(BarX-4,BarY-19,Bar+8,24,Ink,5);
    Label(BarX,BarY-18,DistanceKey>500.?TEXT("1 km"):DistanceKey<50.?TEXT("25 m"):TEXT("100 m"),Ice,12,Bar,true,true);
    Line2D({BarX,BarY},{BarX+Bar,BarY},Ice,1.7f);
    for(float DX:{0.f,Bar})Line2D({BarX+DX,BarY-3},{BarX+DX,BarY},Ice,1.7f);
    if(Mapped && !Indoor){
        const FVector2D Compass(CardX+274,CardY+54);
        const FVector2D North=FStreetAtlas::North(AreaKey,Ahead,Side);
        if(!North.IsNearlyZero()){
            Box(Compass.X-15,Compass.Y-15,30,30,Ink,15);
            Label(Compass.X-8,Compass.Y-6,TEXT("N"),Ice,12,16,true,true);
            Line2D(Compass+North*9.,Compass+North*13.,DrivMarine::Tint(0xff7759),4.5f);
        }
    }
    Box(CardX+16,CardY+216,8,8,CourseBlue,4);Label(CardX+31,CardY+212,TEXT("Du"),Ice,13);
#if __has_include("DrivHub.h")
    if(Bike->Session.Ghost.Active && Bike->Session.Ghost.Mode!=5 && Bike->Session.bTrainer && !Bike->GroupRide.Active()){
        Box(CardX+85,CardY+216,8,8,Palette.Violet,4);
        Label(CardX+101,CardY+212,Bike->Session.Ghost.Label(),Ice,13,188,false,true);
    }else
#endif
    if(Scenic){
        const FString Finish=Bike->InNetwork()?Bike->Network->Title:Bike->InFlanders()?TEXT("Oudenaarde"):Bike->InCalpe()?TEXT("Calp"):Bike->InSpain()?TEXT("El Pino"):TEXT("Vikingskipet");
        Label(CardX+81,CardY+212,Finish,Ash,13,105);
        Label(CardX+193,CardY+212,Decimal((End-Bike->Metres)*.001)+TEXT(" km"),Ice,13,96);
    }else if(Bike->bEnebakk){
        Label(CardX+83,CardY+212,TEXT("Mål på Skullerud"),Ash,13,202);
    }else{
    const auto& LiveGroup=Bike->GroupRide;
    Label(CardX+100,CardY+212,!LiveGroup.Active()?FString(TEXT("Solotur")):
        LiveGroup.Connected()?FString::Printf(TEXT("Fellestur   ·   %d på nett"),LiveGroup.Online):FString(TEXT("Venter på tilkobling")),Ash,13,193);
    }
}
if(AtFork){
    Box(W*.5f-225,177,450,82,Ink,15);
    Label(W*.5f-210,190,FString::Printf(TEXT("%s   ·   %.0f m"),*Bike->Roam.Target,End-Bike->Metres),Ash,14.f,420.f,true);
    Label(W*.5f-208,215,FString::Printf(TEXT("‹     %s     ›     %d/%d"),*Bike->Roam.Choice,Bike->Roam.Pick+1,Bike->Roam.Exits.Num()),Gold,19.f,416.f,true,true);
}
if(!Simple && Book.Enabled){
    const float CY=Book.Map?CardY+245.f:CardY;
    const FString Wind=FString::Printf(TEXT("%s%.1f m/s"),Bike->Atmos.Headwind>0.?(English?TEXT("Headwind "):TEXT("Motvind ")):(English?TEXT("Tailwind "):TEXT("Medvind ")),FMath::Abs(Bike->Atmos.Headwind));
    Box(CardX,CY,304,93,Ink,14);
    Label(CardX+13,CY+11,Bike->bEnebakk?TEXT("ENEBAKK RUNDT"):(English?TEXT("CONDITIONS"):TEXT("FORHOLD")),Azure,15,276,false,true);
    Label(CardX+13,CY+35,Wind,Ice,14,278);
    Label(CardX+13,CY+59,!Book.Split.IsEmpty()?Book.Split:Bike->GroupRide.Active()?(English?TEXT("K   Records"):TEXT("K   Rekorder")):(English?TEXT("K   Records     Y   Replay"):TEXT("K   Rekorder     Y   Film")),Ash,13,278);
    if(Bike->Seconds<Book.Until && !Book.Message.IsEmpty() && !AtFork && !ShowingResult){
        Box(W*.5f-234,146,468,44,Ink,16);
        Label(W*.5f-224,158,Book.Message,Gold,16,448,true,true);
    }
}
if(!Simple && Book.Stats){
    const float LeftK=28,TopK=260;
    Box(LeftK,TopK,312,331,Ink,16);
    Label(LeftK+17,TopK+16,TEXT("EFFEKT   /   BESTE SNITT"),Ice,16,280,false,true);
    Label(LeftK+134,TopK+47,TEXT("TUR          PERS."),Ash,13);
    const int Durations[]={1,5,10,20,60};
    for(int J=0;J<5;J++){
        const float Row=TopK+70+J*28;
        Label(LeftK+17,Row,FString::Printf(TEXT("%d min"),Durations[J]),Ash,15);
        Label(LeftK+130,Row,Book.Peaks[J]>0?Whole(Book.Peaks[J])+TEXT(" W"):TEXT("–"),Azure,15);
        Label(LeftK+211,Row,Book.Records[J]>0?Whole(Book.Records[J])+TEXT(" W"):TEXT("–"),Ice,15);
    }
    Label(LeftK+17,TopK+220,Book.Challenge,Gold,14,277);
    Label(LeftK+17,TopK+249,Book.King?TEXT("Dagens lokale KOM"):TEXT("Lokale rekorder   ·   per profil"),Ice,14,275);
    const FString WeeklyRank=Book.WeekBest>0.?
        FString::Printf(TEXT("Ukens beste minutt   %.0f W"),double(Book.WeekBest)):FString(TEXT("Ukens beste minutt   –"));
    Label(LeftK+17,TopK+278,Bike->bEnebakk?TEXT("Durud   ·   Ljabru   ·   Skullerud"):WeeklyRank,Azure,14,280);
    Label(LeftK+17,TopK+306,TEXT("N   Drone    I   Drikk    O   Briller"),Ash,13,277);
}
