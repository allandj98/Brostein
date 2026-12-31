#pragma once

// Shared Canvas primitives for the live HUD, pause menu and controls.
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"

namespace DrivMarine
{
    inline FLinearColor Tint(uint32 Rgb,float Alpha=1.f)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Rgb>>16),uint8(Rgb>>8),uint8(Rgb))).CopyWithNewOpacity(Alpha);
    }
    inline const FLinearColor Ink=Tint(0x171717,.956f), Card=Tint(0x202020,.987f),
        Stroke=Tint(0x434343), Face=Tint(0x2c2c2c), Hot=Tint(0x414141), Soft=Tint(0x292929),
        White=Tint(0xf0efec), Secondary=Tint(0xb8b7b2), Accent=Tint(0xe3e1db),
        Primary=Tint(0x44483e), Selected=Tint(0x53594b), Positive=Tint(0xbcf577),
        Pulse=Tint(0xff94a6), Inactive=Tint(0x93928e);
    constexpr int SheetW=2048,SheetH=352,DigitsH=144,MaskX=8,MaskY=152,R=48;

    // The mark lives in the free part of the digit atlas. The sheet remains a single texture.
    inline bool MarkReady=false;
    // Add a white alpha mask under the existing figures in the same texture.
    // A quarter of the circle forms each corner, independent of panel aspect.
    inline void Prepare(TArray<uint8>& Pixels)
    {
        Pixels.SetNumZeroed(SheetW*SheetH*4);
        TArray<uint8> Mark;
        const FString File=FPaths::ProjectContentDir()/TEXT("Rides/Tempo.bgra");
        MarkReady=FFileHelper::LoadFileToArray(Mark,*File) && Mark.Num()==840*178*4;
        if(MarkReady)for(int Row=0;Row<178;++Row)
            FMemory::Memcpy(Pixels.GetData()+4*((152+Row)*SheetW+128),Mark.GetData()+Row*840*4,840*4);
        for(int32 J=0;J<2*R;++J) for(int32 I=0;I<2*R;++I)
        {
            const float X=I+.5f-R,Y=J+.5f-R;
            const float Coverage=FMath::Clamp(.5f+.34f*(R-.5f-FMath::Sqrt(X*X+Y*Y)),0.f,1.f);
            uint8* P=Pixels.GetData()+4*((MaskY+J)*SheetW+MaskX+I);
            P[0]=P[1]=P[2]=255;
            P[3]=uint8(255.f*Coverage+.5f);
        }
    }

    struct FCaption : FCanvasTextStringViewItem
    {
        using FCanvasTextStringViewItem::FCanvasTextStringViewItem;
        using FCanvasTextStringViewItem::GetTextSize;
    };

    struct FPainter
    {
        AHUD& Owner;
        UCanvas* Canvas;
        UTexture2D* Sheet;
        UFont* Typeface;
        float Scale;
        bool RideShadow=false;

        void Brand(float X,float Y,float W) const
        {
            if(Sheet && MarkReady)
                Owner.DrawTexture(Sheet,X*Scale,Y*Scale,W*Scale,W*Scale*(178.f/840.f),128.f/SheetW,152.f/SheetH,
                    840.f/SheetW,178.f/SheetH,FLinearColor::White,BLEND_Translucent);
            else Caption(X,Y+1,TEXT("BROSTEIN"),White,14.f,W,false,true);
        }
        void Rect(float X,float Y,float W,float H,FLinearColor Colour,float Radius=-1.f) const
        {
            if(W<=0 || H<=0) return;
            if(Radius<0.f) Radius=(W>=32.f && H>=32.f) ? (H>=72.f?18.f:12.f) : 0.f;
            if(!Sheet || Radius<=0.f)
            {
                Owner.DrawRect(Colour,X*Scale,Y*Scale,W*Scale,H*Scale);
                return;
            }
            const float U=FMath::RoundToFloat(X*Scale), V=FMath::RoundToFloat(Y*Scale);
            const float Right=FMath::RoundToFloat((X+W)*Scale), Bottom=FMath::RoundToFloat((Y+H)*Scale);
            const float Edge=FMath::Min(FMath::RoundToFloat(Radius*Scale),.5f*FMath::Min(Right-U,Bottom-V));
            const auto Tile=[&](float A,float B,float C,float D,float SX,float SY,float SW,float SH)
            {
                if(C>A && D>B) Owner.DrawTexture(Sheet,A,B,C-A,D-B,(MaskX+SX)/SheetW,
                    (MaskY+SY)/SheetH,SW/SheetW,SH/SheetH,Colour,BLEND_Translucent);
            };
            Tile(U+Edge,V,Right-Edge,Bottom,R,R,1,1);
            Tile(U,V+Edge,U+Edge,Bottom-Edge,R,R,1,1);
            Tile(Right-Edge,V+Edge,Right,Bottom-Edge,R,R,1,1);
            Tile(U,V,U+Edge,V+Edge,0,0,R,R);
            Tile(Right-Edge,V,Right,V+Edge,R,0,R,R);
            Tile(U,Bottom-Edge,U+Edge,Bottom,0,R,R,R);
            Tile(Right-Edge,Bottom-Edge,Right,Bottom,R,R,R,R);
        }

        // Ask the engine for glyphs at the physical pixel size, with integer
        // origins. A bounded label is reduced only if the measured run needs it.
        void Caption(float X,float Y,const FString& S,FLinearColor Colour,float Size=14.f,
            float Width=0.f,bool Centre=false,bool Bold=false) const
        {
            if(!Typeface || S.IsEmpty()) return;
            FSlateFontInfo Font=Typeface->GetLegacySlateFontInfo();
            Font.TypefaceFontName=Bold || Size>=18.f || Size<=13.f ? FName(TEXT("Bold")) : FName(TEXT("Regular"));
            Font.Size=FMath::Max(6.f,FMath::RoundToFloat(Scale*Size*.665f));
            Font.LetterSpacing=Size<=14.f ? 32 : 0;
            FCaption Item(FVector2D::ZeroVector,FStringView(S),Font,Colour);
            const FVector2D Extent=Item.GetTextSize(1.f);
            const double Fit=Width>0.f && Extent.X>Scale*Width ? Scale*Width/Extent.X : 1.;
            Item.Scale=FVector2D(Fit,Fit);
            Item.Position=FVector2D(FMath::RoundToFloat(X*Scale+(Centre?(Width*Scale-Extent.X*Fit)*.5:0.)),
                FMath::RoundToFloat((Y+Size*.5f)*Scale-Extent.Y*Fit*.5));
            if(RideShadow)Item.EnableShadow(FLinearColor(0.f,0.f,0.f,.65f*Colour.A),FVector2D(1.,1.));
            Canvas->DrawItem(Item);
        }
    };
}

