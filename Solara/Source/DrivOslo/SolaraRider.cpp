#include "DrivGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

bool ADrivPawn::BindRider()
{
    auto Next=MakeUnique<FDrivRiders>();
    if(bLocalKit)
    {
        // The direct-launch menu uses the closest equivalents of its original colours.
        constexpr int32 Jersey[]={1,2,0,6,4,5}, Lid[]={0,1,6,3};
        Next->Style.Enabled=true;
        Next->Style.Bike=BikePaint;
        Next->Style.Jersey=Jersey[Kit];
        Next->Style.Helmet=Lid[Helmet];
    }
    if(!Next->Build(HeroMotion.GetData(),HeroMotion.Num(),false) || !Next->Style.Enabled) return false;
    if(bLocalKit)
    {
        // Apply the local skin choice to the exposed areas of the DRV2 mesh.
        const FColor Tone[]={FColor(223,154,116),FColor(250,201,169),FColor(189,115,80),
                            FColor(141,82,57),FColor(94,56,44)};
        const auto Skin=Tone[Complexion];
        auto& Palette=Next->Kit[0][0];
        TArray<bool> Seen;
        Seen.Init(false,Palette.Num());
        auto Tint=[&](int32 Begin,int32 End){
            for(int32 I=Begin;I<End;++I)
            {
                const int32 V=Next->Clip.Index(I);
                if(Seen[V])continue;
                Seen[V]=true;
                auto& C=Palette[V];
                if(C.R<62 || C.R<=1.13*C.G || C.G<=C.B)continue;
                const double Shade=C.R/223.;
                auto Byte=[Shade](uint8 Channel){return uint8(FMath::Min(255.,Channel*Shade));};
                C=FColor(Byte(Skin.R),Byte(Skin.G),Byte(Skin.B),C.A);
            }
        };
        Tint(55050,63846);
        for(int32 Side=0;Side<2;++Side) Tint(96774+Side*10938,105510+Side*10938);
        const TCHAR* Cmd=FCommandLine::Get();
        if(!FParse::Param(Cmd,TEXT("FtpCheck")) && !FParse::Param(Cmd,TEXT("SolaraCheck")))
            Session.Bike=FDrivBikePhysics::For(BikePaint);
    }
    Hero=MoveTemp(*Next);
    return true;
}

void ADrivPawn::Dress(bool bSave)
{
    if(!bLocalKit || !BindRider()) return;
    Animate(true);
    if(bSave)
    {
        const FString Settings=FString::Printf(TEXT("%d,%d,%d,%d"),Kit,Helmet,BikePaint,Complexion);
        if(!FFileHelper::SaveStringToFile(Settings,*(FPaths::ProjectSavedDir()/TEXT("SolaraKit2.txt"))))
            UE_LOG(LogTemp,Warning,TEXT("SOLARA: Could not save rider preferences."));
    }
}
