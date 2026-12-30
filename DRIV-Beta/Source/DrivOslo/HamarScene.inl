#include "Components/PointLightComponent.h"

namespace DrivHamar
{
// DrivSupporters' vector type and palette, with a summit pictogram and
// distances from the same repeat gate as ScenicTarget and the E prompt.
static void ClimbBoard(USceneComponent* Root,UMaterialInterface* Paint,
    const FVector& Centre,const FVector& Forward,int32 MetresLeft)
{
    DrivStreetArt::Shape Front;
    DrivSupporters::FBoard Board{Front};
    const FColor Ink(15,34,58),White(253,252,239);
    const FColor Accent=MetresLeft>1000?FColor(252,207,51):FColor(205,251,67);
    Front.Tube(FVector(-5.,0.,-51.),FVector(-5.,0.,242.),4.,3.,FColor(125,137,147),8);
    Board.Panel(-82.,-5.,82.,79.,0.,Ink);
    Board.Panel(-78.,0.,78.,58.,.38,Accent);
    Board.Panel(-74.,65.,-28.,69.,.44,White);
    Board.Panel(28.,65.,74.,69.,.44,White);
    auto Point=[](double Y,double Z){return DrivSupporters::FBoard::Point(Y,Z,.48);};
    Front.Quad(Point(-21,62),Point(-7,76),Point(-3,76),Point(10,62),-FVector::ForwardVector,White);
    Front.Quad(Point(1,62),Point(10,72),Point(13,72),Point(22,62),-FVector::ForwardVector,White);
    if(MetresLeft>=1000){
        if(MetresLeft==7000){
            Board.Panel(-59,44,-26,53,.94,Ink);
            Front.Quad(Point(-52,6),Point(-36,45),Point(-26,45),Point(-42,6),-FVector::ForwardVector,Ink);
        }else Board.Glyph(char('0'+MetresLeft/1000),-59,5,1.,9.,Ink);
        Board.Glyph('K',-12.,5.,.84,9.,Ink);
        Board.Glyph('M',23.,5.,.84,9.,Ink);
    }else{
        for(int32 I=0,Divisor=100;I<3;++I,Divisor/=10)
            Board.Glyph(char('0'+(MetresLeft/Divisor)%10),-71.+36.*I,6.,.94,9.,Ink);
        Board.Glyph('M',44.,6.,.75,9.,Ink);
    }
    Front.Quad(FVector(-8.,-82.,196.),FVector(-8.,82.,196.),FVector(-8.,82.,280.),
        FVector(-8.,-82.,280.),FVector::ForwardVector,FColor(99,111,119));
    for(double Side:{-1.,1.}){
        const double Y=82.*Side,H=238.+42.*Side;
        Front.Quad(FVector(-8.,Y,196.),FVector(-13.,Y,196.),FVector(-13.,Y,280.),
            FVector(-8.,Y,280.),FVector::RightVector*Side,Ink);
        Front.Quad(FVector(-8.,-82.,H),FVector(-13.,-82.,H),FVector(-13.,82.,H),
            FVector(-8.,82.,H),FVector::UpVector*Side,Ink);
    }
    FMesh* BoardMesh=NewObject<FMesh>(Root->GetOwner());
    BoardMesh->SetupAttachment(Root);
    BoardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BoardMesh->SetCanEverAffectNavigation(false);
    BoardMesh->SetCullDistance(24500.f);
    BoardMesh->SetMaterial(0,Paint);
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward).GetSafeNormal();
    BoardMesh->SetRelativeLocationAndRotation(Centre+Right*455.-FVector::UpVector*57.,
        FRotator(0.,Forward.Rotation().Yaw,0.));
    Front.Submit(BoardMesh);
    BoardMesh->RegisterComponent();
}

