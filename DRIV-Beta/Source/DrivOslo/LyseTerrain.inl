// Keep the surveyed road independent of the stylised mountains. Neighbouring
// bends contribute to one continuous hillside rather than separate ribbons.
void Slopes(int32 K,double X,double Y,double Radius2,double Scale,double& Total,double& Weight) const
{
    const auto& Span=Spans[K];
    if(Span.Range(X,Y)>Radius2)return;
    if(Span.First>=Portal&&Span.Last<=Exit)return;
    if(Span.A>=0)
    {
        Slopes(Span.A,X,Y,Radius2,Scale,Total,Weight);
        Slopes(Span.C,X,Y,Radius2,Scale,Total,Weight);
        return;
    }
    const FVector& Q=P[(Span.First+Span.Last)/2];
    const double D=FMath::Square(Q.X-X)+FMath::Square(Q.Y-Y);
    if(D>=Radius2)return;
    const double W=(Radius2-D)/(D+Scale);
    const double Strength=W*W*(Span.Last-Span.First);
    Weight+=Strength;
    Total+=Strength*Q.Z;
}

struct FLake
{
    FVector Mid, U,V;
    double L,W;
    double Dist(double X,double Y) const
    {
        const FVector D(X-Mid.X,Y-Mid.Y,0.);
        const double A=FVector::DotProduct(D,U)/L, C=FVector::DotProduct(D,V)/W;
        return A*A+C*C+.132*std::sin(A*7.-C*2.)+.085*std::sin(C*9.+A*3.);
    }
};
TArray<FLake> Lakes;
void Reservoir(int32 Row,double Side,double Length,double Width)
{
    if(Row<0||Row>=P.Num())return;
    const FVector Mid=P[Row]+Across[Row]*Side-Up*12.;
    if(Near(Mid.X,Mid.Y).D2<FMath::Square(Width*.49))return;
    FLake Basin{Mid,Axis(Row),Across[Row],Length,Width};
    // A returning arm of the pass may be considerably lower than the
    // viewpoint. Keep the water below every road crossing of its footprint.
    for(const FVector& Q:P)
    {
        const FVector D=Q-Mid;
        if(std::abs(FVector::DotProduct(D,Basin.U))>Length*1.22+12. ||
           std::abs(FVector::DotProduct(D,Basin.V))>Width*1.22+12.)continue;
        Basin.Mid.Z=FMath::Min(Basin.Mid.Z,Q.Z-5.);
    }
    if(Basin.Mid.Z>Mid.Z-65.)Lakes.Add(Basin);
}

// A grade-separated stretch or a steep returning bend can be closest to
// just one corner of a cell. Keep that whole triangle below the lower road.
double UnderRoad(int32 K,double X,double Y,double Floor) const
{
    const auto& Span=Spans[K];
    if(Span.Range(X,Y)>110.25)return Floor;
    if(Span.A>=0)
        return UnderRoad(Span.A,X,Y,UnderRoad(Span.C,X,Y,Floor));
    for(int32 I=Span.First;I<=Span.Last;++I)
    {
        if(I>Portal&&I<Exit)continue;
        const double D2=FMath::Square(P[I].X-X)+FMath::Square(P[I].Y-Y);
        if(D2<=110.25)Floor=FMath::Min(Floor,P[I].Z-.28);
    }
    return Floor;
}

