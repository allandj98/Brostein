// All Torrox loops share one north/east coordinate system. terrain.py
// aligns a Copernicus height field with the OpenStreetMap shoreline and
// cuts around the three carriageways before generating this TRX1 mesh.
namespace DrivAxarquia
{
namespace Relief
{
    struct FHeader
    {
        uint8 Magic[4];
        int32 Vertices, Triangles, Coast, Houses, Trees;
    };
    struct FSample
    {
        int16 X,Y;
        uint16 Z;
        uint8 R,G,B;
        int8 NX,NY,NZ;
    };
    static_assert(sizeof(FHeader)==24 && sizeof(FSample)==12,"TRX1 layout changed");

    struct FBatch
    {
        TArray<FVector> Points,Normals;
        TArray<FColor> Colours;
        TArray<int32> Indices;

        int32 Vertex(const FVector& P,const FVector& N,FColor C)
        {
            Normals.Add(N);
            Colours.Add(C);
            return Points.Add(P*100.);
        }
        // Counter-clockwise inputs in plan view; clockwise front face in UE.
        void Panel(const FVector& A,const FVector& B,const FVector& C,const FVector& D,FColor Tint)
        {
            const FVector N=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
            const int32 I=Vertex(A,N,Tint);
            Vertex(B,N,Tint); Vertex(C,N,Tint); Vertex(D,N,Tint);
            Indices.Append({I,I+2,I+1,I,I+3,I+2});
        }
        void Submit(UProceduralMeshComponent* Part,int32 Section,UMaterialInterface* Paint)
        {
            if(Indices.IsEmpty()) return;
            Part->SetMaterial(Section,Paint);
            Part->CreateMeshSection(Section,Points,Indices,Normals,TArray<FVector2D>(),Colours,TArray<FProcMeshTangent>(),false);
            Points.Reset(); Normals.Reset(); Colours.Reset(); Indices.Reset();
        }
    };

    static FColor Shade(FColor Base,double Tone)
    {
        auto Scale=[Tone](uint8 V){return uint8(FMath::Clamp(double(V)*Tone,0.,255.));};
        return FColor(Scale(Base.R),Scale(Base.G),Scale(Base.B));
    }

    static void Mediterranean(UProceduralMeshComponent* Part,UMaterialInterface* Paint,
                               const float* Coast,int32 Count)
    {
        FBatch Sea;
        // Measured shoreline rows every eight metres. All water shares a
        // single level. Short crests and a shallow turquoise shelf give way
        // to darker water offshore without extending up the cliffs.
        constexpr double Depths[]={-120.,-2.,1.,2.5,5.,11.,22.,43.,79.,135.,240.,430.,780.,1450.,2900.,5800.,12500.,42000.};
        constexpr int32 Width=UE_ARRAY_COUNT(Depths);
        const FVector Up=FVector::UpVector;
        FRandomStream Wave(91563);
        for(int32 J=0;J<Count;++J)
        {
            const double East=-28672.+8.*J;
            const double Shore=Coast[J];
            const double Phase=.91*FMath::Sin(.095*East)+.46*FMath::Sin(.244*East);
            for(int32 K=0;K<Width;++K)
            {
                const double D=Depths[K];
                const double T=FMath::SmoothStep(6.,120.,D);
                const double Deep=FMath::SmoothStep(98.,1270.,D);
                const double Light=.967+.027*FMath::Sin(.029*East+.02*D)+.072*Wave.FRand();
                FColor C(uint8(53.-21.*T),uint8(176.-45.*T-51.*Deep),uint8(177.-12.*T-32.*Deep));
                if(K==2) C=Phase>.35?FColor(191,223,204):FColor(113,195,182);
                if(K==3 && Phase>1.) C=FColor(167,213,205);
                const double X=Shore-D+FMath::Clamp(D*.4,0.,1.)*Phase;
                const int32 A=Sea.Vertex(FVector(X,East,0.),Up,Shade(C,Light));
                if(J && K) Sea.Indices.Append({A-Width-1,A-Width,A,A-Width-1,A,A-1});
            }
        }
        // Keep the horizon continuous when the camera looks along the beach.
        for(int32 Side=0;Side<2;++Side)
        {
            for(int32 K=1;K<Width;++K)
            {
                const int32 I=(Side?Count-1:0)*Width+K;
                const FVector Shift(0.,Side?62000.:-62000.,0.);
                const int32 A=Sea.Vertex(Sea.Points[I-1]*.01+Shift,Up,Sea.Colours[I-1]);
                Sea.Vertex(Sea.Points[I]*.01+Shift,Up,Sea.Colours[I]);
                if(Side) Sea.Indices.Append({I-1,I,A+1,I-1,A+1,A});
                else Sea.Indices.Append({I-1,A,A+1,I-1,A+1,I});
            }
        }
        Sea.Submit(Part,0,Paint);
    }

