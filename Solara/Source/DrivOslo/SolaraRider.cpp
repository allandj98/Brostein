#include "DrivGameMode.h"
#include "SolaraKit.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void ADrivPawn::Dress(bool bSave)
{
    Colours=Original;
    if(NumVerts==59064)
    {
        TArray<FVector> Bind;
        Bind.Reserve(NumVerts);
        for(int32 I=0;I<NumVerts;++I) Bind.Add(FVector(Animation[I]));
        SolaraKit::Dress(Colours,Bind,Kit,Helmet,BikePaint,Complexion);
        // Rebuild the separate static trim section on a bike change only.
        Rider->ClearMeshSection(1);
        if(!BikePaint)
        {
            FSolaraMesh Details;
            SolaraKit::Details(Details,BikePaint);
            Details.Submit(Rider,1,PaintMat);
        }
        Animate(false);
    }
    if(bSave)
    {
        const FString Settings=FString::Printf(TEXT("%d,%d,%d,%d"),Kit,Helmet,BikePaint,Complexion);
        if(!FFileHelper::SaveStringToFile(Settings,*(FPaths::ProjectSavedDir()/TEXT("SolaraLook.txt"))))
            UE_LOG(LogTemp,Warning,TEXT("SOLARA: Could not save rider preferences."));
    }
}

