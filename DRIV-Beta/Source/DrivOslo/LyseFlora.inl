// Use the game's existing foliage and granite models if packaged. Every
// species has one instance batch with an independent distance limit. The
// fallback landscape remains rideable without the optional nature pack.
struct FSpecies
{
    UStaticMesh* Mesh=nullptr;
    FVector Root=FVector::ZeroVector;
    double HeightCm=0.,Radius=0.;
    TArray<FTransform> Instances;

    void Read(const TCHAR* Name,bool Stone=false)
    {
        const FString Package=FString::Printf(TEXT("/Game/Stylized_PBR_Nature/%s/Assets/%s"),
                                             Stone?TEXT("Rocks"):TEXT("Foliage"),Name);
        if(!FPackageName::DoesPackageExist(Package))return;
        const FString Asset=Package+TEXT(".")+Name;
        UStaticMesh* M=LoadObject<UStaticMesh>(nullptr,*Asset,nullptr,LOAD_NoWarn);
        if(!M)return;
        const FBox Bounds=M->GetBoundingBox();
        const FVector Size=Bounds.GetSize();
        if(Size.ContainsNaN()||Size.X<.1||Size.Y<.1||Size.Z<.1)return;
        Mesh=M;
        Root=Bounds.GetCenter();Root.Z=Bounds.Min.Z;
        HeightCm=Size.Z;
        Radius=.5*Size.Size2D();
    }
    bool Place(FVector Centre,double H,double Width,double Yaw,double Bury)
    {
        if(!Mesh||H<1.||Width<1.||Instances.Num()>=48000)return false;
        const double XY=FMath::Min(H/HeightCm,Width/Radius);
        const double Z=FMath::Min(H/HeightCm,XY*1.32);
        const FQuat TurnAway(Up,Yaw);
        const FVector Scale(XY,XY,Z);
        const FVector Base=Centre-Up*(Bury*Z*HeightCm);
        Instances.Emplace(TurnAway,Base-TurnAway.RotateVector(Root*Scale),Scale);
        return true;
    }
    void Submit(UProceduralMeshComponent* Parent,int32 Visibility,bool Shadows)
    {
        if(!Mesh||Instances.IsEmpty())return;
        auto* C=NewObject<UHierarchicalInstancedStaticMeshComponent>(Parent->GetOwner());
        C->SetupAttachment(Parent);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetStaticMesh(Mesh);
        C->SetCullDistances(Visibility*3/4,Visibility);
        C->SetCastShadow(Shadows);
        C->AddInstances(Instances,false,false,false);
        C->RegisterComponent();
        Instances.Empty();
    }
};
FSpecies Trees[3], Rocks[2], Grass,Bush,Fern;
void PrepareNature()
{
    Trees[0].Read(TEXT("SM_Pine_Tree_1"));
    Trees[1].Read(TEXT("SM_Pine_Tree_3"));
    Trees[2].Read(TEXT("SM_Common_Tree_03"));
    Grass.Read(TEXT("SM_Grass")); Bush.Read(TEXT("SM_Bush")); Fern.Read(TEXT("SM_Fern"));
    Rocks[0].Read(TEXT("SM_S_Rock_01"),true);
    Rocks[1].Read(TEXT("SM_S_Rock_04"),true);
}
void AddNature()
{
    for(auto& Model : Trees)Model.Submit(Land,99800,true);
    for(auto& Model : Rocks)Model.Submit(Land,52000,true);
    Grass.Submit(Land,11600,false);
    Bush.Submit(Land,23400,true);
    Fern.Submit(Land,14900,false);
}

// Snap the stems to rendered vertices. One occupied node cannot be picked
// twice. This also respects the terrain LOD changes on the slopes.
bool Node(FVector& A,FNear& N)
{
    for(int32 Step:{4,8,16,32})
    {
        const FIntPoint Key(Step*FMath::RoundToInt32(A.X/Step),Step*FMath::RoundToInt32(A.Y/Step));
        const int32* Z=Lookup.Find(Key);
        if(!Z)continue;
        A=FVector(double(Key.X),double(Key.Y),*Z*.001);
        N=Near(A.X,A.Y);
        if(N.D2<38.||Tunnel(N.Row)||A.Z<.3)return false;
        Lookup.Remove(Key);
        return true;
    }
    return false;
}

void Verge(int32 I)
{
    if(Tunnel(I))return;
    const double Altitude=P[I].Z;
    const double Growth=GroundPatch(I*.034,.54);
    const double Side=R()>.5?-1.:1.;
    if(Growth>.27)
    {
        for(int32 J=0;J<3;++J)
        {
            const double Offset=3.97+.45*R();
            const FVector A=At(I,Side*Offset,-.151)+Axis(I)*(.5-R())*167.;
            Grass.Place(A,21.+36.*R(),46.,R()*Turn,.07);
        }
    }
    if(I%3==1&&Growth>.44)
    {
        const FVector Base=At(I,Side*4.21,-.20);
        if(Altitude<648.&&R()<.57)Fern.Place(Base,43.+27.*R(),56.,R()*Turn,.11);
        else Bush.Place(Base,45.+84.*R(),79.,R()*Turn,.14);
    }
    if(!(I%4)&&I>169)
    {
        FVector A=At(I,Side*(7.5+12.*R()))*.01;
        FNear N;
        if(!Node(A,N))return;
        const double Width=FMath::Min(675.,(std::sqrt(N.D2)-3.81)*91.);
        const bool Crag=Altitude>720.||A.Z>P[I].Z+.85;
        if(Crag||R()>.65)
            Rocks[I%3?1:0].Place(A*100.,Width*(.54+.62*R()),Width,Turn*R(),.38);
        else Bush.Place(A*100.,82.+112.*R(),Width,Turn*R(),.21);
    }
}