// Three low, wooded ridges with open breaks towards the lake. The two
// inshore belts form a continuous base below the streamed field edges.
// Horizon coordinates are in metres relative to the moving local datum.
static void Hedmark(FMesh* Part,UMaterialInterface* Paint,bool Soft)
{
    FGeometry Hills;
    constexpr int32 Steps=384;
    Hills.Reserve(Steps*12);
    auto Crown=[Soft](double A,int32 Tier){
        const double Phase=A+.83*Tier;
        const double Valley=FMath::SmoothStep(.05,.9,-FMath::Sin(A));
        const double Rise=.26*FMath::Sin(Phase*3.)+.17*FMath::Sin(Phase*8.+.36)
            +.09*FMath::Cos(Phase*17.)+.041*FMath::Sin(Phase*39.)+.016*FMath::Sin(Phase*99.);
        if(Soft)return 126.+(Tier==0?21.:Tier==1?83.:302.)*(1.+Rise-.77*Valley);
        return 126.+(Tier==0?53.:Tier==1?169.:357.)*(1.+Rise-.68*Valley);
    };
    auto Point=[&](double A,int32 Tier,int32 Band){
        const double Ridge=Tier==0?1050.:Tier==1?1990.:3650.;
        const double Base=Tier==0?330.:Tier==1?1140.:2090.;
        const double Blend=Band==0?0.:Band==1?.68:1.;
        const double Radius=FMath::Lerp(Base,Ridge,Blend);
        const double Height=FMath::Lerp(Tier==0?75.:111.,Crown(A,Tier),Blend);
        return FVector(Radius*FMath::Cos(A),Radius*FMath::Sin(A),Height);
    };
    const uint32 Tints[][2]={{0x6d8449,0x435f42},{0x536f53,0x48645a},{0x668485,0x617e82}};
    for(int32 Tier=0;Tier<3;++Tier){
        for(int32 Index=0;Index<Steps;++Index){
            const double A=2.*UE_DOUBLE_PI*Index/Steps,B=2.*UE_DOUBLE_PI*(Index+1)/Steps;
            for(int32 Band=0;Band<2;++Band){
                const FVector P=Point(A,Tier,Band),Q=Point(A,Tier,Band+1);
                const FVector R=Point(B,Tier,Band+1),S=Point(B,Tier,Band);
                const double Gain=.98+.046*FMath::Cos(A*16.+Tier)+.028*FMath::Sin(A*31.);
                const uint32 Distant[]={0x536f55,0x657e70,0x7d9691};
                const FColor Tint=Soft?Colour(Distant[Tier]):Colour(Tints[Tier][Band],Gain);
                Hills.Triangle(P,Q,R,Tint);
                Hills.Triangle(P,R,S,Tint);
                // Atmospheric perspective on the distant wooded slopes.
                // Constant up normals prevent visible radial lighting stripes.
                if(Soft)for(int32 J=Hills.N.Num()-6;J<Hills.N.Num();++J)Hills.N[J]=FVector::UpVector;
            }
        }
    }
    Part->SetCastShadow(false);
    Hills.Install(Part,Paint);
}
}

