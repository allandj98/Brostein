#pragma once

#include "CoreMinimal.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "Misc/Compression.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

// Offline map rasters projected into the course's own XY frame. The HUD owns
// one atlas and only holds the four quadrants around the rider on the GPU.
class FStreetAtlas
{
    struct FBlock { int64 Offset; int32 Bytes, Text; };
    struct FNamePoint { FVector2D XY; FString Title; int32 Kind; };
    static constexpr int32 Size=512, Pitch=Size*4, Bytes=Pitch*Size;
    TUniquePtr<FArchive> Reader;
    TMap<FIntVector,FBlock> Blocks;
    TStrongObjectPtr<UTexture2D> Sheet;
    TArray<FNamePoint> Names;
    FString Area;
    int32 Spans[2]={800,6400}, LastLevel=-1;
    FVector2D Origin=FVector2D::ZeroVector;

    void Open(const FString& Key)
    {
        Area=Key; LastLevel=-1;
        Sheet.Reset(); Blocks.Reset(); Names.Reset();
        const FString Root=FPaths::ProjectContentDir();
        const FString Leaf=Key+TEXT(".dmap");
        FString File=Root/TEXT("Rides/Maps")/Leaf;
        if(!FPaths::FileExists(File))File=Root/TEXT("DrivData/Maps")/Leaf;
        Reader.Reset(IFileManager::Get().CreateFileReader(*File,FILEREAD_Silent));
        if(!Reader || Reader->TotalSize()<16)return;
        int32 Header[4];
        Reader->Serialize(Header,sizeof(Header));
        if(Header[0]!=0x31414D44 || Header[1]<1 || Header[1]>16384 ||
            Header[2]<100 || Header[2]>2000 || Header[3]<500 || Header[3]>10000)return;
        Spans[0]=Header[2]; Spans[1]=Header[3];
        for(int32 I=0;I<Header[1];++I){
            int32 Row[5];
            if(Reader->Tell()+sizeof(Row)>uint64(Reader->TotalSize())){ Blocks.Reset(); return; }
            Reader->Serialize(Row,sizeof(Row));
            const int64 Offset=Reader->Tell();
            if(Reader->IsError() || Row[3]<1 || Row[3]>Bytes+4096 || Row[4]<0 || Row[4]>524288 ||
                Offset+Row[3]+Row[4]>Reader->TotalSize()){ Blocks.Reset(); return; }
            Blocks.Add(FIntVector(Row[0],Row[1],Row[2]),FBlock{Offset,Row[3],Row[4]});
            Reader->Seek(Offset+Row[3]+Row[4]);
        }
    }

