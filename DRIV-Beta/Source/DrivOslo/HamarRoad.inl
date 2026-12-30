// DRIV Hamar, binary schema HAM2. Local course coordinates in metres.
// Only a sliding window of procedural components is expanded. No collision:
// the simulation uses the same 2 m centreline and camber as the other rides.
namespace DrivHamar
{
using FMesh=UProceduralMeshComponent;
struct FSpanReader {
    const TArray<uint8>& Data;
    int32 Cursor=0;
    int32 Integer() {
        if(Cursor<0 || Cursor>Data.Num()-4)return -1;
        int32 V;FMemory::Memcpy(&V,Data.GetData()+Cursor,4);Cursor+=4;return V;
    }
    bool Skip(int32 Bytes){
        if(Bytes<0 || Cursor<0 || Bytes>Data.Num()-Cursor)return false;
        Cursor+=Bytes;return true;
    }
};
static bool Load(TArray<uint8>& Out,const FString& Name){
    FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData")/Name;
    if(!FPaths::FileExists(File))File=FPaths::ProjectContentDir()/TEXT("DrivData")/Name;
    return FFileHelper::LoadFileToArray(Out,*File) && !Out.IsEmpty();
}
static FColor Colour(uint32 RGB,double Gain=1.){
    auto Ch=[&](int32 Shift){return uint8(FMath::Clamp(double((RGB>>Shift)&255)*Gain,0.,255.));};
    return FColor(Ch(16),Ch(8),Ch(0),255);
}
static bool IsPaving(uint32 Tint){
    return Tint==0x47484c || Tint==0x44454a || Tint==0x434549 || Tint==0x55565a ||
           Tint==0xa49a87 || Tint==0xf0ead6 || Tint==0xf6c746 || Tint==0x204e7b ||
           Tint==0xe9ecdb || Tint==0x65656a || Tint==0x898886;
}
struct FGeometry {
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> T;
    TArray<int32> I;
    TArray<FColor> Colors;
    void Reserve(int32 Count){
        V.Reserve(3*Count);N.Reserve(3*Count);UV.Reserve(3*Count);
        T.Reserve(3*Count);I.Reserve(6*Count);Colors.Reserve(3*Count);
    }
    TArray<FVector2D> SurfaceUV;
    // Same 5.12 m aggregate, normal and wear channels as the Oslo roads.
    // Use a whole number of repeats per triangle to preserve half-float UV precision.
    void Pave(const FVector& A,const FVector& B,const FVector& C,uint32 Tint,bool Field){
        const bool Rut=Tint==0x44454a || Tint==0x434549;
        const bool Mark=Tint==0xf0ead6 || Tint==0xf6c746;
        const bool Edge=Tint==0xa49a87 || Tint==0x55565a;
        FVector Normal=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        const bool Reverse=Normal.Z<0.;
        if(Reverse)Normal=-Normal;
        const FVector Tangent=(FVector::ForwardVector-Normal*Normal.X).GetSafeNormal();
        const double U=FMath::FloorToDouble(A.X/5.12),W=FMath::FloorToDouble(A.Y/5.12);
        const int32 Base=V.Num();
        for(const FVector& P:{A,B,C}){
            const double Patch=.51+.27*FMath::Sin(.101*P.X+.034*P.Y)+.22*FMath::Cos(.074*P.Y-.03*P.X);
            const bool Lot=Tint==0x55565a || Tint==0x65656a || Tint==0x898886;
            const double Grain=FMath::Sin(1.4*P.X+.79*P.Y);
            const double Tone=Mark?.951+.041*Grain:.85+.28*Patch+(Lot?.092:.052)*Grain;
            V.Add(P*100.);N.Add(Normal);T.Emplace(Tangent,false);
            UV.Emplace(P.X/5.12-U+.087*FMath::Sin(.16*P.Y+.035*P.X),
                       P.Y/5.12-W+.078*FMath::Cos(.197*P.X-.041*P.Y));
            if(Field){
                SurfaceUV.Emplace(0.,0.);
                const double Shade=.99+.12*FMath::Cos(P.X*.017+P.Y*.049)+.042*FMath::Sin(P.Y*.58-P.X*.075);
                const bool Corn=Tint==0x839653 && P.Z<265. && FMath::Sin(P.X*.0041+P.Y*.003)>.18;
                FColor Grass=Colour(Corn?0xbba45b:Tint,Shade);
                Grass.A=0;
                Colors.Add(Grass);
            }else{
                SurfaceUV.Emplace(1.,(Rut?.137:Lot?-.063:Edge?-.09:-.015)-.048*Patch);
                Colors.Add(Colour(Tint==0x204e7b?0x337ead:Tint,Tone*(Rut?.9:1.)));
            }
        }
        I.Add(Base);I.Add(Base+(Reverse?1:2));I.Add(Base+(Reverse?2:1));
    }
    void Triangle(const FVector& A,const FVector& B,const FVector& C,FColor Tint){
        const FVector Axis=(B-A).GetSafeNormal();
        const FVector Normal=FVector::CrossProduct(Axis,C-A).GetSafeNormal();
        const int32 Base=V.Num();
        for(const FVector& P:{A,B,C}){
            V.Add(P*100.);N.Add(Normal);T.Emplace(Axis,false);UV.Emplace(0.,0.);Colors.Add(Tint);
        }
        I.Add(Base);I.Add(Base+2);I.Add(Base+1);
    }
    void Append(const uint8* Ptr,int32 Count,const FVector& Origin=FVector::ZeroVector,double Scale=1.,double Angle=0.,FGeometry* Paving=nullptr){
        const double C=FMath::Cos(Angle)*Scale,S=FMath::Sin(Angle)*Scale;
        for(int32 Row=0;Row<Count;++Row,Ptr+=40){
            float XYZ[9];FMemory::Memcpy(XYZ,Ptr+4,36);
            const uint32 Tint=(uint32(Ptr[2])<<16)|(uint32(Ptr[1])<<8)|Ptr[0];
            // These two flat proxy lawns intersect the graded road at the
            // hall exit and Ingeberg. The actual roadside strips cover both.
            if(Paving && Tint==0x637747)continue;
            const bool Field=Tint==0x718840 || Tint==0x839653 || Tint==0x6e8944 ||
                Tint==0x788d4e || Tint==0x607d4e || Tint==0x779254 || Tint==0x799449 || Tint==0x75924a;
            if(Paving && (Field || IsPaving(Tint))){
                // The 670 m skirt folds back over the steep descent from
                // Gåsbu. Drop only the outer rim, retaining the 260 m seam.
                if(Tint==0x607d4e){
                    const float High=FMath::Max3(XYZ[2],XYZ[5],XYZ[8]);
                    for(int32 Z=2;Z<9;Z+=3)
                        if(XYZ[Z]<High-5.f)XYZ[Z]-=4.f*FMath::SmoothStep(495.f,540.f,XYZ[Z]);
                }
                Paving->Pave(FVector(XYZ[0],XYZ[1],XYZ[2]),FVector(XYZ[3],XYZ[4],XYZ[5]),
                             FVector(XYZ[6],XYZ[7],XYZ[8]),Tint,Field);
                continue;
            }
            const int32 Base=V.Num();
            for(int32 K=0;K<9;K+=3){
                const FVector P=Origin+FVector(C*XYZ[K]-S*XYZ[K+1],S*XYZ[K]+C*XYZ[K+1],Scale*XYZ[K+2]);
                V.Add(P*100.);
            }
            const FVector Axis=(V[Base+1]-V[Base]).GetSafeNormal();
            const FVector Normal=FVector::CrossProduct(Axis,V[Base+2]-V[Base]).GetSafeNormal();
            for(int32 K=0;K<3;++K){
                N.Add(Normal);T.Emplace(Axis,false);UV.Emplace(K==1?1.:0.,K==2?1.:0.);
                Colors.Emplace(Ptr[2],Ptr[1],Ptr[0],255);
            }
            // M_DrivColour is two-sided. A reversed coincident triangle
            // would invert the lighting on the entire surface.
            I.Add(Base);I.Add(Base+2);I.Add(Base+1);
        }
    }
    void Install(FMesh* M,UMaterialInterface* Surface){
        M->CreateMeshSection(0,V,I,N,UV,Colors,T,false);
        M->SetMaterial(0,Surface);
    }
};
static bool Prop(FMesh* M,int32 Id,UMaterialInterface* Surface){
    TArray<uint8> Buffer;
    if(!Load(Buffer,Id==-2?FString(TEXT("gasbu-arena.bin")):Id<0?FString(TEXT("hamar-arena.bin")):FString::Printf(TEXT("hamar-extra%d.bin"),Id)) ||
        Buffer.Num()%40 || Buffer.Num()>8000000)return false;
    FGeometry G;G.Reserve(Buffer.Num()/40);G.Append(Buffer.GetData(),Buffer.Num()/40);
    G.Install(M,Surface);return true;
}
static bool Index(bool LongRide,TArray<uint8>& Road,TArray<uint8>& Flora,TArray<int32>& Starts,
                  TArray<int32>& Models,TSharedPtr<FDrivDetailStream>& Stream){
    const FString Name=LongRide?TEXT("hamar-tangen"):TEXT("hamar-gasbu");
    const FString Core=FDrivDetailStream::Base(Name);
    if(!Core.IsEmpty()){
        const int64 Size=IFileManager::Get().FileSize(*Core);
        if(Size<8 || Size>64000000 || !FFileHelper::LoadFileToArray(Road,*Core) || Road.Num()!=Size)return false;
    }else if(!Load(Road,Name+TEXT(".bin")))return false;
    if(!Load(Flora,TEXT("hamar-flora.bin")))return false;
    FSpanReader Plant{Flora};
    for(int32 Type=0;Type<26;++Type){
        Models.Add(Plant.Cursor);
        const int32 Count=Plant.Integer();
        if(Count<=0 || Count>2000 || !Plant.Skip(40*Count))return false;
    }
    if(Plant.Cursor!=Flora.Num())return false;
    FSpanReader R{Road};
    if(R.Integer()!=0x324d4148)return false;
    const int32 Num=R.Integer();
    if(Num!=(LongRide?622:253))return false;
    for(int32 Cell=0;Cell<Num;++Cell){
        Starts.Add(R.Cursor);
        const int32 Faces=R.Integer(),Plants=R.Integer();
        if(Faces<0||Faces>(LongRide?30000:65000)||Plants<0||Plants>(LongRide?512:900)||!R.Skip(40*Faces))return false;
        for(int32 J=0;J<Plants;++J){
            if(!Models.IsValidIndex(R.Integer())||!R.Skip(20))return false;
        }
    }
    if(R.Cursor!=Road.Num())return false;
    if(!Core.IsEmpty()){
        Stream=MakeShared<FDrivDetailStream>();
        Stream->Open(Name,Core,Num,false);
    }
    return true;
}
static void Tile(FMesh* Part,UMaterialInterface* Surface,const TArray<uint8>& Road,const TArray<uint8>& Flora,
                 const TArray<int32>& Models,int32 Offset,const FDrivDetailCell* Detail){
    FSpanReader R{Road,Offset};
    const int32 Faces=R.Integer(),Plants=R.Integer();
    const int32 ExtraFaces=Detail?Detail->Faces.Num()/40:0,ExtraPlants=Detail?Detail->Plants.Num()/24:0;
    FGeometry G,Paving;G.Reserve(Faces+ExtraFaces+(Plants+ExtraPlants)*150);Paving.Reserve(1000);
    G.Append(Road.GetData()+R.Cursor,Faces,FVector::ZeroVector,1.,0.,&Paving);R.Skip(Faces*40);
    if(ExtraFaces)G.Append(Detail->Faces.GetData(),ExtraFaces,FVector::ZeroVector,1.,0.,&Paving);
    auto Populate=[&](FSpanReader Source,int32 Number){
        for(int32 J=0;J<Number;++J){
            const int32 Type=Source.Integer();
            float P[5];FMemory::Memcpy(P,Source.Data.GetData()+Source.Cursor,20);Source.Skip(20);
            FSpanReader F{Flora,Models[Type]};const int32 Count=F.Integer();
            G.Append(Flora.GetData()+F.Cursor,Count,FVector(P[0],P[1],P[2]),P[3],P[4]);
        }
    };
    Populate(R,Plants);
    if(ExtraPlants)Populate(FSpanReader{Detail->Plants},ExtraPlants);
    G.Install(Part,Surface);
    if(Paving.V.IsEmpty())Part->ClearMeshSection(1);
    else Part->CreateMeshSection(1,Paving.V,Paving.I,Paving.N,Paving.UV,Paving.SurfaceUV,{},{},Paving.Colors,Paving.T,false);
}
}
