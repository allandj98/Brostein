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

    // Keep distant colour, exposed strata and vegetation in the same world
    // coordinates across tile boundaries, independently of mesh submission order.
    static uint32 SurfaceHash(int32 X,int32 Y)
    {
        uint32 V=uint32(X)*0x9e3779b1u+uint32(Y)*0x85ebca77u;
        V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;
        return V^(V>>16);
    }

    static double Cover(double X,double Y)
    {
        const int32 A=FMath::FloorToInt(X),B=FMath::FloorToInt(Y);
        const double U=X-A,V=Y-B;
        auto Sample=[](int32 I,int32 J){return (SurfaceHash(I,J)&65535u)/65535.;};
        const double T=U*U*(3.-2.*U);
        return FMath::Lerp(FMath::Lerp(Sample(A,B),Sample(A+1,B),T),
                           FMath::Lerp(Sample(A,B+1),Sample(A+1,B+1),T),V*V*(3.-2.*V));
    }

    static FColor BlendSierra(FColor A,FColor B,double Weight)
    {
        const double T=FMath::Clamp(Weight,0.,1.);
        return FColor(uint8(A.R+(double(B.R)-A.R)*T),uint8(A.G+(double(B.G)-A.G)*T),
                      uint8(A.B+(double(B.B)-A.B)*T));
    }

    // A cluster of overlapping crowns or flat, broken limestone blocks. All
    // coordinates are relative to the actual DEM sample, never the road height.
    static void Scatter(FBatch& Mesh,const FVector& P,const FVector& Normal,
                        uint32 Seed,bool Rock,bool Tree,FColor Tint)
    {
        const FVector Up=FVector::UpVector;
        const double Phase=(Seed&255u)*.0245436926;
        const FVector U=Rock?FVector::CrossProduct(Up,Normal).GetSafeNormal():
                             FVector(FMath::Cos(Phase),FMath::Sin(Phase),0.);
        const FVector V=FVector::CrossProduct(Up,U);
        const double Scale=.75+((Seed>>9)&63u)*.014;
        const double Width=Scale*(Rock?3.15:Tree?2.8:1.19);
        const double Rise=Scale*(Rock?2.62:Tree?4.36:1.26);
        const int32 N=Rock?5:6;
        const int32 Base=Mesh.Points.Num();
        const FVector Mid=P+Up*(.62*Rise);
        Mesh.Vertex(P+Up*Rise+U*(Width*.19),Up,Shade(Tint,1.16));
        Mesh.Vertex(P-Up*Width,-Up,Shade(Tint,.55));
        for(int32 J=0;J<N;++J){
            const double Angle=J*(UE_TWO_PI/N)+Phase*.16;
            const FVector Axis=U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
            const FVector Delta=(U*FMath::Cos(Angle)+V*(FMath::Sin(Angle)*(Rock?.61:.84)))*Width;
            const double Var=((Seed>>(J*4))&15u)/15.;
            const FVector Edge=Mid+Delta*(.76+.33*Var)+Up*(Rise*(.28*Var-.16));
            Mesh.Vertex(Edge,(Axis+Up*.27).GetSafeNormal(),Shade(Tint,.84+.22*Var));
            if(Rock){
                const FVector Ledge=Edge+Delta*.13-Up*(Rise*.72);
                Mesh.Vertex(Ledge,Axis,Shade(Tint,.64+.16*Var));
            }
            const int32 I=Base+2+J*(Rock?2:1),K=Base+2+((J+1)%N)*(Rock?2:1);
            Mesh.Indices.Append({Base,K,I});
            if(Rock)Mesh.Indices.Append({I,K,K+1,I,K+1,I+1,Base+1,I+1,K+1});
            else Mesh.Indices.Append({Base+1,I,K});
        }
    }

    static FIntPoint SierraCell(double X,double Y)
    {
        return FIntPoint(FMath::FloorToInt(X/16.),FMath::FloorToInt(Y/16.));
    }

    static bool Ground(UProceduralMeshComponent* Part,UMaterialInterface* Paint,const FHeader& Info,
                       const uint8* Samples,const uint8* Faces,const TArray<FVector>& Path,bool Calpe)
    {
        // Protect hairpins and the return leg as well as the current road.
        // Foliage within this corridor comes from the streamed vegetation pack.
        TSet<FIntPoint> Clear;
        for(int32 I=0;I<Path.Num();I+=3){
            const auto Cell=SierraCell(Path[I].X*.01,Path[I].Y*.01);
            for(int32 DX=-1;DX<=1;++DX)for(int32 DY=-1;DY<=1;++DY)
                Clear.Add(FIntPoint(Cell.X+DX,Cell.Y+DY));
        }
        int32 Clusters=0;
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
            int32 Ids[3],Mapped[3];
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
                        Clusters=0;
                    }
                }
                int32& Local=Map[Id];
                if(Local==INDEX_NONE)
                {
                    const FVector N=FVector(Row.NX,Row.NY,Row.NZ).GetSafeNormal();
                    if(N.IsNearlyZero() || N.Z<0.) return false;
                    const FVector P(Row.X,Row.Y,.05*Row.Z-100.);
                    const uint32 S=SurfaceHash(Row.X,Row.Y);
                    FColor Base(Row.R,Row.G,Row.B);
                    FVector Normal=N;
                    // Keep waterways, white towns, lawns and beaches unchanged.
                    if(P.Z>8. && Row.R<199 && Row.G>Row.B && (Row.B<113 || N.Z<.948)){
                        const double Broad=Cover(.012*P.X+.005*P.Y,.009*P.Y-.004*P.X);
                        const double Grain=Cover(.053*P.X,.048*P.Y);
                        const double Slope=FMath::Sqrt(FMath::Max(0.,1.-N.Z*N.Z));
                        const double Knobs=.64*Broad+.36*Grain;
                        const double Limestone=FMath::SmoothStep(.265,.60,Slope+.28*(Knobs-.43));
                        const double Bedding=FMath::Sin(P.Z*.39+.036*P.X-.061*P.Y+Broad*6.);
                        const double Vein=FMath::SmoothStep(.44,.99,Bedding);
                        const double Grove=FMath::SmoothStep(.25,.72,Knobs+.14*N.X-.001*FMath::Max(0.,P.Z-1140.));
                        const FColor Foliage=Calpe?FColor(62,88,56):FColor(93,112,59);
                        const FColor Stone=Calpe?FColor(188,166,135):FColor(175,145,115);
                        Base=BlendSierra(Base,Foliage,Grove*.64);
                        Base=BlendSierra(Base,Shade(Stone,.83+.29*Vein),Limestone*.81);
                        Base=Shade(Base,.85+.22*Grain+.10*Broad-.085*Grove+.10*((S>>20)&255u)/255.);
                        const double Flake=Limestone*(.07+.12*Vein);
                        Normal=(N+FVector((int32(S&255u)-128)*.0078125*Flake,
                                          (Grain-.5)*Flake*1.7,0.)).GetSafeNormal();
                        const bool Rock=Limestone>.37 && Grain>.37;
                        const bool Tree=!Rock && Grove>.56 && Row.R<145;
                        const int32 Cell=((int32(Row.X)+32768)/4096)*64+(int32(Row.Y)+32768)/4096;
                        if(Cell==Previous && Clusters<1350 && P.Z>24. && N.Z>.54 &&
                           (S&255u)<(Rock?29u:Tree?20u:6u) && !Clear.Contains(SierraCell(P.X,P.Y))){
                            const FColor Ink=Rock?Shade(Stone,.76+.23*Grain):
                                Tree?FColor(55,90,52):FColor(103,114,57);
                            Scatter(Mesh,P,N,S>>6,Rock,Tree,Shade(Ink,.86+.25*Broad));
                            ++Clusters;
                        }
                    }
                    Local=Mesh.Vertex(P,Normal,Base);
                    Used.Add(Id);
                }
                Mapped[K]=Local;
            }
            Mesh.Indices.Append({Mapped[0],Mapped[1],Mapped[2]});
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

