#include "Solerna.h"
#include "DrivGameMode.h"
#include "DrivWindow.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "ProceduralMeshComponent.h"

bool FSolernaGraph::Load()
{
    TArray<uint8> Raw;
    const FString Folder=FPaths::ProjectContentDir()/TEXT("DrivData/Solerna");
    if(!FFileHelper::LoadFileToArray(Raw,*(Folder/TEXT("roads.bin"))) || Raw.Num()>32000000) return false;
    FMemoryReader R(Raw);
    auto Int=[&](){ int32 V=0; R<<V;return V; };
    auto String=[&](){
        const int32 Len=Int();
        if(Len<1 || Len>128 || R.Tell()+Len>Raw.Num()){R.SetError();return FString();}
        char Buf[129]={}; R.Serialize(Buf,Len);
        return FString(UTF8_TO_TCHAR(Buf));
    };
    if(Int()!=0x314e4c53) return false;
    int32 N=Int(),E=Int(),T=Int();
    if(N<3||N>512||E<16||E>1024||T!=10) return false;
    Exits.SetNum(N);
    for(int32 I=0;I<N;++I) Names.Add(String());
    for(int32 I=1;I<=E;++I)
    {
        auto& Road=Edges.AddDefaulted_GetRef();
        Road.A=Int();Road.B=Int();Road.Kind=Int();Road.Name=String();
        if(!Names.IsValidIndex(Road.A)||!Names.IsValidIndex(Road.B)||Road.A==Road.B||Road.Kind<0||Road.Kind>4) return false;
        const int32 Count=Int();
        if(Count<0||Count>32)return false;
        int32 End=0;
        for(int32 J=0;J<Count;++J)
        {
            int32 X=Int(),Y=Int();
            if(X<=End||Y<=X)return false;
            Road.Tunnels.Emplace(X,Y);End=Y;
        }
        const int32 Points=Int();
        if(Points<101||Points>60000||Points<=End||R.IsError()) return false;
        Road.P.Reserve(Points);
        for(int32 J=0;J<Points;++J)
        {
            const double X=Int()*.1,Y=Int()*.1,Z=Int()*.1;
            FVector V(X,Y,Z);
            if(R.IsError()||V.Size2D()>2200000.||Z<0.||Z>220000.1) return false;
            if(J>0 && (FMath::Abs((V-Road.P.Last()).Size2D()-200.)>2.||FMath::Abs(V.Z-Road.P.Last().Z)>32.))return false;
            Road.P.Add(V);
        }
        Exits[Road.A].Add(I); Exits[Road.B].Add(-I);
        for(int32 J=0;J<Points-1;J+=200)
        {
            const int32 K=FMath::Min(J+200,Points-1);
            Tiles.Add({I-1,J,K,Road.P[(J+K)/2]*.01});
        }
    }
    for(const auto& Junction:Exits)
    {
        if(Junction.Num()<2||Junction.Num()>5)return false;
        for(int32 Id:Junction) if(!Point(Id,0).Equals(Point(Junction[0],0),.1))return false;
    }
    for(int32 I=0;I<T;++I)
    {
        auto& Tour=Tours.AddDefaulted_GetRef();
        Tour.Title=String();Tour.Length=Int();Tour.Ascent=Int();
        const int32 Steps=Int();
        if(Steps<1||Steps>128)return false;
        double Total=0.;
        for(int32 K=0;K<Steps;++K)
        {
            const int32 Id=Int();
            if(!Id||Id < -E||Id>E||(K>0&&To(Tour.Way.Last())!=From(Id)))return false;
            Tour.Way.Add(Id);Total+=Edge(Id).Length();
        }
        if((I&&Tour.Length!=Total)||Total>500000.||(!I&&From(Tour.Way[0])!=0))return false;
    }
    if(R.IsError()||R.Tell()!=Raw.Num())return false;
    IndexTerrain();
    return true;
}