bool ADrivPawn::BuildHamar()
{
    UMaterialInterface* SurfaceH=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    if(!SurfaceH)SurfaceH=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineDebugMaterials/VertexColorViewMode_ColorOnly.VertexColorViewMode_ColorOnly"));
    if(!SurfaceH || !DrivHamar::Index(bHamarLong,HamarRoad,HamarFlora,HamarOffsets,HamarModels,SceneryStream) ||
        !DrivHamar::Prop(Land.Get(),bHamarLong?-1:-2,SurfaceH)){
        return false;
    }
    // The Gåsbu mesh and CSV use true north. Rotate the interior, its
    // lights and the animated skaters from the original track frame together.
    if(!bHamarLong)Land->SetRelativeLocationAndRotation(
        FRotator(0.,25.8,0.).RotateVector(FVector(0.,4000.,0.)),FRotator(0.,25.8,0.));
    UMaterialInterface* Asphalt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
    for(int32 SlotH=0;SlotH<14;++SlotH){
        UProceduralMeshComponent* PartH=NewObject<UProceduralMeshComponent>(this);
        PartH->SetupAttachment(GetRootComponent());
        PartH->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PartH->SetCanEverAffectNavigation(false);
        PartH->SetMobility(EComponentMobility::Movable);
        PartH->RegisterComponent();
        if(SlotH<6){
            if(!DrivHamar::Prop(PartH,SlotH,SurfaceH)){return false;}
            HamarActors.Add(PartH);
        }else if(SlotH==6){
            DrivHamar::Hedmark(PartH,SurfaceH,!bHamarLong);
            HamarActors.Add(PartH);
        }else{
            PartH->SetMaterial(1,Asphalt?Asphalt:SurfaceH);
            HamarTiles.Add(PartH);
            HamarSlots.Add(-1);
        }
    }
    for(int32 RowH=-2;RowH<=2;++RowH){
        for(int32 SideH=-1;SideH<=1;SideH+=2){
            UPointLightComponent* LightH=NewObject<UPointLightComponent>(this);
            LightH->SetupAttachment(GetRootComponent());
            LightH->SetMobility(EComponentMobility::Movable);
            const FVector Stand(RowH*3850.,SideH*2380.,14350.);
            LightH->SetRelativeLocation(bHamarLong?Stand-FVector(0.,4000.,0.):FRotator(0.,25.8,0.).RotateVector(Stand));
            LightH->SetCastShadows(false);
            LightH->SetIntensity(16500.f);
            LightH->SetSourceRadius(90.f);
            LightH->SetSourceLength(540.f);
            LightH->SetAttenuationRadius(3420.f);
            LightH->SetLightColor(FLinearColor(.86f,.92f,1.f));
            LightH->RegisterComponent();
        }
    }
    const double Gate=bHamarLong?61944.:DrivGasbu::Gate;
    for(int32 Gap:{8000,7000,6000,5000,4000,3000,2000,1000,500,250}){
        if(!bHamarLong && Gap>Gate-DrivGasbu::Foot)continue;
        const double Station=Gate-Gap;
        DrivHamar::ClimbBoard(GetRootComponent(),SurfaceH,At(Station),At(Station+1.)-At(Station-1.),Gap);
    }
    HamarNext=FMath::FRandRange(55.f,165.f);
    return true;
}

