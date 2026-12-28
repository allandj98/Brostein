// Optional local static trees, one instanced component per model. Populate
// Content/DrivNature/FabTrees.csv with e.g. spruce,/Game/DrivNature/SM_Gran.SM_Gran.
// The built-in geometry is always available without an extra content pack.
struct FForestModels
{
#if __has_include("Components/HierarchicalInstancedStaticMeshComponent.h")
    struct FEntry
    {
        UHierarchicalInstancedStaticMeshComponent* Component=nullptr;
        FVector Pivot=FVector::ZeroVector;
        double Height=0., Radius=0.;
        TArray<FTransform> Transforms;
    };
    TArray<FEntry> Species[2];

    void Read(UProceduralMeshComponent* Parent)
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("DrivNature/FabTrees.csv");
        if (!FPaths::FileExists(File)) return;
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*File)) return;
        for (const FString& Row:Rows)
        {
            FString Name,Ref;
            if (!Row.Split(TEXT(","),&Name,&Ref)) continue;
            Name.TrimStartAndEndInline(); Ref.TrimStartAndEndInline();
            const int32 Type=Name.Equals(TEXT("spruce"),ESearchCase::IgnoreCase)?0:
                (Name.Equals(TEXT("birch"),ESearchCase::IgnoreCase)?1:-1);
            if (Type<0 || !Ref.StartsWith(TEXT("/Game/")) || Ref.Contains(TEXT(".."))) continue;
            if (Species[Type].Num()>=6) continue;
            if (!Ref.Contains(TEXT("."))) Ref+=TEXT(".")+FPaths::GetCleanFilename(Ref);
            UStaticMesh* Model=LoadObject<UStaticMesh>(nullptr,*Ref,nullptr,LOAD_NoWarn);
            if (!Model)
            {
                UE_LOG(LogTemp,Warning,TEXT("DRIV: Missing optional tree %s"),*Ref);
                continue;
            }
            const FBox Box=Model->GetBoundingBox();
            const FVector Span=Box.GetSize();
            if (Span.ContainsNaN() || Span.Z<1. || Span.X<1. || Span.Y<1.) continue;
            auto* Part=NewObject<UHierarchicalInstancedStaticMeshComponent>(Parent->GetOwner());
            Part->SetupAttachment(Parent);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            if (!Part->SetStaticMesh(Model)) continue;
            Part->SetCullDistances(42800,48000);
            FEntry& Entry=Species[Type].Emplace_GetRef();
            Entry.Component=Part;
            Entry.Height=Span.Z;
            // Retain an artist's stem-centred pivot if it lies in the box.
            Entry.Pivot=FVector(FMath::Clamp(0.,Box.Min.X,Box.Max.X),
                                FMath::Clamp(0.,Box.Min.Y,Box.Max.Y),Box.Min.Z);
            const double DX=FMath::Max(Box.Max.X-Entry.Pivot.X,Entry.Pivot.X-Box.Min.X);
            const double DY=FMath::Max(Box.Max.Y-Entry.Pivot.Y,Entry.Pivot.Y-Box.Min.Y);
            Entry.Radius=std::sqrt(DX*DX+DY*DY);
        }
    }

    bool Place(bool Birch,const FVector& Base,double H,double Width,double Yaw)
    {
        TArray<FEntry>& Choices=Species[Birch?1:0];
        if (Choices.IsEmpty()) return false;
        const int32 Choice=int32(std::abs(Yaw*831.))%Choices.Num();
        FEntry& Entry=Choices[Choice];
        const double Scale=H/Entry.Height;
        // Never enlarge an articulated crown beyond the checked planting
        // radius. Broad young trees stay low instead of turning into spires.
        const double Exposure=std::sin(.0041*Base.X+.0027*Base.Y+Yaw*3.7);
        const double XY=FMath::Min(Scale*(1.08+.075*Exposure),Width*1.09/Entry.Radius);
        if (XY<Scale*.33) return false;
        const double HeightScale=FMath::Min(Scale,XY*((Birch?1.35:1.19)+.106*Exposure));
        const FQuat Orientation(ZAxis,Yaw);
        const FVector Size(XY,XY,HeightScale);
        const FVector Offset=Orientation.RotateVector(Entry.Pivot*Size);
        Entry.Transforms.Emplace(Orientation,Base-Offset,Size);
        return true;
    }

    void Commit()
    {
        for (auto& Choices:Species)
            for (FEntry& Entry:Choices)
            {
                if (Entry.Transforms.IsEmpty()) continue;
                Entry.Component->AddInstances(Entry.Transforms,false,false,false);
                Entry.Component->RegisterComponent();
                UE_LOG(LogTemp,Display,TEXT("DRIV: Placed %d optional tree instances"),Entry.Transforms.Num());
                Entry.Transforms.Reset();
            }
    }
#else
    // Engine-free geometry checks use only the procedural artists' assets.
    void Read(UProceduralMeshComponent*) {}
    bool Place(bool,const FVector&,double,double,double) { return false; }
    void Commit() {}
#endif
};
