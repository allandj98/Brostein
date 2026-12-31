// Distant Oslo uses the very same north/east metre frame as the bike.
// It belongs to the ride root, not the city or mountain scenery switches.
bool FDrivValley::Panorama(USceneComponent* Root,const TArray<FVector>& Path,bool Relative,bool HasTower,bool Race)
{
    using namespace ValleyArt;
    FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/oslo-horizon.bin");
    if(!FPaths::FileExists(File))File=FPaths::ProjectContentDir()/TEXT("DrivData/oslo-horizon.bin");
    TArray<uint8> Data;
    if(!FFileHelper::LoadFileToArray(Data,*File) || Data.Num()<16)return false;
    constexpr int NX=696,NY=546,Step=60,StartX=-29400,StartY=-14400,Header=16,End=Header+2*NX*NY;
    auto Read=[&](int Offset){return int(Data[Offset])+(int(Data[Offset+1])<<8);};
    if(FMemory::Memcmp(Data.GetData(),"OSL1",4) || Read(4)!=NX || Read(8)!=NY || Data.Num()!=End+10*Read(12))return false;
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    if(!Mat)return false;
    const V Origin(0.,0.,Relative?-139.5:0.);
    const FOsloPlaces Places(Path,Origin,Race);
    Places.Build(Root,Mat);
    auto CellX=[](double X){return FMath::RoundToInt((X-StartX)/Step);};
    auto CellY=[](double Y){return FMath::RoundToInt((Y-StartY)/Step);};
    TArray<float> Ceiling;
    Ceiling.Init(1.e6f,NX*NY);
    // Keep broad DTM triangles out of cuttings and tunnels; the local
    // high-resolution meshes, not the distant skyline, own the riding surface.
    for(int I=0;I<Path.Num();I+=6){
        const V P=Path[I]*.01-Origin;
        const int A=CellX(P.X),B=CellY(P.Y);
        for(int J=FMath::Max(0,B-6);J<=FMath::Min(NY-1,B+6);J++)
            for(int K=FMath::Max(0,A-6);K<=FMath::Min(NX-1,A+6);K++){
                const double Dist=FMath::Sqrt(FMath::Square(StartX+Step*K-P.X)+FMath::Square(StartY+Step*J-P.Y));
                float& H=Ceiling[J*NX+K];
                if(Dist<315.)H=FMath::Min(H,float(P.Z-15.+FMath::Max(0.,Dist-95.)*.72));
            }
    }
    auto Elev=[&](int X,int Y){
        const int Id=FMath::Clamp(Y,0,NY-1)*NX+FMath::Clamp(X,0,NX-1);
        return FMath::Min((Read(Header+2*Id)&8191)*.1,double(Ceiling[Id]));
    };
    auto Submit=[&](Batch& B,float Minimum=0.f){
        if(!B.Id.Num())return;
        auto* M=Part(Root,Mat,46500.);
        M->MinDrawDistance=Minimum;
        M->SetCastShadow(false);
        M->CreateMeshSection(0,B.P,B.Id,B.N,B.UV,B.Colours,B.T,false);
        M->RegisterComponent();
    };
    auto* Canopy=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivCanopy.M_DrivCanopy"),nullptr,LOAD_NoWarn);
    const uint32 Shades[]={0x4187aa,0x345e45,0x637055,0x8c9e56,0x50839a};
    for(int Y0=0;Y0<NY-1;Y0+=84)for(int X0=0;X0<NX-1;X0+=84){
        Batch B,Groves;
        const int X1=FMath::Min(X0+84,NX-1),Y1=FMath::Min(Y0+84,NY-1);
        const int Stride=X1-X0+1;
        for(int J=Y0;J<=Y1;J++)for(int I=X0;I<=X1;I++){
            const int Kind=FMath::Min(4,Read(Header+2*(J*NX+I))>>13);
            const V N=V(Elev(I-1,J)-Elev(I+1,J),Elev(I,J-1)-Elev(I,J+1),2.*Step).GetSafeNormal();
            const double H=Elev(I,J);
            const V Point=V(StartX+I*Step,StartY+J*Step,H)+Origin;
            const double Tone=(Kind==0 || Kind==4)?1.07+.030*std::sin(.37*J+.15*I)+.061*std::sin(I*J*1.3):
                .95+.06*std::sin(.29*I+.72*J)+.085*std::cos(2.8*J+1.7*I*J)+.048*std::sin(1.6*I+4.3*J);
            const int L=B.Vertex(Point,N,Col(Shades[Kind],Tone));
            // Small silhouettes give relief to the ridgelines. All roots
            // are tied to the same triangulated height field as the land.
            if(Canopy && I<X1 && J<Y1 && (Kind==1 || Kind==2) && H>2. &&
                Point.X> -11500. && Point.X<7200. && Point.Y>-6000. && Point.Y<12200.){
                FRandomStream Rng(I*1729+J*5191);
                const bool Near=Point.X> -2000. && Point.X<5050. && Point.Y>-1800. && Point.Y<9150.;
                const bool Ridge=FMath::Square(Point.X-715.)+FMath::Square(Point.Y-7268.)<980.*980.;
                const bool Island=Point.X< -5650. && Point.Y> -850. && Point.Y<4600.;
                const double Profile=(Kind==1?1.:.59)*(Near || Island?1.:.56);
                if(Rng.FRand()<Profile && (Ceiling[J*NX+I]>1.e5f || H+28.<Ceiling[J*NX+I])){
                    const int Count=Ridge && Kind==1?13:Near && Kind==1?7:Island && Kind==1?6:2;
                    for(int K=0;K<Count;K++){
                        const double A=Rng.FRand(),C=Rng.FRand();
                        const double Rise=A+C<1. ? H*(1.-A-C)+Elev(I+1,J)*A+Elev(I,J+1)*C :
                           Elev(I+1,J+1)*(A+C-1.)+Elev(I+1,J)*(1.-C)+Elev(I,J+1)*(1.-A);
                        if(Rise<3.)continue;
                        if(Ridge && FMath::Square(Point.X-715.)+FMath::Square(Point.Y-7268.)<80.*80.)continue;
                        const V P=Point+V(A*Step,C*Step,Rise-H-2.6);
                        const double Size=Kind==2?8.+Rng.FRand()*9.:12.+Rng.FRand()*15.;
                        const bool Pine=Kind==1 && Rng.FRand()<.72;
                        const V Width=Dir(6.*Rng.FRand())*(Size*(Pine?.39:.55));
                        const uint32 Hue=Pine?0x325742:0x607844;
                        // The main track used to clip the 60 m backdrop only as far
                        // as the car park entry. The actual return lane extends beyond it.
                        // Local summit vegetation owns this patch. Preserve the two tint
                        // draws so other hillside cells produce identical silhouettes.
                        // The 60 m Oslo cell also spans the Holmenkollen grandstand.
                        // Project roots onto DrivStands' landing axis (300.87 degrees
                        // facing uphill). Allow for the seat rows and crown width.
                        const double DX50=P.X-1318.3, DY50=P.Y+430.;
                        const double Landing50=-.5130919*DX50+.8583337*DY50;
                        const double Lateral50=.8583337*DX50+.5130919*DY50;
                        const bool Bowl50=Landing50>=-12. && Landing50<=265. &&
                            FMath::Abs(Lateral50)<=64.+.55*Size;
                        if(HasTower && (Bowl50 || (P.X>3605. && P.X<4050. && P.Y> -505. && P.Y< -240.))){
                            (void)Rng.FRand(); (void)Rng.FRand(); continue;
                        }
                        for(V Side:{Width,V::CrossProduct(Z,Width)})
                            OsloTuft(Groves,P,Side,Z*Size,Pine?1:5,Hue,.93+.34*Rng.FRand(),.04);
                    }
                }
            }
            if(I<X1 && J<Y1){
                B.Face(L,L+1,L+Stride);B.Face(L+Stride,L+1,L+Stride+1);
            }
        }
        Submit(B);
        if(Groves.Id.Num()){
            auto* M=Part(Root,Canopy,14500.);
            M->SetCastShadow(false);
            M->CreateMeshSection(0,Groves.P,Groves.Id,Groves.N,Groves.UV,Groves.Colours,Groves.T,false);
            M->RegisterComponent();
        }
    }
    // One roof sample per block. The Opera, Barcode and waterfront below
    // deliberately share their Kongsveien source instead of these boxes.
    TMap<FIntPoint,TArray<int>> Cells;
    for(int I=End;I<Data.Num();I+=10){
        const int X=int16(Read(I)),Y=int16(Read(I+2)),A=CellX(X),B=CellY(Y);
        if(A<0 || A>=NX || B<0 || B>=NY || Ceiling[B*NX+A]<int16(Read(I+4))*.1+5.)continue;
        // The horizon stores coarse block proxies for the jump and galleries.
        // Keep them out of the full-size steelwork on all mountain rides.
        if(HasTower && ((X==1318 && Y==-441) || (X==1293 && Y==-344) ||
            (X==1253 && Y==-359) || (X==1192 && Y==-284)))continue;
        if(Places.Occupied(V(X,Y,0.)+Origin,8.))continue;
        if(X>2700 && Y>-1450 && Y<1000)continue;
        Cells.FindOrAdd(FIntPoint(X/1600,Y/1600)).Add(I);
    }
    for(const auto& Cell:Cells){
        Batch B;
        for(const int I:Cell.Value){
            const V P=V(int16(Read(I)),int16(Read(I+2)),int16(Read(I+4))*.1)+Origin;
            const double H=Data[I+9];
            const V Axis=Dir(UE_PI*Data[I+6]/255.),X=Axis*(Data[I+7]*.5),Y=V::CrossProduct(Z,Axis)*(Data[I+8]*.5);
            const uint32 Walls[]={0xe2d7be,0xdadad2,0xb8afa0,0xb1795d,0xd9b37f,0x91a1a5};
            const uint32 Roofs[]={0x535b64,0x9d533a,0x636468,0xb16c4a,0xa29284,0x545a63};
            const V Roof=P+Z*H;
            B.Box(P+Z*(H*.5-5.),X,Y,Z*(H*.5+5.),Col(Walls[(I/10)%6]));
            if(H<15. && X.Size()<28. && Y.Size()<22.){
                const Tint Tile=Col(Roofs[(I/70)%6]);
                const V Ridge=Roof+Z*FMath::Min(4.,Y.Size()*.43);
                for(double S:{-1.,1.}){
                    B.Quad(Roof-X*S+Y*S,Roof+X*S+Y*S,Ridge+X*S,Ridge-X*S,Tile);
                    B.Quad(Ridge-X*S,Ridge+X*S,Roof+X*S+Y*S,Roof-X*S+Y*S,Tile);
                    B.Tri(Roof+X*S-Y*S,Roof+X*S+Y*S,Ridge+X*S,Col(0xcfb898));
                }
            }else B.Panel(Roof+Z*.12,X*1.04,Y*1.04,Col(H>18?0x788089:Roofs[(I/70)%6]));
            if(H>8.){
                const V Top=Roof+Z*.51;
                if(H>22.)B.Box(Top,X*.42,Y*.36,Z*1.12,Col(0x6e7676));
                for(double K=4.;K<H-1.;K+=5.5){
                    V Floor=P+Z*K;
                    for(double S:{-1.,1.}){
                        const bool Nearby=Ceiling[CellY(P.Y-Origin.Y)*NX+CellX(P.X-Origin.X)]<1.e5f;
                        auto Windows=[&](V Wall,V Across,uint32 Hue){
                            const int N=Nearby?FMath::Clamp(FMath::RoundToInt(Across.Size()*.56),2,9):1;
                            for(int J=0;J<N;J++){
                                const V Mid=Wall+Across*((2.*J+1.)/N-1.);
                                const double Light=.85+.074*((I/10+J*3+int(K))%6);
                                B.Panel(Mid,Across*((Nearby?.73:.89)/N),Z*(Nearby?.91:1.05),Col(Hue,Light));
                            }
                        };
                        Windows(Floor+X*(1.004*S),Y*S,0x566a76);
                        Windows(Floor+Y*(1.004*S),X*(-S),0x627481);
                    }
                }
            }
        }
        Submit(B);
    }
    Batch City;
    const V Centre(-4971.665,4259.7872,0.);
    EkebergGeometry::DrivScenery::FBatch Quay(City,Centre+Origin,V::ForwardVector);
    EkebergGeometry::Opera(Quay);
    EkebergGeometry::Quays(Quay);
    Submit(City);
    // Outside the Tryvann detail section that section is culled as a whole.
    // Keep a small inset silhouette of the same mast on the skyline.
    Batch Peaks;
    if(!Relative){
        const V Base(4014.11,-320.20,530.);
        const double R=HasTower?.94:1.;
        auto Drum=[&](double A,double B,double Ra,double Rb,uint32 Colour){
            Peaks.Pole(Base+Z*A,Base+Z*B,R*Ra,R*Rb,Col(Colour),16);
        };
        Drum(-20.,42.,5.3,4.,0xb7b2a7);
        Drum(42.,44.,4.,8.9,0xb0a899);
        Drum(44.,62.,8.9,8.9,0xb8a584);
        Drum(62.,66.,9.4,9.4,0x455665);
        Drum(66.,68.,9.6,9.6,0xdedccf);
        Drum(68.,86.,3.,2.,0x85939b);
        for(int I=0;I<6;I++)Drum(86.+5.3*I,91.3+5.3*I,1.3-.12*I,1.18-.12*I,I%2?0xdad7cb:0xb74f42);
    }
    Submit(Peaks);
    // The close-up restaurant belongs to the Grefsen stage, which is
    // hidden while riding on Tryvann. Keep a distant copy for long lenses.
    Batch LodgeMesh;
    const Prop Lodge={30,V(715.184,7268.279,376.318)+Origin,.976,48.909,41.087,0.,TEXT("SPORTSSTUE")};
    GrefsenSite(LodgeMesh,Lodge);
    Submit(LodgeMesh,HasTower && !Relative?145000.f:0.f);
    // A muted extension of the outer forest ridges closes the cut edge
    // of the sampled terrain beyond the eastern side of Oslo.
    // Eastern routes cross the old decorative ridge. Keep the backdrop
    // beyond the whole riding line rather than passing through its wall.
    double East=StartY+Step*NY;
    for(int I=0;I<Path.Num();I+=32)East=FMath::Max(East,Path[I].Y*.01-Origin.Y+1700.);
    Batch Haze;
    for(int Layer=0;Layer<3;Layer++){
        auto Rim=[&](int I){
            const double X=StartX+Step*I;
            const double Height=295.+Layer*113.+.45*Elev(I,NY-1-26*Layer)
                +38.*std::sin(X*.00109+Layer)+14.*std::sin(X*.0041+Layer);
            const double Fade=FMath::SmoothStep(0.,122.,double(I))*FMath::SmoothStep(0.,75.,double(NX-I));
            return V(X,East+700.+3600.*Layer,Height*Fade-42.)+Origin;
        };
        for(int I=0;I<NX-1;++I){
            const V A=Rim(I),B=Rim(I+1);
            Haze.Quad(A-Z*900.,B-Z*900.,B,A,Col(0x617775,1.+.18*Layer));
            Haze.Quad(B-Z*900.,A-Z*900.,A,B,Col(0x617775,1.+.18*Layer));
        }
    }
    Submit(Haze);
    return true;
}