int32 FSolernaGraph::Options(int32 In,TArray<FSolernaChoice>& List) const
{
    List.Reset();
    FVector Axis=In ? Point(-In,0)-Point(-In,8) : Point(1,8)-Point(1,0);
    int32 Best=0;
    double Lowest=10.;
    for(int32 Id:Exits[In?To(In):0])
    {
        if(Id==-In)continue;
        const FVector V=Point(Id,8)-Point(Id,0);
        const double Angle=FMath::Atan2(Axis.X*V.Y-Axis.Y*V.X,Axis.X*V.X+Axis.Y*V.Y);
        List.Add({Id,Angle});
        const double Score=FMath::Abs(Angle)+(In&&Edge(Id).Kind!=Edge(In).Kind?.7:0.);
        if(Score<Lowest){Lowest=Score;Best=Id;}
    }
    List.Sort([](const FSolernaChoice& A,const FSolernaChoice& B){return A.Angle<B.Angle;});
    return Best;
}

bool ADrivPawn::SetIsland(int32 Id)
{
    if(!IslandMap||!IslandMap->Tours.IsValidIndex(Id-FSolernaGraph::Free))return false;
    RouteId=Id;
    Stream.Reset();
    Land->ClearAllMeshSections();Autumn->ClearAllMeshSections();
    for(auto& T:Tiles)T->ClearAllMeshSections();
    Island=MakeShared<FSolernaRide>();
    Island->Map=IslandMap;
    DemoWatts=250.;PanelMode=1;
    bGarage=bAtlas=false;CameraMode=0;
    TourError.Reset();
    ResetRide(0.);
    Animate(true);
    UE_LOG(LogTemp,Display,TEXT("SOLERNA ready %d %s %.0f m"),Id,*Tours[Id].Title,CourseLength());
    return true;
}

void ADrivPawn::ResetIsland(int32 StartEdge)
{
    auto& S=*Island;
    const auto& Route=S.Map->Tours[RouteId-FSolernaGraph::Free];
    S.Open=S.Launch=RouteId==FSolernaGraph::Free;
    S.Manual=false;S.StartStation=0.;S.LastNode=-1;S.LastGate=-100.;
    Path.Reset();UpLane.Reset();DownLane.Reset();
    MinHeight=3000.;MaxHeight=-1.;
    if(S.Open)
    {
        S.First=StartEdge?StartEdge:Route.Way[0];
        AddIslandEdge(S.First);
        S.Map->Options(0,S.Choices);
        S.Chosen=S.First;
    }
    else for(int32 E:Route.Way) AddIslandEdge(E);
    MaxHeight=FMath::Max(MinHeight+1.,MaxHeight);
}