double Height(double X,double Y,FNear N) const
{
    const double D=std::sqrt(N.D2);
    if(D<=9.4)return UnderRoad(Spans.Num()-1,X,Y,N.H-.53-.045*D);
    const double Broad=GroundPatch(.00139*X+.00022*Y,.00121*Y-.00039*X);
    const double Shoulder=GroundPatch(.0041*X,.0034*Y);
    const double Folds=GroundPatch(.0105*X+.0083*Y,.0143*Y-.0041*X);
    const double Crags=GroundPatch(.046*X,.039*Y);
    const double Texture=GroundPatch(.147*X,.209*Y);
    const double Ridge=724.+Broad*452.+Shoulder*170.+Folds*58.+Crags*19.;
    const double Cliff=Folds*130.+Crags*30.+Shoulder*156.;
    // Follow the fjord west and the narrow alluvial valley into Lysebotn.
    const double FloorY=-.12*X+.07*X*std::cos(.0016*X);
    const double Shore=FMath::Max(std::abs(Y-FloorY)-534.-.035*std::abs(X),X-1300.);
    const double Basin=Ease((Shore+Cliff*.54-78.)/790.);
    const double WaterEdge=FMath::Max(std::abs(Y-FloorY)-484.-.04*std::abs(X),X+49.);
    const double Floor=-42.+Ease((WaterEdge+24.*Folds+35.)/92.)*(44.+22.*Shoulder);
    const double Outer=FMath::Lerp(Floor,Ridge,Basin);
    if(D>=1150.)return Outer;
    double Total=0.,Weight=0.;
    if(D<750.)Slopes(Spans.Num()-1,X,Y,FMath::Square(66.+1.72*D),70.+.16*N.D2,Total,Weight);
    const double H=Weight>0.?Total/Weight:N.H;
    const double Hill=Ease((N.Row*2.-290.)/900.)*(1.-Ease((N.Row*2.-7100.)/950.));
    const double Grade=Hill*(.73*std::sin(.13+.001*X)+.61);
    const double Roll=(.40*(Broad-.51)+.59*(Shoulder-.43)+.72*(Folds-.50)+.31*(Crags-.49));
    const double Mounds=(1.3+2.1*Hill)*(Texture-.5)+11.*(Crags-.47)+23.*(Folds-.53);
    const double Fold=FMath::Min(290.,D)*Roll+Mounds;
    const double Crest=FMath::Lerp(H,Outer,Ease((D-35.)/(720.-325.*Hill)));
    const double Rock=Fold*(.72+.65*Grade)*(1.-Ease((D-250.)/770.));
    const double Scale=.21+.79*Ease(N.H/83.);
    double G=FMath::Lerp(N.H-.9,Crest+Scale*Rock,Ease((D-8.)/23.));
    G=FMath::Lerp(G,Outer,Ease((D-685.)/385.));
    if(X<-19.)G=FMath::Lerp(G,Outer,Ease((-X-19.)/61.));
    for(const auto& Lake : Lakes)
    {
        if(std::abs(X-Lake.Mid.X)>Lake.L*1.62||std::abs(Y-Lake.Mid.Y)>Lake.L*1.62)continue;
        const double Radius=Lake.Dist(X,Y);
        const double FloorZ=Lake.Mid.Z-11.+28.*Ease((Radius-.62)/.82)+Crags*6.;
        G=FMath::Lerp(G,FloorZ,Ease((1.89-Radius)/.49)*Ease((D-8.)/21.));
    }
    return G;
}

struct FTile {int32 X,Y,Span;};
TMap<FIntPoint,int32> Lookup;
TArray<FTile> Tiles;
TArray<int8> Roof;
int32 Corner(int32 X,int32 Y)
{
    const FIntPoint Key(X,Y);
    if(const auto* V=Lookup.Find(Key))return *V;
    const FNear N=Near(X,Y);
    double H=Height(X,Y,N);
    int8 Code=0;
    FNear Bore;
    Bore.D2=32.*32.;
    Find(Spans.Num()-1,X,Y,Bore,true);
    // The two legs of the tunnel also cross one another. At that crossing
    // use the upper roof even if the lower centreline is closer in plan.
    if(Bore.Row>=Portal&&Bore.Row<Portal+140&&Exit<P.Num())
    {
        FNear Upper;
        Upper.D2=15.*15.;
        for(int32 I=Exit-135;I<=Exit;++I)
        {
            const double D2=FMath::Square(X-P[I].X)+FMath::Square(Y-P[I].Y);
            if(D2<Upper.D2)Upper={D2,P[I].Z,I};
        }
        if(Upper.Row>0)Bore=Upper;
    }
    if(Bore.D2<32.*32.)
    {
        const double Depth=std::sqrt(Bore.D2);
        const bool Inside=Bore.Row>=Portal+3 && Bore.Row<Exit-3;
        if(Inside)H=FMath::Max(H,FMath::Lerp(H,Bore.H+9.,Ease((31.-Depth)/18.)));
        if(Depth<11.5)Code=Inside?1:-1;
    }
    Roof.Add(Code);
    const int32 Id=B.Vertex(FVector(X*100.,Y*100.,H*100.),FVector::ZeroVector,Paint(0));
    Lookup.Add(Key,Id);
    return Id;
}

