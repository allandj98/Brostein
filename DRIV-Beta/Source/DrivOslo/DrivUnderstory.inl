// Local Fab meshes complement the existing seasonal ground cover. Use a
// separate seed so that adding the pack cannot move a tree or a landmark.
#if __has_include("Components/HierarchicalInstancedStaticMeshComponent.h")
struct FVergeSpecies
{
    UStaticMesh* Mesh=nullptr;
    FVector Root=FVector::ZeroVector;
    double Height=0.,Radius=0.;
    TArray<FTransform> Instances;

    void Read(const TCHAR* Folder,const TCHAR* Name)
    {
        const FString Package=FString::Printf(TEXT("/Game/Stylized_PBR_Nature/%s/Assets/%s"),Folder,Name);
        if (!FPackageName::DoesPackageExist(Package)) return;
        const FString Ref=Package+TEXT(".")+Name;
        UStaticMesh* Model=LoadObject<UStaticMesh>(nullptr,*Ref,nullptr,LOAD_NoWarn);
        if (!Model) return;
        const FBox Bounds=Model->GetBoundingBox();
        const FVector Span=Bounds.GetSize();
        if (Span.ContainsNaN() || Span.X<.1 || Span.Y<.1 || Span.Z<.1) return;
        Mesh=Model;
        Height=Span.Z;
        Radius=.5*std::sqrt(Span.X*Span.X+Span.Y*Span.Y);
        Root=Bounds.GetCenter();
        Root.Z=Bounds.Min.Z;
    }

    int32 Draw(UProceduralMeshComponent* Parent,int32 VisibleCm,bool Cast) const
    {
        if (!Mesh || Instances.IsEmpty()) return 0;
        auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(Parent->GetOwner());
        Batch->SetupAttachment(Parent);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        if (!Batch->SetStaticMesh(Mesh)) return 0;
        Batch->SetCastShadow(Cast);
        Batch->SetCullDistances(VisibleCm*3/4,VisibleCm);
        Batch->AddInstances(Instances,false,false,false);
        Batch->RegisterComponent();
        return Instances.Num();
    }
};

