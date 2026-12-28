// The live map reads the same centreline samples as physics and the renderer.
auto IslandChart=[&](float CX,float CY,float Width,bool Large)
{
    const auto& Map=*Bike->IslandMap;
    const float Factor=Width/29000.f;
    auto Line=[&](const FSolernaEdge& E,const FLinearColor& C,float Weight)
    {
        const int32 Last=E.P.Num()-1;
        int32 Step=Large?96:165;
        for(int32 I=0;I<Last;I+=Step)
        {
            FVector A=E.P[I]*.01,B=E.P[FMath::Min(I+Step,Last)]*.01;
            DrawLine((CX+Factor*A.X)*Scale,(CY+Factor*A.Y)*Scale,(CX+Factor*B.X)*Scale,(CY+Factor*B.Y)*Scale,C,Weight*Scale);
        }
    };
    for(const auto& E:Map.Edges)
        Line(E,E.Kind==0?DrivMarine::Tint(0x86b8d5):DrivMarine::Tint(0x4b7895),Large?1.7f:1.f);
    if(Bike->Island)
    {
        const auto& S=*Bike->Island;
        if(!S.Open)
            for(int32 Id:Map.Tours[Bike->RouteId-11].Way)Line(Map.Edge(Id),Green,Large?3.5f:2.f);
        else
        {
            if(!S.Launch)Line(Map.Edge(S.Current),Ice,2.f);
            Line(Map.Edge(S.Chosen),Green,2.5f);
        }
        float PX=CX+Factor*S.Marker.X,PY=CY+Factor*S.Marker.Y;
        Box(PX-6,PY-6,12,12,Ink,6);
        Box(PX-4,PY-4,8,8,Ice,4);
    }
};
if(Bike->bAtlas&&Bike->IslandMenu&&Bike->IslandMap)
{
    const float Left=(W-1040.f)*.5f,Top=(H-608.f)*.5f;
    Box(0,0,W,H,FLinearColor(.006f,.015f,.037f,.41f),0.f);
    Box(Left,Top,1040,608,Night,24);
    Label(Left+35,Top+25,TEXT("SOLERNA ISLAND"),Ice,34.f);
    Label(Left+36,Top+72,TEXT("295,7 km vei    /    Monte Solerna   2 200 moh."),Green,17.f);
    IslandChart(Left+250,Top+324,419,true);
    for(int32 I=0;I<10;++I)
    {
        const auto& R=Bike->IslandMap->Tours[I];
        float X1=Left+490,Y1=Top+30+I*51;
        bool Active=Bike->RouteId==I+11;
        Box(X1,Y1,522,46,Active?DrivMarine::Hot:DrivMarine::Soft,9);
        Label(X1+18,Y1+12,Whole(I),Green,20.f);
        Label(X1+55,Y1+13,R.Title,Ice,18.f,204,false,true);
        Label(X1+270,Y1+15,I==0?TEXT("Velg veien selv"):Decimal(R.Length*.001)+TEXT(" km"),Green,16.f);
        if(I)Label(X1+412,Y1+15,Whole(R.Ascent)+TEXT(" hm"),Muted,16.f);
    }
    Label(Left+33,Top+556,TEXT("0–9   Velg tur       I   Solara       G   Tilbake"),Sea,16.f);
    Label(Left+499,Top+557,TEXT("Nytt rutevalg starter en ny tur. Mellomrom starter syklingen."),Muted,15.f,493);
    return;
}
