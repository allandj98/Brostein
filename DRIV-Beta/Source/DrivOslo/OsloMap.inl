// Project actual world XY in a local tangent plane with the travel heading up.
// Tab alternates a street-level view, a wider view and no map.
const auto& Book=Bike->Journal;
const auto& Crowd=Bike->Bunch;
const FLinearColor Azure(.038f,.72f,1.f,1.f), Mint(.19f,1.f,.54f,1.f), Amber(1.f,.52f,.035f,1.f);
const float CardY=385.f, CardX=W-332;
const bool AtFork=Bike->bFree && End-Bike->Metres<=195.;
// Keep the shortcut card between the window controls and navigation.
{
    const bool SecondRow=Bike->IsTryvann() || Bike->InOslo();
    Box(CardX,291,304,SecondRow?82:46,Ink,14);
    auto Shortcut=[&](float DX,float DY,const TCHAR* Key,const TCHAR* Action){
        Box(CardX+DX,DY,36,26,FLinearColor(.025f,.14f,.24f,1.f),7);
        Label(CardX+DX,DY+4,Key,Azure,14,36,true,true);
        Label(CardX+DX+43,DY+4,Action,Ice,14,96);
    };
    Shortcut(11,301,TEXT("Tab"),TEXT("Kart"));
    Shortcut(157,301,TEXT("C"),TEXT("Kamera"));
    if(Bike->IsTryvann())Shortcut(11,337,TEXT("P"),TEXT("Pissestopp"));
    else if(AtFork)Shortcut(11,337,TEXT("‹ ›"),TEXT("Velg vei"));
    else if(Bike->InOslo())Shortcut(11,337,TEXT("K"),TEXT("Rekorder"));
    if(Bike->InOslo())Shortcut(157,337,TEXT("I"),TEXT("Drikk"));
}
if(Book.Map){
    const bool Wide=Book.Map==2;
    const double Ratio=Wide?.047:.43;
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
    Label(CardX+182,CardY+11,Wide?TEXT("TAB   ·   5 km"):TEXT("TAB   ·   600 m"),Ash,13.f,121);
    for(int I=1;I<=6;I++)Box(CardX+I*43,CardY+34,1,169,FLinearColor(.18,.36,.52,.14),0);
    for(int I=1;I<=4;I++)Box(CardX+11,CardY+34+I*41,282,1,FLinearColor(.18,.36,.52,.14),0);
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
    const int Stride=Wide?42:7;
    FVector2D Prev=FVector2D::ZeroVector;
    bool Have=false;
    for(int I=-112;I<=138;I++){
        const double Here=Bike->Metres+ForwardSign*I*Stride;
        if(!Bike->IsOsloLoop() && (Here<0. || Here>End))continue;
        const FVector2D Q=ProjectRoad(Bike->MapPoint(Here));
        if(Have && OnMap(Q) && OnMap(Prev)){
            Line2D(Prev,Q,Ink,Wide?6.f:8.f);
            Line2D(Prev,Q,I>0?Azure:Ash,Wide?3.f:5.f);
        }
        Prev=Q;Have=true;
    }
    auto Dot=[&](FVector2D Q,FLinearColor Tint,float R){
        if(!OnMap(Q))return;
        Box(Q.X-R-1,Q.Y-R-1,2*R+2,2*R+2,Ink,R+1);
        Box(Q.X-R,Q.Y-R,2*R,2*R,Tint,R);
    };
    if(Bike->bFree && AtFork)Dot(ProjectRoad(Bike->MapPoint(End)),Amber,5);
    if(!Bike->bEnebakk)for(const auto& M:Crowd.MapDots)Dot(ProjectRoad(M),Amber,3.65f);
    if(Bike->GroupRide.Active()&&Bike->GroupRide.Connected())
        for(const auto& Peer:Bike->GroupRide.Peers)if(Peer.Present())Dot(ProjectRoad(Bike->MapPoint(Peer.Display)),Mint,4.f);
    if(!Bike->bEnebakk && Book.GhostAt>=0.)Dot(ProjectRoad(Bike->MapPoint(Book.GhostAt)),Ice,3.5f);
    // Ground distance in metres, using the same projection as the road.
    const float BarWidth=float(Ratio*(Wide?1000.:100.));
    Box(CardX+14,CardY+168,BarWidth+14,31,Ink,6);
    Label(CardX+16,CardY+170,Wide?TEXT("1 km"):TEXT("100 m"),Ice,12,BarWidth+10,true);
    Box(CardX+21,CardY+190,BarWidth,2,Ice,0);
    for(float Offset:{0.f,BarWidth})Box(CardX+20+Offset,CardY+186,2,6,Ice,0);
    const FVector2D Nose=Anchor-FVector2D(0.,12.);
    for(double S:{-1.,1.})Line2D(Nose,Anchor+FVector2D(8.*S,6.),Ice,5.f);
    Dot(Anchor,Azure,4.f);
    Box(CardX+16,CardY+216,8,8,Azure,4);Label(CardX+31,CardY+212,TEXT("Du"),Ice,13);
    if(Bike->bEnebakk){
        Label(CardX+83,CardY+212,TEXT("Mål på Skullerud"),Ash,13,202);
    }else{
    Box(CardX+85,CardY+216,8,8,Amber,4);Label(CardX+101,CardY+212,FString::Printf(TEXT("AI   %d"),Crowd.MapDots.Num()),Ice,13);
    Box(CardX+176,CardY+216,8,8,Mint,4);
    Label(CardX+192,CardY+212,Bike->GroupRide.Connected()?FString::Printf(TEXT("Nett  %d"),Bike->GroupRide.Online):TEXT("Frakoblet"),Ash,13);
    }
}
if(AtFork){
    Box(W*.5f-225,106,450,82,Ink,15);
    Label(W*.5f-210,119,FString::Printf(TEXT("%s   ·   %.0f m"),*Bike->Roam.Target,End-Bike->Metres),Ash,14.f,420.f,true);
    Label(W*.5f-208,144,FString::Printf(TEXT("‹     %s     ›     %d/%d"),*Bike->Roam.Choice,Bike->Roam.Pick+1,Bike->Roam.Exits.Num()),Gold,19.f,416.f,true,true);
}
if(Crowd.Active() || Book.Enabled){
    const float CY=Book.Map?CardY+245.f:CardY;
    FString PaceInfo=FString::Printf(TEXT("%s%.1f m/s    ·    %.0f %% le"),Bike->Atmos.Headwind>0.?TEXT("Motvind "):TEXT("Medvind "),FMath::Abs(Bike->Atmos.Headwind),100.*Crowd.Draft);
    if(Bike->bEnebakk)PaceInfo=FString::Printf(TEXT("%s%.1f m/s"),Bike->Atmos.Headwind>0.?TEXT("Motvind "):TEXT("Medvind "),FMath::Abs(Bike->Atmos.Headwind));
    Box(CardX,CY,304,93,Ink,14);
    Label(CardX+13,CY+11,Bike->bEnebakk?TEXT("ENEBAKK RUNDT"):Crowd.Phase.IsEmpty()?TEXT("OSLO LIVE"):Crowd.Phase,Azure,15,276,false,true);
    Label(CardX+13,CY+35,PaceInfo,Ice,14,278);
    Label(CardX+13,CY+59,!Book.Split.IsEmpty()?Book.Split:Bike->bEnebakk?TEXT("K   Rekorder     Y   Film"):!Crowd.Notice.IsEmpty()?Crowd.Notice:TEXT("L   Føring     K   Rekorder     Y   Film"),Ash,13,278);
    if(Bike->Seconds<Book.Until && !Book.Message.IsEmpty() && !AtFork){
        Box(W*.5f-234,125,468,44,Ink,16);
        Label(W*.5f-224,137,Book.Message,Gold,16,448,true,true);
    }
}
if(Book.Stats){
    const float LeftK=28,TopK=229;
    Box(LeftK,TopK,312,343,Ink,16);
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
    int Place=1,TargetW=0;
    for(int J=0;J<7;J++){
        const int GoalW=165+J*78+(FCString::Atoi(*Book.Week)+J*13)%31;
        if(Book.WeekBest<GoalW){++Place;if(!TargetW)TargetW=GoalW;}
    }
    const FString WeeklyRank=Book.WeekBest<=0.?TEXT("Ukescup  ·  Sykle 1 min mot 7 AI"):
        Place==1?FString(TEXT("Ukescup  ·  1 av 8 mot AI")):
        FString::Printf(TEXT("Ukescup  ·  %d av 8   ·   Neste AI  %d W"),Place,TargetW);
    Label(LeftK+17,TopK+278,Bike->bEnebakk?TEXT("Durud   ·   Ljabru   ·   Skullerud"):WeeklyRank,Azure,14,280);
    Label(LeftK+17,TopK+306,TEXT("N   Drone    I   Drikk    O   Briller"),Ash,13,277);
}
