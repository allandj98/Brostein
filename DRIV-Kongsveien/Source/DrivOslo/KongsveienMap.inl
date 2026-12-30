// Project actual world XY in a local tangent plane with the travel heading up.
// Tab alternates a street-level view, a wider view and no map.
const FLinearColor Azure(.038f,.72f,1.f,1.f), Mint(.19f,1.f,.54f,1.f);
const float CardY=240.f, CardX=W-332;
if(Bike->StreetMapMode && !Bike->bShowcase){
    const bool Wide=Bike->StreetMapMode==2;
    const bool Indoor=false;
    const TCHAR* AreaKey=TEXT("kong");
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
    Label(CardX+182,CardY+11,FString(TEXT("TAB   \u00b7   "))+Zoom,Ash,13.f,118);
    // Render the casing below all coloured segments, including tight bends.
    TArray<FVector2D,TInlineAllocator<288>> Guide;
    int32 Behind=0;
    // LaneAt wraps both directions at the Opera. Draw the approach first
    // so the road ahead stays visible where both carriageways overlap.
    const int Half=Wide?140:82;
    const double Step=Wide?Bike->Circuit()/(2.*Half):6.;
    FVector2D Prev=ProjectRoad(Bike->MapPoint(Bike->Metres-ForwardSign*Half*Step));
    Guide.Add(Prev);
    for(int I=1-Half;I<=Half;I++){
        const FVector2D Q=ProjectRoad(Bike->MapPoint(Bike->Metres+ForwardSign*I*Step));
        Guide.Add(Q);
        if(I<=0)Behind=Guide.Num()-1;
    }
    if(!StreetAtlas)StreetAtlas=MakeShared<FStreetAtlas>();
    const bool Mapped=StreetAtlas->PaintMap(AreaKey,Canvas,Scale,Anchor,Focus,Ahead,Side,Ratio,Wide,Guide,Label);
    const FLinearColor CourseBlue=Mapped?DrivMarine::Tint(0x075eea):Azure;
    const FLinearColor Ridden=Mapped?DrivMarine::Tint(0x536b8a):Ash;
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
    Dot(ProjectRoad(Bike->MapPoint(Oslo::Gate)),Ice,3.f);
    Dot(ProjectRoad(Bike->MapPoint(Oslo::Summit)),Ice,3.f);
    if(Group.Active()&&Group.Connected())
        for(const auto& Peer:Group.Peers)if(Peer.Present())Dot(ProjectRoad(Bike->MapPoint(Peer.Display)),Mint,4.f);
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
    {
        Label(CardX+100,CardY+212,!Group.Active()?FString(TEXT("Solotur")):
            Group.Connected()?FString::Printf(TEXT("Fellestur   ·   %d på nett"),Group.Online):FString(TEXT("Venter på tilkobling")),Ash,13,193);
    }
}
