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
        // Leave the stone stair, nameboard and the view up to the towers
        // unobstructed. Preserve the original stands on either side.
        if(Item[0]<-1100.f && Item[0]>-1181.f && Item[1]>462.f && Item[1]<486.f)continue;
        const double D=Item[5], H=100.*Item[3];
        const int32 Tag=FMath::FloorToInt(Item[0]/95.)*300+FMath::FloorToInt(Item[1]/95.);
        if (Tag!=Cell) { Layer.Draw(Mesh,Mat,81000.f); Under.Draw(Mesh,Mat,18000.f); Cell=Tag; }
        const FVector P(Item[0]*100.,Item[1]*100.,Item[2]*100.-55.);
        const int32 Kind=int32(Item[4]);
        const double Heading=G.Random()*Circle;
        const double Width=FMath::Min((D-2.83)*87.,H*((Kind>2?.248:.167)+.09*G.Random()));
        // Sun-facing groves against the shaded side of the Ekeberg ridge.
        // Preserve russet pockets between the dark conifers and silver birch.
        constexpr uint32 Fall[]={0x2f5e47,0x406044,0x416b47,0x567a3d,0x92a950,0x61863d,0xb79536,0xb96832,0x938e35,0x648242};
        const double Stand=.5+.28*std::sin(.051*Item[0])+.22*std::cos(.093*Item[1]);
        const FColor C=Tone(Colour(Fall[Kind<3?Kind:G.Stream.RandRange(3,Kind==7||Stand<.44?5:9)]),.83+G.Random()*.32);
        if(Kind==7)
        {
            Under.Foliage(P,Width*1.87,H,Heading,7,C,3,.42);
            continue;
        }
        // Use the city's existing surveyed roots. D measures the gap to the
        // route. Keep the closest crowns off the street and reserve some
        // warm autumn trees among the new broadleaves in the park.
        const double Crown=FMath::Min((D-3.65)*88.,Width*(1.48+.26*Stand));
        const bool Model=D<33.+11.*Stand && (Kind!=5 || Stand>.36) &&
            Models.Place(Kind>2,P,H,Crown,Heading);
        // Keep the same random sequence for unmodified neighbours. The
        // geometry writers honour bOmit, while the stream advances normally.
        G.bOmit=Layer.bOmit=Model;
        if (D<22. && G.Remaining()>1000)
        {
            if(Kind<3) Spruce(G,Layer,P,H,Width,Heading,C,Kind);
            else Broadleaf(G,Layer,P,H,FMath::Min(Width*1.19,Crown),Heading,C,Kind==4);
        }
        else if (D<58. && Kind>2)
        {
            const FVector Stem=ZAxis*H+Direction(Heading)*(.034*H);
            G.Limb(P-ZAxis*65.,P+Stem*.85,H*.0098,H*.0017,Colour(Kind==4?0xaaa69b:0x5c4938),6);
            Layer.CopseCrown(P,Stem,Width*1.25,Heading,C,Kind==4);
            // Forks along the crowns on the downhill side of Ekeberg.
            if(D<37.)for(int32 J=0;J<3;++J){
                const FVector Out=Direction(Heading+J*2.4),Fork=P+Stem*(.32+J*.112);
                const FVector Tip=Fork+Out*(.59*Width)+Stem*.19;
                G.Limb(Fork,Tip,H*.0046,H*.0013,Colour(Kind==4?0x999789:0x625343),4);
                Layer.LeafFork(Tip-Stem*.055,Width*.48,H*.205,Heading+J,6,Tone(C,.93),2,.46,Out*(.25*Width));
            }
        }
        else
        {
            G.Limb(P-ZAxis*95.,P+ZAxis*.74*H,H*.012,H*.003,Colour(0x5c4b38),5);
            Layer.Foliage(P,Width,H,Heading,Kind,C,2,.26);
        }
        G.bOmit=Layer.bOmit=false;
        if (D<55. && Item[0]<-665.)
        {
            // Restrict the understorey to each root's clear radius. The
            // closest layer of grass uses separate leaves from the shrubs.
            const double Pocket=FMath::Clamp((D-6.4)*91.,0.,205.);
            for(int32 J=0;Pocket>38. && J<4;++J)
            {
                const FVector Q=P+Direction(G.Random()*Circle)*G.Random()*Pocket+ZAxis*24.;
                const double Size=FMath::Min(Pocket*.72,51.+82.*G.Random());
                Under.Foliage(Q,Size,Size*1.51,Heading+.72*J,7,Tone(Colour(0x557239),.68+.48*Stand),2,.32);
                if(D<25.)Under.Foliage(Q+ZAxis*23.,42.,38.+48.*G.Random(),Heading+J*1.94,
                                       J%2?8:9,Tone(Colour(0x91a44d),.69+.38*Stand),2,.23);
            }
        }
    }
    Layer.Draw(Mesh,Mat,81000.f); Under.Draw(Mesh,Mat,18000.f);
    // Root the Tryvann meadow atlas on actual sloped verge triangles.
    FRandomStream VergeRng(28857);
    auto Sample=[&](){return double(VergeRng.FRand());};
    int32 VergeCell=-1;
    for(const auto& Bed:Lots.Verge){
        const int32 Zone=int32(Bed.Station/112.);
        if(Zone!=VergeCell){Under.Draw(Mesh,Mat,16500.f);VergeCell=Zone;}
        const FVector Origin(Bed.X,Bed.Y,Bed.Z),Along=Direction(Bed.Heading);
        const double Pocket=.5+.24*std::sin(Bed.Station*.31+Bed.X*.003)+.24*std::cos(Bed.Y*.00069);
        if(Pocket<.14)continue;
        for(int32 J=-1;J<=1;++J){
            const double Size=22.+Sample()*31.+Pocket*15.;
            const FVector Root=Origin+Along*(J*46.+20.*(Sample()-.5))-ZAxis*(6.+5.*std::abs(J));
            Under.Foliage(Root,Size,Size*.82,Sample()*Circle,J?8:10,
                Tone(Colour(0xa2b479),.73+.35*Sample()),2,.26);
            if(Pocket>.55 && Sample()>.54)
                Under.Foliage(Root,38.,Size*1.29,Sample()*Circle,Pocket>.72?14:13,Colour(0xe8e1d4),2,.31);
        }
        if(Pocket>.46 && Sample()<.62){
            const double H=46.+(Bed.Meadow?49.:30.)*Sample();
            Under.Foliage(Origin-ZAxis*12.,H*.72,H,Sample()*Circle,7,
                Tone(Colour(Pocket>.65?0x466032:0x6b893e),.80+.35*Sample()),3,.41);
        }
    }
    Under.Draw(Mesh,Mat,16500.f);
    Models.Commit();
    TArray<FVector2D> UV;
    for(int32 I=0;I<G.Positions.Num();++I) UV.Add(DrivLandscapeUV(G.Positions[I],G.Colours[I]));
    Mesh->CreateMeshSection(0,G.Positions,G.Faces,G.Normals,UV,G.Colours,{},false);
    UE_LOG(LogTemp,Display,TEXT("DRIV: %d trees."),Input.Num()/24);
}