static void PlantUnderstory(const FAutumn& Grove,UProceduralMeshComponent* Parent)
{
    const FDrivRoadFrame& Bank=Grove.Bank;
    FVergeSpecies Grass,Clover,Fern,Bush,Rocks[3];
    Grass.Read(TEXT("Foliage"),TEXT("SM_Grass"));
    Clover.Read(TEXT("Foliage"),TEXT("SM_Clover"));
    Fern.Read(TEXT("Foliage"),TEXT("SM_Fern"));
    Bush.Read(TEXT("Foliage"),TEXT("SM_Bush"));
    Rocks[0].Read(TEXT("Rocks"),TEXT("SM_S_Rock_01"));
    Rocks[1].Read(TEXT("Rocks"),TEXT("SM_S_Rock_04"));
    Rocks[2].Read(TEXT("Rocks"),TEXT("SM_S_Rock_08"));
    if (!Grass.Mesh && !Clover.Mesh && !Fern.Mesh && !Bush.Mesh &&
        !Rocks[0].Mesh && !Rocks[1].Mesh && !Rocks[2].Mesh) return;

    FRandomStream Local(5613087);
    const auto R=[&](){ return double(Local.FRand()); };
    int32 SummitCount=0;
    const auto Place=[&](FVergeSpecies& Species,double S,double Offset,double H,
                         double Spread,double Bury,bool Stone=false)
    {
        const double Yaw=Circle*R();
        if (!Species.Mesh || S<0. || S>Bank.Length+1.) return;
        const double D=Bank.Start+S,A=std::abs(Offset);
        const bool Right=Offset>0.;
        // The paved walk and the parking lane are separate from the road.
        if (Right && D<3461.) return;
        if (!Right && S>Bank.Length-3. && S<Bank.Length+47.) return;
        if (Right && std::abs(D-5558.)<3.2) return;
        if (FDrivRoadFrame::InRockCut(D,Offset)) return;
        if (FDrivRoadFrame::Clearing(D,Offset) && (H>38. || Stone || A>5.65)) return;
        if (!Right && Bank.NearRail(S) && H>40. && A<5.35) return;

        // Limit both footprint and height from the actual asset bounds.
        // Leave space for wind motion, even along the tighter inside bends.
        const double XY=FMath::Min(H/Species.Height,Spread/Species.Radius);
        const double Z=FMath::Min(H/Species.Height,XY*(Stone?1.12:1.45));
        const double Margin=(XY*Species.Radius+.25*Z*Species.Height)*.01;
        if (A-Margin<3.77 || ArenaPaving50(D,Offset,Margin) || !Bank.Fits(S,Offset,Margin) ||
            FDrivJunctions::Blocks(D,Offset,Margin) || Grove.Sites.Occupied(S,Offset,Margin)) return;
        const FVector P=Bank.Ground(S,Offset);
        if (Bank.bHasLake && D>4860. && D<5450. && Bank.LakeRadiusSquared(P)<1.14) return;
        // Sample the same two-metre triangulated strip used by the renderer.
        // Grass mats follow the bank. A bush grows more upright on a slope.
        const FVector Along=Bank.Ground(S+.14,Offset)-P;
        const FVector Across=Bank.Ground(S,Offset+.14)-P;
        FVector Normal=FVector::CrossProduct(Along,Across).GetSafeNormal();
        if (Normal.Z<.70) return;
        if (H>53. && !Stone) Normal=(Normal+ZAxis*1.8).GetSafeNormal();
        const FQuat Rotation=FQuat::FindBetweenNormals(ZAxis,Normal)*FQuat(ZAxis,Yaw);
        const FVector Size(XY,XY,Z);
        const FVector Anchor=P-ZAxis*(.8+Bury*Z*Species.Height);
        Species.Instances.Emplace(Rotation,Anchor-Rotation.RotateVector(Species.Root*Size),Size);
        if (D>=5100. && S<=Bank.Length) ++SummitCount;
    };

    for (int32 Side=-1; Side<=1; Side+=2)
    {
        // Progress from close-cropped clover at the asphalt to taller fans,
        // small shrubs and broken stone farther up the bank. Leave occasional
        // stretches of open grass so individual drifts read from the saddle.
        for (double S=3.+R()*4.;S<Bank.Length+70.;)
        {
            const bool High=S>=5070.;
            const double Gap=High?2.7+3.6*R():4.3+6.1*R();
            const double Centre=S;
            S+=Gap;
            if (Side>0 && Centre<3459.) continue;
            const double Patch=.5+.29*std::sin(.072*Centre+Side)+.21*std::cos(.188*Centre-Side);
            if (Patch<.23 && R()>(High?.68:.34)) continue;
            const double Run=Gap*(.49+.34*R());
            const double Verge=4.18+.72*R(),Drift=.24*(R()-.5);
            const double Tuft=20.+10.*Patch+9.*R();
            const int32 Stems=int32((High?43.:23.)*(.73+.58*Patch));
            for (int32 J=0;J<Stems;++J)
            {
                const double T=(R()+R()-1.)*Run;
                const double A=FMath::Max(4.13,Verge+T*Drift+1.67*R()*R()-.27);
                const double H=Tuft*(.70+.59*R())*FMath::Clamp((A-3.56)*.91,.61,1.16);
                Place(Grass,Centre+T,Side*A,H,31.+R()*16.,.095);
                if ((J%3)==0)
                    Place(Clover,Centre+T+.24,Side*(4.08+.88*R()),11.+R()*14.,29.,.075);
            }
            const double Outer=5.18+1.85*R();
            const int32 Fans=int32(2.+R()*5.+Patch*3.);
            for (int32 J=0;J<Fans;++J)
                Place(Fern,Centre+(R()-.5)*Run,Side*(Outer-.59+R()*1.17),
                      35.+R()*40.,57.+R()*19.,.10);
            if (Patch>.37 && R()<(High?.85:.53))
            {
                const int32 Count=2+int32(R()*3.);
                const double H=69.+R()*63.;
                for (int32 J=0;J<Count;++J)
                    Place(Bush,Centre+.94*J,Side*(Outer+.83+.46*R()),H/(1.+.28*J),98.,.13);
            }
            if (Centre>2010. && R()<(High?.12:.062))
            {
                const double Bend=R()-.5;
                for (int32 J=0;J<4;++J)
                {
                    const double Scale=1./(1.+.40*J);
                    Place(Rocks[Local.RandRange(0,2)],Centre+.61*J,
                          Side*(Outer+.59+Bend*J),Scale*(61.+52.*R()),Scale*119.,.32,true);
                }
            }
        }
    }
    const int32 Blades=Grass.Draw(Parent,9200,false);
    const int32 Leaves=Clover.Draw(Parent,6800,false);
    const int32 Fans=Fern.Draw(Parent,12800,true);
    const int32 Shrubs=Bush.Draw(Parent,19400,true);
    int32 Stones=0;
    for (const FVergeSpecies& Rock:Rocks) Stones+=Rock.Draw(Parent,23000,true);
    UE_LOG(LogTemp,Display,TEXT("DRIV verge: grass %d, clover %d, fern %d, bush %d, rock %d, summit %d"),
        Blades,Leaves,Fans,Shrubs,Stones,SummitCount);
}
#else
static void PlantUnderstory(const FAutumn&,UProceduralMeshComponent*) {}
#endif