    static bool Ground(UProceduralMeshComponent* Part,UMaterialInterface* Paint,const FHeader& Info,
                       const uint8* Samples,const uint8* Faces)
    {
        FBatch Mesh;
        TArray<int32> Map,Used;
        Map.Init(INDEX_NONE,Info.Vertices);
        int32 Tiles=0;
        auto Draw=[&]()
        {
            if(Mesh.Indices.IsEmpty()) return;
            auto* Tile=NewObject<UProceduralMeshComponent>(Part->GetOwner());
            Tile->SetupAttachment(Part);
            Tile->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Tile->SetCanEverAffectNavigation(false);
            Tile->SetCastShadow(false);
            Mesh.Submit(Tile,0,Paint);
            Tile->RegisterComponent();
            for(const int32 Id:Used) Map[Id]=INDEX_NONE;
            Used.Reset();
        };
        // Triangles are ordered by 4096 m tile. Draw calls outside the
        // viewing frustum drop out, while the source edges stay identical.
        int32 Previous=INDEX_NONE;
        for(int32 I=0;I<Info.Triangles;++I)
        {
            int32 Ids[3];
            FMemory::Memcpy(Ids,Faces+12*I,sizeof(Ids));
            for(int32 K=0;K<3;++K)
            {
                const int32 Id=Ids[K];
                if(!Map.IsValidIndex(Id)) return false;
                FSample Row;
                FMemory::Memcpy(&Row,Samples+sizeof(FSample)*Id,sizeof(Row));
                if(K==0)
                {
                    const int32 Cell=((int32(Row.X)+32768)/4096)*64+(int32(Row.Y)+32768)/4096;
                    if(Cell!=Previous)
                    {
                        if(Cell<Previous || ++Tiles>256) return false;
                        Draw();
                        Previous=Cell;
                    }
                }
                int32& Local=Map[Id];
                if(Local==INDEX_NONE)
                {
                    const FVector N=FVector(Row.NX,Row.NY,Row.NZ).GetSafeNormal();
                    if(N.IsNearlyZero() || N.Z<0.) return false;
                    Local=Mesh.Vertex(FVector(Row.X,Row.Y,.05*Row.Z-100.),N,FColor(Row.R,Row.G,Row.B));
                    Used.Add(Id);
                }
                Mesh.Indices.Add(Local);
            }
        }
        Draw();
        return true;
    }


    static bool Villages(UProceduralMeshComponent* Part,UMaterialInterface* Paint,
                         const float* Houses,int32 Count)
    {
        FBatch Town;
        FRandomStream Rng(7895);
        const FVector Up=FVector::UpVector;
        for(int32 J=0;J<Count;++J)
        {
            const float* H=Houses+7*J;
            if(H[3]<=0. || H[3]>141. || H[4]<=0. || H[4]>141. || H[5]<0. || H[5]>65.) return false;
            const FVector P(H[1],H[2],H[0]);
            const FVector U(FMath::Cos(double(H[6])),FMath::Sin(double(H[6])),0.);
            const FVector X=U*(H[3]*.5),Y=FVector::CrossProduct(Up,U)*(H[4]*.5);
            const FVector Top=P+Up*H[5],Foot=P-Up*FMath::Min(17.,4.+.2*FMath::Max(double(H[3]),double(H[4])));
            const FColor Wall=Shade(J%7?FColor(243,235,211):FColor(226,198,168),.85+.14*Rng.FRand());
            const FColor Roof=Shade(J%3?FColor(207,178,149):FColor(183,114,79),.86+.19*Rng.FRand());
            Town.Panel(Top-X-Y,Top+X-Y,Top+X+Y,Top-X+Y,Roof);
            for(double S:{-1.,1.})
            {
                const FVector A=X*S,B=Y*S;
                Town.Panel(Foot+A-B,Foot+A+B,Top+A+B,Top+A-B,Wall);
                Town.Panel(Foot+B+A,Foot+B-A,Top+B-A,Top+B+A,Wall);
                if(H[5]>8. && H[3]<55.)
                {
                    // One distant balcony shadow; the nearest 350 m receive
                    // full buildings and street-level facades separately.
                    const FVector Centre=Top+B*1.003-Up*1.75;
                    const FVector W=.77*A,T=.48*Up;
                    Town.Panel(Centre+W-T,Centre-W-T,Centre-W+T,Centre+W+T,FColor(108,118,119));
                }
            }
        }
        Town.Submit(Part,1,Paint);
        return true;
    }

