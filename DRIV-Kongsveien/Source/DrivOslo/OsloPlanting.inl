#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if __has_include("Components/HierarchicalInstancedStaticMeshComponent.h")
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#endif

namespace DrivAutumn
{
#include "DrivForestModels.inl"
}

void BuildDrivAutumn(UProceduralMeshComponent* Mesh,const TArray<FVector>& Path,const FDrivLots& Lots)
{
    using namespace DrivAutumn;
    UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivCanopy.M_DrivCanopy"));
    TArray<uint8> Input;
    if (!Mat || !FFileHelper::LoadFileToArray(Input,*(FPaths::ProjectContentDir()/TEXT("DrivData/trees.bin")))) return;
    FAutumn G;
    FLeafLayer Layer, Under;
    FForestModels Models;
    Models.Read(Mesh);
    int32 Cell=-1;
    for (int32 K=0; K+24<=Input.Num(); K+=24)
    {
        float Item[6]; FMemory::Memcpy(Item,Input.GetData()+K,24);
        const double D=Item[5], H=100.*Item[3];
        const int32 Tag=FMath::FloorToInt(Item[0]/95.)*300+FMath::FloorToInt(Item[1]/95.);
        if (Tag!=Cell) { Layer.Draw(Mesh,Mat,81000.f); Under.Draw(Mesh,Mat,18000.f); Cell=Tag; }
        const FVector P(Item[0]*100.,Item[1]*100.,Item[2]*100.-55.);
        const int32 Kind=int32(Item[4]);
        const double Heading=G.Random()*Circle;
        const double Width=FMath::Min((D-2.83)*87.,H*((Kind>2?.248:.167)+.09*G.Random()));
        constexpr uint32 Fall[]={0x447348,0x5c7954,0x608448,0x839f52,0xabb54e,0x8ea03d,0xc9953b,0xce752b,0xb3a945,0x739a45};
        const FColor C=Tone(Colour(Fall[Kind<3?Kind:G.Stream.RandRange(3,Kind==7?5:9)]),.79+G.Random()*.38);
        if(Kind==7)
        {
            Under.Foliage(P,Width*1.87,H,Heading,7,C,3,.42);
            continue;
        }
        // Use the city's existing surveyed roots. D measures the gap to the
        // route. Keep the closest crowns off the street and reserve some
        // warm autumn trees among the new broadleaves in the park.
        const double Stand=.5+.28*std::sin(.051*Item[0])+.22*std::cos(.093*Item[1]);
        const double Crown=FMath::Min((D-3.65)*88.,Width*(1.48+.26*Stand));
        const bool Model=D<33.+11.*Stand && (Kind!=5 || Stand>.36) &&
            Models.Place(Kind>2,P,H,Crown,Heading);
        // Keep the same random sequence for unmodified neighbours. The
        // geometry writers honour bOmit, while the stream advances normally.
        G.bOmit=Layer.bOmit=Model;
        if (D<22. && G.Remaining()>1000)
        {
            if(Kind<3) Spruce(G,Layer,P,H,Width,Heading,C,Kind);
            else Broadleaf(G,Layer,P,H,Width,Heading,C,Kind==4);
        }
        else
        {
            G.Limb(P-ZAxis*95.,P+ZAxis*.74*H,H*.012,H*.003,Colour(0x5c4b38),5);
            Layer.Foliage(P,Width,H,Heading,Kind,C,2,.26);
        }
        G.bOmit=Layer.bOmit=false;
        if (D<55. && Item[0]<-665.)
        {
            for(int32 J=0;J<5;++J)
            {
                const FVector Q=P+Direction(G.Random()*Circle)*G.Random()*205.+ZAxis*24.;
                Under.Foliage(Q,101.,137.,Heading+.72*J,7,Tone(C,.73),3,.42);
            }
        }
    }
    Layer.Draw(Mesh,Mat,81000.f); Under.Draw(Mesh,Mat,18000.f);
    Models.Commit();
    TArray<FVector2D> UV;
    for(int32 I=0;I<G.Positions.Num();++I) UV.Add(DrivLandscapeUV(G.Positions[I],G.Colours[I]));
    Mesh->CreateMeshSection(0,G.Positions,G.Faces,G.Normals,UV,G.Colours,{},false);
    UE_LOG(LogTemp,Display,TEXT("DRIV: %d trees."),Input.Num()/24);
}