void ADrivPawn::UpdateHamar()
{
    if(!bHamar || HamarTiles.Num()!=7 || HamarActors.Num()!=7 || HamarOffsets.IsEmpty())return;
    // The skyline is referenced to the cardinal directions, never the camera yaw.
    FVector Datum=At(Metres);
    Datum.Z=FMath::Max(0.,Datum.Z-12800.)*.65;
    HamarActors[6]->SetWorldLocation(Datum);
    const int32 CountH=HamarOffsets.Num();
    const int32 CenterH=FMath::Clamp(int32(Metres/128.),0,CountH-1);
    if(SceneryStream)SceneryStream->Tick(*this,CenterH);
    bool Refreshed=false;
    for(int32 StepH=-2;StepH<=4;++StepH){
        const int32 TileH=(CenterH+StepH+CountH)%CountH;
        const int32 SlotH=(CenterH+StepH+7)%7;
        const auto* Detail=SceneryStream?SceneryStream->Get(TileH):nullptr;
        const int32 KeyH=TileH+(Detail?CountH:0);
        if(HamarSlots[SlotH]==KeyH)continue;
        // Limit cosmetic refreshes to one visible tile per frame. A newly
        // visible road always takes priority and never waits for details.
        if(Detail && HamarSlots[SlotH]==TileH){
            if(Refreshed)continue;
            Refreshed=true;
        }
        DrivHamar::Tile(HamarTiles[SlotH].Get(),Land->GetMaterial(0),HamarRoad,HamarFlora,
                        HamarModels,HamarOffsets[TileH],Detail);
        if(SceneryStream)SceneryStream->Used(TileH,int32(Metres));
        HamarSlots[SlotH]=KeyH;
    }
    const bool NearH=Metres<550. || Metres>RouteLength()-550.;
    if(Land->IsVisible()!=NearH)Land->SetVisibility(NearH);
    const bool OutsideH=bHamarLong?(Metres>225. && Metres<RouteLength()-225.):
        (Metres>610. && Metres<RouteLength()-470. && FMath::Abs(Metres-DrivGasbu::Turn)>150.);
    if(OutsideH && Seconds>HamarNext && !GroupRide.Active()){
        HamarMeet=Seconds;HamarNext=Seconds+FMath::FRandRange(195.f,525.f);
    }
    bHamarFriend=OutsideH && !GroupRide.Active() && Seconds>=HamarMeet && Seconds-HamarMeet<20.;
    for(int32 H=0;H<6;++H){
        UProceduralMeshComponent* Part=HamarActors[H].Get();
        if(H<2){
            if(Part->IsVisible()!=NearH)Part->SetVisibility(NearH);
            if(!NearH)continue;
            const double RadiusH=31.-4.*H,HalfH=112.+UE_DOUBLE_PI*RadiusH;
            const double TravelH=FMath::Fmod(53.+5.*H+Seconds*(13.4-.3*H),HalfH*2.);
            const double SideH=TravelH<HalfH?1.:-1.;
            const double D=FMath::Fmod(TravelH,HalfH);
            const double AngleH=FMath::Max(0.,D-112.)/RadiusH;
            const double HX=SideH*(-56.+FMath::Min(112.,D)+RadiusH*FMath::Sin(AngleH));
            const double HY=-40.+SideH*RadiusH*FMath::Cos(AngleH);
            const FVector TrackPoint(HX,HY,128.05);
            const FRotator Align(0.,bHamarLong?0.:25.8,0.);
            Part->SetWorldLocationAndRotation(Align.RotateVector(TrackPoint+FVector(0.,bHamarLong?0.:40.,0.))*100.,FRotator(0.,Align.Yaw+(SideH<0.?180.:0.)-FMath::RadiansToDegrees(AngleH),5.*FMath::Sin(Seconds*6.+H)));
        }else{
            const bool OncomingH=H==3;
            const double PassH=Seconds*8./500.;
            // Three oncoming cars per 62.5 s overtaking cycle. The cars meet
            // more than 50 m from the rider so the passing lane stays clear.
            const double GapH=OncomingH ? 508.-FMath::Fmod(Seconds*25.2,525.) : FMath::Fmod(Seconds*8.,500.)-85.;
            const double AlongH=Metres+GapH;
            bool ShowH=OutsideH && AlongH>166. && AlongH<RouteLength()-166. && GapH>-48. && GapH<284.;
            if(!bHamarLong && (AlongH<580. || AlongH>RouteLength()-455. ||
                FMath::Abs(AlongH-DrivGasbu::Turn)<135. || FMath::Abs(AlongH-DrivGasbu::Decision)<65. ||
                FMath::Abs(AlongH-DrivGasbu::Repeat)<65.))ShowH=false;
            if(H==4) ShowH=ShowH && int32(PassH)%4==1 && GapH>-3. && GapH<12.;
            if(H==5) ShowH=ShowH && int32(PassH)%3==2 && GapH>0. && GapH<13.;
            if(Part->IsVisible()!=ShowH) Part->SetVisibility(ShowH);
            if(!ShowH)continue;
            const FVector DirH=(At(AlongH+1.)-At(AlongH-1.)).GetSafeNormal();
            const FVector RightH=FVector::CrossProduct(FVector::UpVector,DirH).GetSafeNormal();
            const double SideCm=OncomingH?-170.:FMath::SmoothStep(17.,48.,FMath::Abs(GapH))*296.-134.;
            FVector LocH=At(AlongH)+RightH*SideCm-FVector::UpVector*(2.8*FMath::Square(SideCm/335.));
            if(H==4)LocH+=RightH*89.+FVector::UpVector*96.;
            if(H==5)LocH+=RightH*(12.*FMath::Sin(Seconds*27.))+FVector::UpVector*(7.*FMath::Sin(Seconds*24.));
            Part->SetWorldLocationAndRotation(LocH,(OncomingH?-DirH:DirH).Rotation());
        }
    }
}
