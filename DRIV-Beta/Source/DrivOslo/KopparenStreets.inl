// Included inside DrivScenery::Fosen. All xy pairs use the route's local
// centimetre frame. The exported route itself is excluded from this mesh.
// These non-colliding links do not contribute to cycling distance or grade.
namespace Streets
{
struct FNode { int32 X,Y; };
struct FLink
{
    int32 First,Count,Kind,Station,Detail,Bridge;
    int32 MinX,MaxX,MinY,MaxY;
};
#include "KopparenStreetMap.inl"

// Inferred widths for county roads, municipal streets, private drives,
// cycle tracks, footpaths, divided approaches and the roundabout.
static constexpr double Radius[]={293.,257.,179.,137.,102.,211.,369.};
static const FVector Island(-28759.,-6156.,0.);

static bool Occupied(const FVector& P)
{
    const double X=P.X-Island.X,Y=P.Y-Island.Y;
    if(X*X+Y*Y<1900.*1900.)return true;
    for(const FLink& Road:Links)
    {
        const double Margin=Radius[Road.Kind]+83.;
        if(P.X<Road.MinX-Margin || P.Y<Road.MinY-Margin ||
           P.X>Road.MaxX+Margin || P.Y>Road.MaxY+Margin)continue;
        for(int32 I=1;I<Road.Count;++I)
        {
            const FNode& A=Nodes[Road.First+I-1];
            const FNode& B=Nodes[Road.First+I];
            const double U=P.X-A.X,V=P.Y-A.Y,Dx=B.X-A.X,Dy=B.Y-A.Y;
            const double T=Clamp01((U*Dx+V*Dy)/(Dx*Dx+Dy*Dy));
            const double A1=U-T*Dx,B1=V-T*Dy;
            if(A1*A1+B1*B1<Margin*Margin)return true;
        }
    }
    return false;
}

// The measured circular alignment is centred at E 244095.90 N 7081035.78.
// Use separate radial strips for the granite ramp, kerb and planted centre.
static void Roundabout(const FScene& W)
{
    constexpr int32 N=72;
    const FVector Centre=W.Surface(Island)+Up*53.;
    const auto RingPoint=[&](int32 I,double R,double Height)
    {
        return W.Surface(Island+Radial(Turn*I/N)*R)+Up*Height;
    };
    for(int32 I=0;I<N;++I)
    {
        const FVector A=RingPoint(I,1082.,7.),B=RingPoint(I+1,1082.,7.);
        const FVector C=RingPoint(I,1061.,14.),D=RingPoint(I+1,1061.,14.);
        const FVector E=RingPoint(I,926.,17.),F=RingPoint(I+1,926.,17.);
        const FVector G=RingPoint(I,910.,30.),H=RingPoint(I+1,910.,30.);
        const FVector J=RingPoint(I,824.,35.),K=RingPoint(I+1,824.,35.);
        W.Batch.Quad(A,B,D,C,Paint(0xb8b7ae));
        W.Batch.Quad(C,D,F,E,Paint(I%3 ? 0x8b8e8a : 0x92948f));
        W.Batch.Quad(E,F,H,G,Paint(0xc4c2b5));
        W.Batch.Quad(G,H,K,J,Paint(0x767744));
        W.Batch.Tri(Centre,J,K,Paint(0x71874d));
    }

    // Tapered raised dividers between the paired approaches. Keep the
    // traversed side clear even where the route has been smoothed.
    const auto Splitter=[&](FVector Nose,FVector Tail,double R)
    {
        const FVector X=(Tail-Nose).GetSafeNormal(),Y=FVector::CrossProduct(Up,X);
        const FVector Points[]={Nose-X*75.,Nose-Y*R,Tail-Y*32.,Tail+X*63.,Tail+Y*32.,Nose+Y*R};
        for(const FVector& P:Points)if(W.Clearance(P)<4.1)return;
        const FVector Mid=W.Surface((Nose+Tail)*.5)+Up*20.;
        for(int32 I=0;I<6;++I)
        {
            const FVector A=W.Surface(Points[I]),B=W.Surface(Points[(I+1)%6]);
            W.Batch.Quad(A-Up*13.,B-Up*13.,B+Up*19.,A+Up*19.,Paint(0xbdbcb6));
            W.Batch.Tri(Mid,A+Up*19.,B+Up*19.,Paint(0x98978c));
        }
    };
    Splitter(FVector(-26760.,-5140.,0.),FVector(-25410.,-4370.,0.),134.);
    Splitter(FVector(-28210.,-7960.,0.),FVector(-27190.,-9280.,0.),122.);
    Splitter(FVector(-30500.,-7410.,0.),FVector(-31410.,-8400.,0.),115.);
    Splitter(FVector(-29820.,-4360.,0.),FVector(-30960.,-2500.,0.),146.);
}

static void DrawLink(const FScene& W,const FLink& Road)
{
    const bool bWalk=Road.Kind==3 || Road.Kind==4;
    const bool bGravel=Road.Kind==2 && Road.Station>1650;
    const bool bRim=Road.Detail!=0;
    const int32 Columns=bRim ? (bWalk ? 4 : 5) : 3;
    const double Width=Radius[Road.Kind];
    const FColor Paving=Paint(bWalk ? 0x666b6e : (bGravel ? 0x968674 : 0x50565d));
    const FColor Border=Paint(bWalk ? 0x9e9e98 : (bGravel ? 0x80725d : 0x797b78));
    const auto At=[&](int32 I)
    {
        const FNode& Point=Nodes[Road.First+I];
        return FVector(Point.X,Point.Y,0.);
    };

    double Length=0.;
    for(int32 I=1;I<Road.Count;++I)Length+=(At(I)-At(I-1)).Size();
    const int32 Steps=1+int32(Length/153.);
    const double Ds=Length/Steps;
    int32 Next=1;
    double Start=0.,End=(At(1)-At(0)).Size();
    // Advance along the polyline at a uniform interval, carrying the
    // remainder across NVDB vertices. Both ends stay on their junctions.
    const auto Sample=[&](double D)
    {
        while(Next+1<Road.Count && End<D)
        {
            ++Next;
            Start=End;
            End+=(At(Next)-At(Next-1)).Size();
        }
        return At(Next-1)+(At(Next)-At(Next-1))*Clamp01((D-Start)/(End-Start));
    };
    const double BridgeStart=Road.Bridge ? W.Surface(At(0)).Z : 0.;
    const double BridgeEnd=Road.Bridge ? W.Surface(At(Road.Count-1)).Z : 0.;
    const double RoadEdge=Road.Station<1320 ? 3.5 : (Road.Station<4208 ? 2.55 : (Road.Station<4472 ? 2.21 : 1.85));
    FVector Back=At(0),P=Back;
    FVector Prev[5]={};
    for(int32 I=0;I<=Steps;++I)
    {
        const FVector Ahead=I==Steps ? P : Sample((I+1)*Ds);
        const FVector Axis=(Ahead-Back).GetSafeNormal();
        const FVector Across=FVector::CrossProduct(Up,Axis);
        const double Gap=bRim ? W.Clearance(P)-RoadEdge : 20.;
        const bool bMouth=!bWalk && Road.Kind<=2;
        const double Half=Width+(bMouth ? 86.*Ease((5.-Gap)/5.) : 0.);
        const double Kerb=bWalk ? 15. : 24.;
        const double Span[]={-Half,-Half+Kerb,0.,Half-Kerb,Half};
        // Overlap adjoining strips slightly. Different road classes get
        // distinct lifts to keep the surfaces stable through junctions.
        const FVector Root=P+Axis*(I==0 ? -39. : (I==Steps ? 39. : 0.));
        FVector Row[5]={};
        for(int32 J=0;J<Columns;++J)
        {
            const int32 Slot=bRim ? (bWalk && J>1 ? J+1 : J) : 2*J;
            const bool bOutside=Slot==0 || Slot==4;
            const FVector Q=Root+Across*Span[Slot];
            FVector V=W.Surface(Q);
            const double Local=Gap<7. ? W.Clearance(Q)-RoadEdge : Gap;
            const double Weight=Ease((Local+.28)/.65);
            double Lift=(bWalk ? 8.3 : 5.8)+.35*Road.Kind+.16*(Road.First%7);
            if(bOutside)Lift-=bRim ? 4.6 : 2.2;
            if(Road.Bridge)
            {
                V.Z=FMath::Max(V.Z,BridgeStart+(BridgeEnd-BridgeStart)*I/Steps);
                Lift+=1.;
            }
            V.Z+=Weight*Lift-(1.-Weight)*12.;
            Row[J]=V;
        }
        if(I>0)
        {
            for(int32 J=1;J<Columns;++J)
            {
                const bool bEdge=bRim && (J==1 || J==Columns-1);
                const FColor Colour=bEdge ? Border : (J==1 && !bRim ? Shade(Paving,.965) : Paving);
                W.Batch.Quad(Prev[J-1],Row[J-1],Row[J],Prev[J],Colour);
            }
            // Narrow white margins on through roads; shorter private access
            // lanes are unmarked. Avoid carrying paint onto the driving line.
            if(Road.Kind==0 && Gap>6.)
            {
                for(int32 J : {1,3})
                {
                    const FVector Offset=Across*(J==1 ? 10. : -10.),Lift=Up*1.25;
                    const FVector A=Prev[J]+Lift,B=Row[J]+Lift;
                    if(J==1) W.Batch.Quad(A,B,B+Offset,A+Offset,Paint(0xd8dbd2));
                    else W.Batch.Quad(A+Offset,B+Offset,B,A,Paint(0xd8dbd2));
                }
            }
            if(Road.Bridge)
            {
                for(int32 J : {0,Columns-1})
                {
                    const FVector A=Prev[J],B=Row[J];
                    const FColor Galvanised=Paint(0x929ea2);
                    if(J==0) W.Batch.Quad(A-Up*42.,B-Up*42.,B,A,Paint(0x787e7e));
                    else W.Batch.Quad(B-Up*42.,A-Up*42.,A,B,Paint(0x787e7e));
                    W.Batch.Pole(A,A+Up*108.,4.7,4.7,Galvanised,4);
                    W.Batch.Pole(A+Up*107.,B+Up*107.,5.8,5.8,Galvanised,4);
                    W.Batch.Pole(A+Up*55.,B+Up*55.,3.8,3.8,Galvanised,4);
                }
            }
        }
        for(int32 J=0;J<Columns;++J)Prev[J]=Row[J];
        Back=P;
        P=Ahead;
    }
}
} // namespace Streets

static bool OnStreet(const FVector& P)
{
    return Streets::Occupied(P);
}

static void BuildStreets(const FScene& W)
{
    Streets::Roundabout(W);
    for(const Streets::FLink& Road:Streets::Links)
        Streets::DrawLink(W,Road);
}