void Divide(int32 X,int32 Y,int32 Span)
{
    if(Span>4)
    {
        const int32 H=Span/2;
        FNear N=Near(X+H,Y+H);
        Find(Spans.Num()-1,X+H,Y+H,N,true);
        // A 3:1 distance threshold ensures adjacent tiles differ at most
        // by one refinement level. Resolve the harbour cliffs and lakes too.
        bool Refine=Span>256||N.D2<FMath::Square(3.*Span);
        const int32 Buffer=3*Span;
        Refine|=Span>32&&X+H>=-1450-Buffer&&X+H<=1900+Buffer&&std::abs(Y+H)<=1700+Buffer;
        Refine|=Span>64&&X+H<=Buffer&&std::abs(Y+H)<2200+Buffer;
        for(const auto& Lake:Lakes)
        {
            const double Limit=Lake.L*1.52+3.*Span;
            if(Span>32&&std::abs(X+H-Lake.Mid.X)<Limit&&std::abs(Y+H-Lake.Mid.Y)<Limit)
                Refine=true;
        }
        if(Refine)
        {
            Divide(X,Y,H);Divide(X+H,Y,H);
            Divide(X,Y+H,H);Divide(X+H,Y+H,H);
            return;
        }
    }
    Corner(X,Y);Corner(X+Span,Y);
    Corner(X+Span,Y+Span);Corner(X,Y+Span);
    Tiles.Add({X,Y,Span});
}

void Landscape()
{
    Reservoir(4785,260.,432.,220.);
    Reservoir(6860,-367.,550.,328.);
    Reservoir(8360,-230.,386.,195.);
    Reservoir(10700,-352.,505.,313.);
    Reservoir(12300,200.,300.,166.);
    Reservoir(14100,354.,480.,292.);
    Reservoir(17270,273.,528.,221.);
    Reservoir(19380,-330.,742.,275.);
    Reservoir(22020,295.,568.,247.);
    const FSpan& Extent=Spans.Last();
    Lookup.Reserve(155000);
    Tiles.Reserve(144000);
    const int32 X0=FMath::FloorToInt32((Extent.MinX-6800.)/1024.)*1024;
    const int32 Y0=FMath::FloorToInt32((Extent.MinY-5900.)/1024.)*1024;
    for(int32 X=X0;X<=Extent.MaxX+6200;X+=1024)
    for(int32 Y=Y0;Y<=Extent.MaxY+6200;Y+=1024)
        Divide(X,Y,1024);
    const auto Face=[&](int32 A,int32 C,int32 D)
    {
        // Cut the two mouth sections where the roof meets the approach.
        // The lined portal and rock wings close these gaps from both sides.
        if(Roof[A]*Roof[C]<0 || Roof[A]*Roof[D]<0 || Roof[C]*Roof[D]<0)return;
        const FVector N=FVector::CrossProduct(B.Points[C]-B.Points[A],B.Points[D]-B.Points[A]).GetSafeNormal();
        B.Normals[A]+=N; B.Normals[C]+=N; B.Normals[D]+=N;
        B.Face(A,C,D);
    };
    for(const FTile& Cell:Tiles)
    {
        const int32 H=Cell.Span/2,X=Cell.X+H,Y=Cell.Y+H;
        int32 Corners[8],Count=0;
        const auto Pick=[&](int32 U,int32 V)
        {
            if(const auto* K=Lookup.Find(FIntPoint(X+H*U,Y+H*V)))Corners[Count++]=*K;
        };
        Pick(-1,-1);Pick(0,-1);Pick(1,-1);Pick(1,0);
        Pick(1,1);Pick(0,1);Pick(-1,1);Pick(-1,0);
        if(Count==4)
        {
            Face(Corners[0],Corners[1],Corners[2]);
            Face(Corners[0],Corners[2],Corners[3]);
        }
        else
        {
            const int32 Middle=Corner(X,Y);
            for(int32 J=0;J<Count;++J)Face(Middle,Corners[J],Corners[(J+1)%Count]);
        }
    }
    Tiles.Empty();Roof.Empty();
    // Replace geometry indices with elevations in millimetres while the
    // landscape is still resident. Reuse the same hash table for planting.
    for(auto& Entry : Lookup)
        Entry.Value=FMath::RoundToInt32(B.Points[Entry.Value].Z*10.);
    for(int32 I=0;I<B.Points.Num();++I)
    {
        const FVector Q=B.Points[I]*.01;
        const FVector Surface=B.Normals[I].GetSafeNormal();
        B.Normals[I]=Surface;
        const double A=GroundPatch(.042*Q.X+.071*Q.Y,.076*Q.Y);
        const double D=GroundPatch(.009*Q.X,.011*Q.Y);
        const double Pale=GroundPatch(.0014*Q.X,.0019*Q.Y);
        const double Summit=Ease((Q.Z-575.)/330.);
        const double Outcrop=Ease((.92-Surface.Z+.17*A+.15*D-.12)/.42);
        const double Fleck=.48*A+.52*D;
        const FColor Green=Mix(Paint(0x28573e),Paint(0x9cb255),Fleck);
        const FColor Heath=Mix(Paint(0x5d673a),Paint(0xc9b374),Fleck);
        const FColor Granite=Mix(Paint(0x414853),Paint(0xaaa695),Fleck);
        FColor Color=Mix(Mix(Green,Heath,Summit),Granite,Outcrop);
        const double Drift=Ease((Q.Z-1090.+66.*A-92.*Pale)/111.)*Ease((Surface.Z-.43)/.39);
        Color=Mix(Color,Paint(0xd4dfe5),Drift);
        Color.A=0;
        B.Colors[I]=Color;
    }
}