    bool Compose(const FVector2D& Local,int32 Level)
    {
        if(Blocks.IsEmpty() || !Reader || Reader->IsError())return false;
        const double Span=Spans[Level];
        // Small overlap prevents repeated uploads near a boundary.
        if(LastLevel==Level && (Local-Origin).GetAbsMax()<Span*.505)return Sheet.IsValid();
        const int32 I=FMath::RoundToInt(Local.X/Span), J=FMath::RoundToInt(Local.Y/Span);
        Origin=FVector2D(I*Span,J*Span);
        LastLevel=Level;
        Names.Reset(); Sheet.Reset();
        TArray<uint8> Data, Raw, Image;
        Image.SetNumUninitialized(4*Bytes);
        Raw.SetNumUninitialized(Bytes);
        for(int32 A=0;A<2;A++)for(int32 B=0;B<2;B++){
            const FBlock* Block=Blocks.Find(FIntVector(Level,I-A,J+B-1));
            if(!Block)return false;
            Data.SetNumUninitialized(Block->Bytes+Block->Text+1);
            Reader->Seek(Block->Offset);
            Reader->Serialize(Data.GetData(),Data.Num()-1);
            if(Reader->IsError() || !FCompression::UncompressMemory(NAME_Zlib,Raw.GetData(),Bytes,Data.GetData(),Block->Bytes))return false;
            for(int32 Y=0;Y<Size;Y++)
                FMemory::Memcpy(Image.GetData()+((A*Size+Y)*2+B)*Pitch,Raw.GetData()+Y*Pitch,Pitch);
            if(!Block->Text)continue;
            Data.Last()=0;
            const FString Labels(UTF8_TO_TCHAR(reinterpret_cast<const char*>(Data.GetData()+Block->Bytes)));
            TArray<FString> Lines,Fields;
            Labels.ParseIntoArrayLines(Lines,true);
            for(const auto& Line:Lines){
                if(Line.ParseIntoArray(Fields,TEXT("\t"),false)!=4 || Fields[3].Len()>40)continue;
                const FVector2D XY(FCString::Atod(*Fields[1]),FCString::Atod(*Fields[2]));
                if(!XY.ContainsNaN())Names.Add(FNamePoint{XY,Fields[3],FCString::Atoi(*Fields[0])});
            }
        }
        UTexture2D* Tex=UTexture2D::CreateTransient(2*Size,2*Size,PF_B8G8R8A8);
        if(!Tex || !Tex->GetPlatformData())return false;
        Sheet.Reset(Tex);
        FTexture2DMipMap& Mip=Tex->GetPlatformData()->Mips[0];
        void* Pixels=Mip.BulkData.Lock(LOCK_READ_WRITE);
        FMemory::Memcpy(Pixels,Image.GetData(),Image.Num());
        Mip.BulkData.Unlock();
        Tex->SRGB=true;
        Tex->Filter=TF_Bilinear;
        Tex->UpdateResource();
        return true;
    }
public:
    static FVector2D North(const FString& AreaId,const FVector& Ahead,const FVector& Side)
    {
        if(AreaId.EndsWith(TEXT("47")) || AreaId==TEXT("belgia") || AreaId==TEXT("kopparen"))return FVector2D(-Side.Y,Ahead.Y);
        if(AreaId==TEXT("hamar") || AreaId==TEXT("lyse") || AreaId.StartsWith(TEXT("torrox-")))return FVector2D::ZeroVector;
        return FVector2D(Side.X,-Ahead.X);
    }
    // Use the same forward/right vectors as the rider, the route and peers.
    // Inverse-project the four HUD corners, so rotation never spills outside.
    template<class TGuide,class TLabel>
    bool PaintMap(const TCHAR* Key,UCanvas* Surface,double Scale,FVector2D Anchor,
                  FVector Focus,FVector Ahead,FVector Side,double Ratio,bool Wide,
                  const TGuide& Guide,const TLabel& Label)
    {
        if(Area!=Key)Open(Key);
        const FVector2D Local(Focus.X*.01,Focus.Y*.01), Right(Side.X,Side.Y), Up(Ahead.X,Ahead.Y);
        const int32 Level=Wide?1:0;
        if(!Compose(Local,Level))return false;
        const FVector2D Corners[]={{-142.,-107.},{142.,-107.},{142.,62.},{-142.,62.}};
        FVector2D Screen[4],UV[4];
        for(int K=0;K<4;K++){
            const FVector2D D=Local-Origin+(Right*Corners[K].X-Up*Corners[K].Y)/Ratio;
            Screen[K]=(Anchor+Corners[K])*Scale;
            UV[K]=FVector2D(.5,.5)+FVector2D(D.Y,-D.X)/(2.*Spans[Level]);
        }
        TArray<FCanvasUVTri> Pair;
        Pair.SetNum(2);
        for(int K=0;K<2;K++){
            auto& Tri=Pair[K];
            Tri.V0_Pos=Screen[0]; Tri.V1_Pos=Screen[K+1]; Tri.V2_Pos=Screen[K+2];
            Tri.V0_UV=UV[0]; Tri.V1_UV=UV[K+1]; Tri.V2_UV=UV[K+2];
            Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=FLinearColor::White;
        }
        Surface->K2_DrawTriangle(Sheet.Get(),MoveTemp(Pair));

        struct FCandidate { int32 Index; FVector2D Point; double Score; };
        TArray<FCandidate,TInlineAllocator<32>> Seen;
        const FVector2D Mid(0.,-22.);
        for(int32 I=0;I<Names.Num();I++){
            const auto& Tag=Names[I];
            const FVector2D D=(Tag.XY-Local)*Ratio;
            if(D.SizeSquared()>180.*180.)continue;
            const FVector2D P(FVector2D::DotProduct(D,Right),-FVector2D::DotProduct(D,Up));
            if(FMath::Abs(P.X)>137. || P.Y< -102. || P.Y>57.)continue;
            Seen.Add(FCandidate{I,P,Tag.Kind*40000.+(P-Mid).SizeSquared()});
        }
        Seen.Sort([](const FCandidate& A,const FCandidate& B){return A.Score<B.Score;});
        TArray<FBox2D,TInlineAllocator<8>> Used;
        Used.Emplace(FVector2D(-20.,-21.),FVector2D(20.,21.));
        Used.Emplace(FVector2D(103.,-107.),FVector2D(142.,-68.));
        Used.Emplace(FVector2D(-142.,29.),FVector2D(-67.,62.));
        TArray<int32,TInlineAllocator<4>> Chosen;
        for(const auto& Item:Seen){
            const FNamePoint& Tag=Names[Item.Index];
            if(Chosen.ContainsByPredicate([&](int32 K){return Tag.Title==Names[K].Title;}))continue;
            const bool Major=Tag.Kind<2;
            const float SizePt=Major?14.f:12.f;
            const double Half=FMath::Min(71.,4.+Tag.Title.Len()*(Major?3.9:3.4));
            // Prefer an unchanged label. If a road, rider, compass or scale
            // would hide letters, move a few pixels or omit this candidate.
            const FVector2D Padding(Half+3.,11.);
            FVector2D P=Item.Point;
            bool Placed=false;
            const double DX=FMath::Min(48.,Half+10.);
            for(const FVector2D Shift : {FVector2D(0.,0.),FVector2D(0.,-16.),FVector2D(0.,16.),
                FVector2D(16.,0.),FVector2D(-16.,0.),FVector2D(32.,0.),FVector2D(-32.,0.),
                FVector2D(0.,-34.),FVector2D(0.,34.),FVector2D(DX,0.),FVector2D(-DX,0.),
                FVector2D(24.,-24.),FVector2D(-24.,-24.),FVector2D(24.,24.),FVector2D(-24.,24.)}){
                P=Item.Point+Shift;
                P.X=FMath::Clamp(P.X,-136.+Half,136.-Half);
                P.Y=FMath::Clamp(P.Y,-94.,49.);
                if((P-Item.Point).SizeSquared()>49.*49.)continue;
                const FBox2D Bounds(P-Padding,P+Padding);
                if(Used.ContainsByPredicate([&](const FBox2D& B){return B.Intersect(Bounds);}))continue;
                const FVector2D Center=Anchor+P;
                if(Guide.ContainsByPredicate([&](const FVector2D& Q){
                    return FMath::Abs(Q.X-Center.X)<Half+6. && FMath::Abs(Q.Y-Center.Y)<13.;
                }))continue;
                Used.Add(Bounds); Chosen.Add(Item.Index);
                Placed=true;
                break;
            }
            if(!Placed)continue;
            const FVector2D At=Anchor+P-FVector2D(Half,SizePt*.5);
            const FLinearColor Text=Tag.Kind==1 ? FLinearColor(.014,.16,.32) : FLinearColor(.022,.062,.088);
            for(float Offset:{-1.f,1.f}){
                Label(At.X+Offset,At.Y,Tag.Title,FLinearColor::White,SizePt,Half*2.,true,true);
                Label(At.X,At.Y+Offset,Tag.Title,FLinearColor::White,SizePt,Half*2.,true,true);
            }
            Label(At.X,At.Y,Tag.Title,Text,SizePt,Half*2.,true,true);
            if(Chosen.Num()>=4)break;
        }
        return true;
    }
};
