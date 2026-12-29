// Project actual world XY in a local tangent plane with the travel heading up.
// Tab alternates a street-level view, a wider view and no map.
const FLinearColor Azure(.038f,.72f,1.f,1.f), Mint(.19f,1.f,.54f,1.f), Amber(1.f,.52f,.035f,1.f);
const float CardY=385.f, CardX=W-332;
if(Bike->StreetMapMode && !Bike->bShowcase){
    const bool Wide=Bike->StreetMapMode==2;
    const double Ratio=Wide?.056:.47;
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
    Label(CardX+182,CardY+11,Wide?TEXT("TAB   \u00b7   5 km"):TEXT("TAB   \u00b7   600 m"),Ash,13.f,121);
    for(int I=1;I<=6;I++)Box(CardX+I*43,CardY+34,1,169,FLinearColor(.18,.36,.52,.14),0);
    for(int I=1;I<=4;I++)Box(CardX+11,CardY+34+I*41,282,1,FLinearColor(.18,.36,.52,.14),0);
    // LaneAt wraps both directions at the Opera. Draw the approach first
    // so the road ahead stays visible where both carriageways overlap.
    const int Half=Wide?140:82;
    const double Step=Wide?Bike->Circuit()/(2.*Half):6.;
    FVector2D Prev=ProjectRoad(Bike->MapPoint(Bike->Metres-ForwardSign*Half*Step));
    for(int I=1-Half;I<=Half;I++){
        const FVector2D Q=ProjectRoad(Bike->MapPoint(Bike->Metres+ForwardSign*I*Step));
        if(OnMap(Q)&&OnMap(Prev))Line2D(Prev,Q,I>0?Azure:Ash,Wide?3.f:4.f);
        Prev=Q;
    }
    auto Dot=[&](FVector2D Q,FLinearColor Tint,float R){
        if(!OnMap(Q))return;
        Box(Q.X-R-1,Q.Y-R-1,2*R+2,2*R+2,Ink,R+1);
        Box(Q.X-R,Q.Y-R,2*R,2*R,Tint,R);
    };
    Dot(ProjectRoad(Bike->MapPoint(Oslo::Gate)),Ice,3.f);
    Dot(ProjectRoad(Bike->MapPoint(Oslo::Summit)),Ice,3.f);
    TArray<FVector,TInlineAllocator<12>> LocalRiders;
    Bike->Traffic.MapCyclists(*Bike,LocalRiders);
    for(const auto& M:LocalRiders)Dot(ProjectRoad(M),Amber,3.65f);
    if(Group.Active()&&Group.Connected())
        for(const auto& Peer:Group.Peers)if(Peer.Present())Dot(ProjectRoad(Bike->MapPoint(Peer.Display)),Mint,4.f);
    const FVector2D Nose=Anchor-FVector2D(0.,9.);
    for(double S:{-1.,1.})Line2D(Nose,Anchor+FVector2D(6.*S,5.),Ice,4.6f);
    Dot(Anchor,Azure,3.f);
    Box(CardX+16,CardY+216,8,8,Azure,4);Label(CardX+31,CardY+212,TEXT("Du"),Ice,13);
    Box(CardX+85,CardY+216,8,8,Amber,4);Label(CardX+101,CardY+212,FString::Printf(TEXT("AI   %d"),LocalRiders.Num()),Ice,13);
    Box(CardX+176,CardY+216,8,8,Mint,4);
    Label(CardX+192,CardY+212,Group.Connected()?FString::Printf(TEXT("Nett  %d"),Group.Online):TEXT("Frakoblet"),Ash,13);
}