void Fjord()
{
    // Water planes are level. Their irregular edges come from the banks.
    const auto Water=[&](FVector Mid,FVector U,FVector V,double L,double W)
    {
        constexpr int32 Nx=88,Ny=38;
        for(int32 I=0;I<=Nx;++I)
        for(int32 J=0;J<=Ny;++J)
        {
            const double X=2.*I/Nx-1., Y=2.*J/Ny-1.;
            const FVector Q=Mid+U*(X*L)+V*(Y*W);
            const double Reflection=.45+.23*std::cos(Y*3.3)+.11*std::sin(Y*8.6+X*3.2)+R()*.18;
            const int32 K=B.Vertex(Q*100.,Up,Mix(Paint(0x173952),Paint(0x4e9eae),Reflection));
            if(I<Nx&&J<Ny&&(Mid.Z==0.||X*X+Y*Y<=1.))
            {
                B.Face(K,K+Ny+1,K+Ny+2);B.Face(K,K+Ny+2,K+1);
            }
        }
        for(int32 J=0;J<420;++J)
        {
            const double X=R()*2.-1.,Y=R()*2.-1.;
            if(Mid.Z>0.&&X*X+Y*Y>.84)continue;
            const FVector Q=(Mid+U*(X*L)+V*(Y*W)+Up*.035)*100.;
            const FVector Line=U*(135.+780.*R());
            B.Tri(Q-Line,Q+Line,Q+V*(10.+R()*32.),Paint(0x81bdc8,.74+.33*R()));
        }
    };
    Water(FVector(-3410.,0.,0.),FVector::ForwardVector,FVector::RightVector,3404.,1940.);
    for(const auto& Lake:Lakes)
        Water(Lake.Mid,Lake.U,Lake.V,Lake.L*1.22,Lake.W*1.22);
    // Split glacial runoff into several threads, over a dark granite ledge
    // facing the quay. Thickening the toe gives it a misty shelf of foam.
    constexpr int32 Steps=58;
    FVector Centre[Steps+1];
    for(int32 K=0;K<=Steps;++K)
    {
        const double X=-220.+8.*std::sin(K*.21);
        const double Y=-435.-K*13.;
        const double Z=Height(X,Y,Near(X,Y));
        Centre[K]=FVector(X,Y,Z+22.-45.*Ease((K-Steps+4.)/4.))*100.;
        if(K>0)Centre[K].Z=FMath::Max(Centre[K].Z,Centre[K-1].Z+56.);
    }
    Centre[0].Z=-180.;
    for(int32 J=0;J<12;++J)
    {
        const double Drift=R()*2000.-1000.;
        const double Width=32.+R()*206.;
        const auto Falls=[&](int32 K)
        {
            const double T=double(K)/Steps;
            return Centre[K]+FVector(Drift+145.*std::sin(T*8.+J*.14)+95.*R(),0.,0.);
        };
        FVector A=Falls(0);
        for(int32 K=1;K<=Steps;++K)
        {
            const FVector C=Falls(K),W=FVector::ForwardVector*Width*(1.35-.92*K/Steps);
            B.Quad(A-W,C-W,C+W,A+W,Paint(0xd4f1f5,.78+.22*R()));
            A=C;
        }
    }
}
