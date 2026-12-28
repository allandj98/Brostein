// Included inside DrivScenery. Survey stations run from the quay to Sirdal.
// Coordinates below are metres east, south and above sea level. Only the
// geometry submitted to UE, and the input CSV path, use centimetres.
struct FLyse
{
    bool bGravel=false;
    UProceduralMeshComponent* Land;
    UMaterialInterface* Ground;
    FRandomStream Seed{4224};
    FBatch B;
    TArray<FVector> P, Across;
    double R(){return Seed.FRand();}
    // The bore doubles back below the road. At the crossing the surface is
    // over twenty metres higher, so it must be a separate terrain sample.
    static constexpr int32 Portal=970, Exit=1520;
    static bool Tunnel(int32 I){return I>=Portal && I<=Exit;}
    static double ShadeIn(int32 I){return Ease((I-Portal+4.)/18.)*Ease((Exit-I+4.)/18.);}

    // Small bounding volume tree over contiguous road spans. This avoids a
    // full pass over the route at every terrain sample, even in the bends.
    struct FSpan
    {
        double MinX,MinY,MaxX,MaxY;
        int32 First,Last,A=-1,C=-1;
        double Range(double X,double Y) const
        {
            double DX=FMath::Max(0.,FMath::Max(MinX-X,X-MaxX));
            double DY=FMath::Max(0.,FMath::Max(MinY-Y,Y-MaxY));
            return DX*DX+DY*DY;
        }
    };
    TArray<FSpan> Spans;
    int32 Index(int32 First,int32 Last)
    {
        FSpan G{P[First].X,P[First].Y,P[First].X,P[First].Y,First,Last};
        if(Last-First>8)
        {
            int32 K=(First+Last)/2;
            G.A=Index(First,K);
            G.C=Index(K,Last);
            const FSpan& A=Spans[G.A];
            const FSpan& C=Spans[G.C];
            G.MinX=FMath::Min(A.MinX,C.MinX); G.MinY=FMath::Min(A.MinY,C.MinY);
            G.MaxX=FMath::Max(A.MaxX,C.MaxX); G.MaxY=FMath::Max(A.MaxY,C.MaxY);
        }
        else for(int32 I=First+1;I<=Last;++I)
        {
            G.MinX=FMath::Min(G.MinX,P[I].X); G.MinY=FMath::Min(G.MinY,P[I].Y);
            G.MaxX=FMath::Max(G.MaxX,P[I].X); G.MaxY=FMath::Max(G.MaxY,P[I].Y);
        }
        return Spans.Add(G);
    }
    struct FNear
    {
        double D2=1.e25, H=0.;
        int32 Row=0;
    };
    void Find(int32 K,double X,double Y,FNear& Best,bool Bore=false) const
    {
        const auto& G=Spans[K];
        if(Bore ? (G.Last<=Portal||G.First>=Exit) : (G.First>=Portal&&G.Last<=Exit))return;
        if(G.A<0)
        {
            for(int32 I=G.First;I<G.Last;++I)
            {
                if(Bore!=(I>=Portal&&I<Exit))continue;
                const FVector& A=P[I];
                const FVector T=P[I+1]-A;
                const double DX=X-A.X,DY=Y-A.Y;
                const double U=Clamp01((DX*T.X+DY*T.Y)/FMath::Max(.001,T.X*T.X+T.Y*T.Y));
                const double D2=FMath::Square(DX-U*T.X)+FMath::Square(DY-U*T.Y);
                if(D2<Best.D2) Best={D2,A.Z+U*T.Z,I};
            }
            return;
        }
        const double DA=Spans[G.A].Range(X,Y), DC=Spans[G.C].Range(X,Y);
        if(DA<DC)
        {
            if(DA<Best.D2) Find(G.A,X,Y,Best,Bore);
            if(DC<Best.D2) Find(G.C,X,Y,Best,Bore);
        }
        else
        {
            if(DC<Best.D2) Find(G.C,X,Y,Best,Bore);
            if(DA<Best.D2) Find(G.A,X,Y,Best,Bore);
        }
    }
    FNear Near(double X,double Y) const
    {
        FNear N;
        Find(Spans.Num()-1,X,Y,N);
        return N;
    }
    FLyse(UProceduralMeshComponent* InLand,const TArray<FVector>& Path):Land(InLand)
    {
        Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
        if(!Ground)Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"),nullptr,LOAD_NoWarn);
        P.Reserve(Path.Num()); Across.Reserve(Path.Num());
        for(int32 I=0;I<Path.Num();++I)
        {
            P.Add(Path[I]*.01);
            const FVector T=Path[FMath::Min(I+1,Path.Num()-1)]-Path[FMath::Max(0,I-1)];
            Across.Add(FVector::CrossProduct(Up,T).GetSafeNormal());
        }
        Index(0,P.Num()-1);
    }
    FVector Axis(int32 I) const {return FVector::CrossProduct(Across[I],Up);}
    FVector At(int32 I,double Side=0.,double Lift=0.) const
    {
        const int32 K=FMath::Clamp(I,0,P.Num()-1);
        return (P[K]+Across[K]*Side+Up*Lift+Axis(K)*(2.*(I-K)))*100.;
    }

    // Each local road section is culled independently. The unbroken landscape
    // is kept on the main component to preserve the horizon across switchbacks.
    UProceduralMeshComponent* Part(float Range)
    {
        auto* C=NewObject<UProceduralMeshComponent>(Land->GetOuter());
        C->SetupAttachment(Land);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetMaterial(0,Ground);
        C->SetCullDistance(Range);
        return C;
    }
    void Flush(float Range=0.f)
    {
        if(B.Indices.IsEmpty())return;
        TArray<FVector2D> UV;
        UV.Reserve(B.Points.Num());
        for(int32 I=0;I<B.Points.Num();++I)
            UV.Add(DrivLandscapeUV(B.Points[I],B.Colors[I]));
        DrivLocalTextureOrigins(B.Points,B.Normals,B.Colors,B.Indices,UV);
        const TArray<FProcMeshTangent> Empty;
        UProceduralMeshComponent* C=Range>0.f?Part(Range):Land;
        C->CreateMeshSection(0,B.Points,B.Indices,B.Normals,UV,B.Colors,Empty,false);
        if(C!=Land)C->RegisterComponent();
        B.Points.Reset(); B.Indices.Reset(); B.Colors.Reset(); B.Normals.Reset();
    }
    #include "LyseTerrain.inl"
    #include "LyseRoad.inl"
    #include "LyseFlora.inl"
    #include "LyseVillage.inl"
    void Draw()
    {
        Landscape();
        Fjord();
        Flush();
        PrepareNature();
        for(int32 I=0;I<P.Num()-1;I+=384)
        {
            const int32 End=FMath::Min(P.Num()-1,I+384);
            Road(I,End);
            Passage(I,End);
            Village(I,End);
            Flush(180000.f);
        }
        Lookup.Empty();
        AddNature();
    }
};

static void BuildLyse(UProceduralMeshComponent* Mesh,const TArray<FVector>& Path,bool bGravel)
{
    if(!IsValid(Mesh)||Path.Num()<2) return;
    FLyse Scene(Mesh,Path);
    Scene.bGravel=bGravel;
    Scene.Draw();
}