// Ride around a corner inside the paved intersection, retaining the
// authored station and grade. No reload or camera cut at a junction.
void ADrivPawn::AddIslandEdge(int32 Id)
{
    auto& S=*Island;
    const auto& G=*S.Map;
    const int32 Join=Path.Num()-1;
    const bool Uturn=Join>=0&&S.Current==-Id;
    S.StartStation=FMath::Max(0.,Join*2.);
    const auto& Road=G.Edge(Id);
    Path.Reserve(Path.Num()+Road.P.Num());UpLane.Reserve(Path.Num()+Road.P.Num());
    for(int32 J=Join<0?0:1;J<Road.P.Num();++J)
    {
        const FVector V=G.Point(Id,J);
        Path.Add(V);
        MinHeight=FMath::Min(MinHeight,V.Z*.01);MaxHeight=FMath::Max(MaxHeight,V.Z*.01);
        FVector Tangent=G.Point(Id,FMath::Min(J+1,Road.P.Num()-1))-G.Point(Id,FMath::Max(J-1,0));
        FVector Right=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
        UpLane.Add(V+152.*Right-FVector::UpVector*.58);
    }
    if(Join>=0)
    {
        const FVector C=Path[Join];
        const FVector In=(C-Path[Join-6]).GetSafeNormal2D();
        const FVector Out=(Path[Join+6]-C).GetSafeNormal2D();
        const FVector R=FVector::CrossProduct(FVector::UpVector,In);
        const double Cross=In.X*Out.Y-In.Y*Out.X;
        const double Dot=In.Dot(Out);
        if(Uturn||Dot<-.89)
        {
            // Enter a small turning circle on the apron. Cubic endpoint
            // tangents also keep the camera stable for a full reversal.
            FVector A=UpLane[Join-4],B=UpLane[Join+4];
            for(int32 J=-3;J<=3;++J){
                double U=(J+4)/8.,V=1.-U;
                UpLane[Join+J]=A*V*V*V+(A+In*1220.)*3.*U*V*V+(B-Out*1220.)*3.*U*U*V+B*U*U*U;
            }
        }
        else
        {
            const double Bias=152.*Cross/(1.+Dot);
            const FVector Pivot=C-In*Bias+R*152.-FVector::UpVector*.58;
            for(int32 J=-5;J<=5;++J)
            {
                const double U=(J+6)/12.,V=1.-U;
                UpLane[Join+J]=UpLane[Join-6]*V*V+Pivot*(2.*U*V)+UpLane[Join+6]*U*U;
            }
        }
    }
    S.Current=Id;
    S.Chosen=G.Options(Id,S.Choices);S.Manual=false;
}

void ADrivPawn::IslandInput(APlayerController* PC)
{
    auto& S=*Island;
    if(!S.Open || bGarage || bAtlas || Dock.Asking() || Metres<S.LastGate)return;
    int32 Clicked=-1;
    float X,Y;
    if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)&&PC->GetMousePosition(X,Y)){
        int32 W,H;
        PC->GetViewportSize(W,H);
        const float Zoom=DrivWindow::ScaleFor(W,H);
        const float U=X/Zoom-W/Zoom+332.f,V=Y/Zoom-335.f;
        if(U>=9.f&&U<=295.f&&V>=0.f&&FMath::Fmod(V,49.f)<44.f)Clicked=int32(V/49.f);
    }
    const FKey K[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    for(int32 I=0;I<S.Choices.Num();++I)
    {
        if(Clicked!=I&&!PC->WasInputKeyJustPressed(K[I]))continue;
        const int32 Pick=S.Choices[I].Id;
        if(S.Launch)ResetIsland(Pick);
        else {S.Chosen=Pick;S.Manual=true;}
        UpdateGrade();
        return;
    }
    if(!S.Launch && PC->WasInputKeyJustPressed(EKeys::U))
    {
        S.Chosen=-S.Current;
        S.Manual=true;
    }
}

void ADrivPawn::ChooseIslandTurn()
{
    auto& S=*Island;
    if(!S.Open)return;
    if(S.Launch)
    {
        S.Launch=false;
        S.Chosen=S.Map->Options(S.Current,S.Choices);
    }
    if(CourseLength()-Metres>32.)return;
    S.LastGate=CourseLength();
    S.LastNode=S.Map->To(S.Current);
    // Bound memory independently of the length of a free ride. Retain
    // ample approach for the camera, AI riders and grade look-behind.
    if(Metres>80000.)
    {
        const int32 Trim=int32(Metres*.5)-300;
        Path.RemoveAt(0,Trim,EAllowShrinking::No);
        UpLane.RemoveAt(0,Trim,EAllowShrinking::No);
        Metres-=2.*Trim;
        if(Session.Progress.bStarted)Session.Progress.Last=Metres;
        S.LastGate-=2.*Trim;
        MinHeight=3000.;MaxHeight=-1.;
        for(const FVector& V:Path){MinHeight=FMath::Min(MinHeight,V.Z*.01);MaxHeight=FMath::Max(MaxHeight,V.Z*.01);}
    }
    AddIslandEdge(S.Chosen);
    MaxHeight=FMath::Max(MinHeight+1.,MaxHeight);
}