static bool Horizon(UProceduralMeshComponent* Part,const TArray<FVector>& Path,UMaterialInterface* Paint,bool Calpe)
{
    if(!Part || !Paint || Path.IsEmpty()) return false;
    const FString ReliefFile=Calpe?TEXT("calpe-relief.bin"):TEXT("torrox-relief.bin");
    FString Filename=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData")/ReliefFile;
    if(!FPaths::FileExists(Filename)) Filename=FPaths::ProjectContentDir()/TEXT("DrivData")/ReliefFile;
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
    if(!Relief::Ground(Part,Paint,Info,Terrain.GetData(),Terrain.GetData()+12*Info.Vertices,Path,Calpe)) return false;
    const float* Houses=Details.GetData()+Info.Coast;
    if(Calpe){
        // The irregular coves at Ifac are cut into the terrain from the coastline.
        // Keep the whole sheet at zero so islands and headlands occlude it.
        Relief::FBatch Water;
        for(int I=0;I<=360;++I)for(int J=0;J<=360;++J){
            double X=I==0?-60000.:I==360?60000.:100.*(I-180);
            double Y=J==0?-60000.:J==360?60000.:100.*(J-180);
            const double Ripple=.05*FMath::Sin(.04*I+.41*J)+.025*FMath::Sin(1.21*I+J);
            const double T=FMath::SmoothStep(0.,5700.,Y-X-10300.);
            int32 Id=Water.Vertex(FVector(X,Y,0.),FVector::UpVector,Relief::Shade(FColor(38,uint8(156.-72.*T),uint8(170.-42.*T)),.97+Ripple));
            if(I && J)Water.Indices.Append({Id-362,Id-361,Id,Id-362,Id,Id-1});
        }
        Water.Submit(Part,0,Paint);
    }else Relief::Mediterranean(Part,Paint,Details.GetData(),Info.Coast);
    return Relief::Villages(Part,Paint,Houses,Info.Houses) &&
           Relief::Orchards(Part,Paint,Houses+7*Info.Houses,Info.Trees);
}
}