    static bool Orchards(UProceduralMeshComponent* Part,UMaterialInterface* Paint,
                         const float* Trees,int32 Count)
    {
        FBatch Foliage;
        FRandomStream Rng(460242);
        const FVector Up=FVector::UpVector;
        for(int32 I=0;I<Count;++I)
        {
            const float* T=Trees+4*I;
            const double Size=T[3];
            if(Size<.01 || Size>7.) return false;
            const bool Grove=Size<3.4;
            const FVector P(T[0],T[1],T[2]);
            const FVector H=Up*(Size*(Grove?.88:1.5));
            const int32 A=Foliage.Points.Num();
            const FColor Leaf=Shade(Grove?FColor(88,116,51):FColor(56,90,57),.8+.33*Rng.FRand());
            Foliage.Vertex(P+2.02*H,Up,Shade(Leaf,1.13));
            Foliage.Vertex(P-.42*H,-Up,Shade(Leaf,.5));
            const double Turn=Rng.FRand()*1.036;
            for(int32 K=0;K<6;++K)
            {
                const double Angle=Turn+K*(2.*UE_PI/6.);
                const FVector Side(FMath::Cos(Angle),FMath::Sin(Angle),0.);
                Foliage.Vertex(P+H*.89+Side*Size,Side,Leaf);
                const int32 L=A+2+K,R=A+2+(K+1)%6;
                Foliage.Indices.Append({A,R,L,A+1,L,R});
            }
        }
        Foliage.Submit(Part,2,Paint);
        return true;
    }
}

static bool Horizon(UProceduralMeshComponent* Part,const TArray<FVector>& Path,UMaterialInterface* Paint)
{
    if(!Part || !Paint || Path.IsEmpty()) return false;
    FString Filename=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/torrox-relief.bin");
    if(!FPaths::FileExists(Filename)) Filename=FPaths::ProjectContentDir()/TEXT("DrivData/torrox-relief.bin");
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Filename));
    if(!Reader) return false;
    const int64 Size=Reader->TotalSize();
    Relief::FHeader Info;
    if(Size<int64(sizeof(Info)) || Size>74000000) return false;
    Reader->Serialize(&Info,sizeof(Info));
    if(Reader->IsError() || FMemory::Memcmp(Info.Magic,"TRX1",4) ||
       Info.Vertices<4 || Info.Vertices>2000000 || Info.Triangles<2 || Info.Triangles>4000000 ||
       Info.Coast!=7169 || Info.Houses<0 || Info.Houses>8200 || Info.Trees<0 || Info.Trees>6802) return false;
    const int32 Geo=12*Info.Vertices+12*Info.Triangles;
    const int32 Floats=Info.Coast+7*Info.Houses+4*Info.Trees;
    if(Size!=int64(sizeof(Info))+Geo+4*Floats) return false;
    TArray<uint8> Terrain;
    TArray<float> Details;
    Terrain.SetNumUninitialized(Geo);
    Details.SetNumUninitialized(Floats);
    Reader->Serialize(Terrain.GetData(),Geo);
    Reader->Serialize(Details.GetData(),4*Floats);
    if(Reader->IsError() || !Reader->Close()) return false;
    for(float Value:Details)
        if(!FMath::IsFinite(Value) || FMath::Abs(Value)>36000.f) return false;
    Part->SetCastShadow(false);
    if(!Relief::Ground(Part,Paint,Info,Terrain.GetData(),Terrain.GetData()+12*Info.Vertices)) return false;
    const float* Houses=Details.GetData()+Info.Coast;
    Relief::Mediterranean(Part,Paint,Details.GetData(),Info.Coast);
    return Relief::Villages(Part,Paint,Houses,Info.Houses) &&
           Relief::Orchards(Part,Paint,Houses+7*Info.Houses,Info.Trees);
}
}
