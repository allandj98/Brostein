#pragma once
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Weather for the climb. The layout is a small, continuous density field,
// never a sky photograph. UE's volume still computes the cloud profiles,
// per-sample erosion, atmospheric transmittance and sunlight in world space.
namespace DrivSkyArt
{
    inline float Fade(float T) { return T*T*(3.f-2.f*T); }

    // Periodic value noise. Each octave wraps at exactly the same world
    // distance, including the two low-frequency coordinate distortions.
    inline float Field(float U,float V,int32 NX,int32 NY,uint32 Salt)
    {
        const float X=U*NX,Y=V*NY;
        const int32 I=FMath::FloorToInt(X),J=FMath::FloorToInt(Y);
        const float A=Fade(X-I),B=Fade(Y-J);
        auto At=[&](int32 Col,int32 Row)
        {
            uint32 H=uint32((Col%NX+NX)%NX)*0x86b831e3u;
            H^=uint32((Row%NY+NY)%NY)*0x17f984d5u;
            H^=Salt;
            H^=H>>16; H*=0x7feb352du;
            H^=H>>15; H*=0x846ca68bu; H^=H>>16;
            return float(H>>8)*(1.f/16777216.f);
        };
        return FMath::Lerp(FMath::Lerp(At(I,J),At(I+1,J),A),
                            FMath::Lerp(At(I,J+1),At(I+1,J+1),A),B);
    }

    // A 32 km weather map in linear data space. Broad bands carry finer,
    // slanted wisps. Smooth ramps retain silver lining along the windward
    // edge and a deep central core without a hard binary cloud cutout.
    inline UTexture2D* Weather()
    {
        constexpr int32 Size=256;
        TArray<uint8> Pixels;
        Pixels.SetNumUninitialized(Size*Size*4);
        auto Ramp=[](float N,float Low,float High)
        { return Fade(FMath::Clamp((N-Low)/(High-Low),0.f,1.f)); };
        for(int32 Row=0;Row<Size;++Row)
        for(int32 Col=0;Col<Size;++Col)
        {
            const float U=(Col+.5f)/Size,V=(Row+.5f)/Size;
            const float X=U+.11f*(Field(U,V,4,4,177u)-.5f);
            const float Y=V+.075f*(Field(U,V,5,6,103u)-.5f);
            const float Bank=.52f*Field(X,Y,5,8,461u)+.28f*Field(X,Y,11,17,607u)
                            +.14f*Field(X,Y,23,29,851u)+.06f*Field(X,Y,47,59,373u);
            const float Veil=Field(X+.22f*Field(U,V,4,3,23u),Y,3,12,731u);
            const float Wisp=Field(U,V+U,4,25,137u);
            const int32 P=(Row*Size+Col)*4;
            // UE's layout texture uses R for low broken cloud, G for
            // altostratus, B for cirrostratus and A for storms. BGRA8 here.
            Pixels[P+0]=uint8(119.f*Ramp(Wisp,.51f,.91f));
            Pixels[P+1]=uint8(136.f*Ramp(Veil,.52f,.94f));
            Pixels[P+2]=uint8(247.f*Ramp(Bank,.404f,.704f));
            Pixels[P+3]=0;
        }
        UTexture2D* Map=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8,NAME_None,
            TConstArrayView64<uint8>(Pixels.GetData(),Pixels.Num()));
        if(Map)
        {
            Map->SRGB=false;
            Map->UpdateResource();
        }
        return Map;
    }

    // Call after the stock cloud defaults and before cloud registration.
    // -DrivStockSky retains all of the original lighting settings.
    // -DrivStockWeather keeps the engine layout with this light and wind.
    inline void Apply(USkyAtmosphereComponent* Sky,UVolumetricCloudComponent* Clouds,
                      UMaterialInterface* Vapour,bool Dusk)
    {
        const TCHAR* Args=FCommandLine::Get();
        if(!Sky || !Clouds || !Vapour || FParse::Param(Args,TEXT("DrivStockSky"))) return;
        UMaterialInstanceDynamic* Air=UMaterialInstanceDynamic::Create(Vapour,Clouds);
        if(!Air) return;
        bool Custom=false;
        if(!FParse::Param(Args,TEXT("DrivStockWeather")))
        {
            if(UTexture2D* Pattern=Weather())
            {
                Air->SetTextureParameterValue(TEXT("Layout_CloudGlobalPattern"),Pattern);
                Custom=true;
            }
        }

        // Stock global pattern repeats at 256 km. Compose nearer, smaller
        // breaks overhead while retaining a broad outer bank at low angles.
        Air->SetScalarParameterValue(TEXT("Layout_CloudGlobalScale"),Custom ? 32.f : 142.f);
        Air->SetVectorParameterValue(TEXT("Layout_CloudType"),FLinearColor(1.12f,.66f,.46f,0.f));
        Air->SetVectorParameterValue(TEXT("Layout_CloudPerTypeScale"),FLinearColor(1.f,.82f,1.21f,1.f));
        Air->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),Custom ? -.105f : -.146f);
        Air->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),Dusk ? .0108f : .0124f);

        // Different noise advections roll the edges over the slower body.
        // These are shader time controls. No per-frame texture or CPU update.
        Air->SetVectorParameterValue(TEXT("Layout_WindControls"),FLinearColor(1.32f,.65f,.16f,.84f));
        Air->SetVectorParameterValue(TEXT("Noise1_Coordinates"),FLinearColor(3.86f,4.64f,7.35f,7.4f));
        Air->SetVectorParameterValue(TEXT("Noise2_Coordinates"),FLinearColor(44.f,53.f,61.f,-5.35f));
        Air->SetVectorParameterValue(TEXT("Noise_Bias"),FLinearColor(.49f,.71f,.5f,0.f));
        Air->SetVectorParameterValue(TEXT("Noise_Strength"),FLinearColor(.73f,.127f,.044f,2.5f));

        // Low-angle sunlight warms the leading edge. Preserve skylight on
        // the underside and keep multiple scattering out of the white clip.
        Air->SetVectorParameterValue(TEXT("Cloud_AlbedoColor"),Dusk ?
            FLinearColor(.988f,.88f,.801f,.60f) : FLinearColor(.994f,.97f,.938f,.63f));
        Air->SetVectorParameterValue(TEXT("Multiscatter_Controls"),FLinearColor(.59f,.34f,.22f,1.f));
        Air->SetVectorParameterValue(TEXT("Phase_Controls"),FLinearColor(.79f,.09f,.53f,1.f));
        Clouds->SetMaterial(Air);
        Clouds->SetLayerBottomAltitude(Dusk ? 1.85f : 1.58f);
        Clouds->SetLayerHeight(3.91f);
        Clouds->SetSkyLightCloudBottomOcclusion(.52f);
        Clouds->SetViewSampleCountScale(1.20f);
        Clouds->SetShadowViewSampleCountScale(.62f);
        Clouds->SetReflectionViewSampleCountScale(.25f);

        // Keep the original sun, road fog, exposure and directional shadows.
        // Less aerosol glare leaves a pale horizon and deeper blue overhead.
        Sky->SetSkyLuminanceFactor(Dusk ? FLinearColor(1.10f,1.08f,1.30f) :
                                           FLinearColor(.90f,1.23f,1.61f));
        Sky->SetMieScatteringScale(Dusk ? .00455f : .00315f);
        Sky->SetMieAnisotropy(Dusk ? .82f : .78f);
    }
}
