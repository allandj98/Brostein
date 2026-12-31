#include "DrivStreet.h"

// Anchors are produced by the same builders as the geometry. A small
// movable light pool is shared across the climb, the return and linked
// courses. Daylight creates no extra components or lighting passes.
struct FDrivStreetGrid
{
    using Kind=DrivStreet::Type;
    struct Anchor {
        TWeakObjectPtr<USceneComponent> Part;
        FVector Lens,In;
        Kind Model;
    };
    struct Slot {
        TWeakObjectPtr<USpotLightComponent> Road;
        TWeakObjectPtr<UPointLightComponent> Glass;
        TWeakObjectPtr<UProceduralMeshComponent> Post;
        int32 Index=INDEX_NONE;
        float Level=-1.f;
        void Hide(){
            if(Index==INDEX_NONE)return;
            if(auto* L=Road.Get())L->SetVisibility(false);
            if(auto* L=Glass.Get())L->SetVisibility(false);
            if(auto* M=Post.Get())M->SetVisibility(false);
            Index=INDEX_NONE;Level=-1.f;
        }
    };
    TArray<Anchor> Site;
    TArray<Slot> Pool;
    bool On=false;

    // The neutral mast is only needed in the missing sections, never
    // where the world already contains poles or soffit fixtures.
    static UProceduralMeshComponent* MakePost(ADrivPawn& P){
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
        if(!Mat)return nullptr;
        auto* M=NewObject<UProceduralMeshComponent>(&P);
        M->SetMobility(EComponentMobility::Movable);
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(false);
        M->SetMaterial(0,Mat);
        TArray<FVector> V,N;
        TArray<FColor> C;
        TArray<int32> I;
        auto Face=[&](FVector A,FVector B,FVector D,FVector E,FColor Tint){
            const int32 K=V.Num();
            const FVector Normal=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
            V.Append({A,B,D,E}); I.Append({K,K+2,K+1,K,K+3,K+2});
            for(int32 J=0;J<4;++J){N.Add(Normal);C.Add(Tint);}
        };
        auto Tube=[&](FVector A,FVector B,double R0,double R1,FColor Tint){
            const FVector Axis=(B-A).GetSafeNormal();
            const FVector X=FVector::CrossProduct(Axis,FVector::RightVector).GetSafeNormal();
            const FVector Y=FVector::CrossProduct(Axis,X);
            auto Rim=[&](int J){const double T=J*UE_PI*.25;return X*std::cos(T)+Y*std::sin(T);};
            for(int J=0;J<8;++J){
                FVector Q=Rim(J),R=Rim(J+1);
                Face(A+Q*R0,A+R*R0,B+R*R1,B+Q*R1,Tint);
            }
        };
        const FColor Steel(113,123,127),Slate(69,79,88);
        Tube({-222.,0.,-814.},{-222.,0.,-700.},12.,10.,Slate);
        Tube({-222.,0.,-707.},{-222.,0.,-30.},9.4,5.2,Steel);
        Tube({-222.,0.,-34.},{-207.,0.,-12.},5.4,4.4,Steel);
        Tube({-210.,0.,-13.},{-144.,0.,6.},4.5,3.4,Steel);
        Tube({-145.,0.,6.},{-19.,0.,6.},3.4,3.,Steel);
        auto Hood=[&](double Z0,double Z1,double A,double B,double Top,FColor Tint){
            FVector Q[4]={{-A,-B,Z0},{A,-B,Z0},{A,B,Z0},{-A,B,Z0}};
            FVector R[4];
            for(int J=0;J<4;++J)R[J]=FVector(Q[J].X*Top,Q[J].Y*Top,Z1);
            for(int J=0;J<4;++J)Face(Q[J],Q[(J+1)%4],R[(J+1)%4],R[J],Tint);
            Face(Q[3],Q[2],Q[1],Q[0],Tint);Face(R[0],R[1],R[2],R[3],Tint);
        };
        Hood(3.,14.,47.,21.,.67,Slate);
        Hood(0.,3.1,40.,16.,1.,FColor(246,238,218));
        M->CreateMeshSection(0,V,I,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false);
        M->SetVisibility(false);
        M->RegisterComponent();
        return M;
    }
    static void Setup(UPointLightComponent* L){
        L->SetMobility(EComponentMobility::Movable);
        L->SetVisibility(false);
        L->SetCastShadows(false);
        L->SetAffectTranslucentLighting(false);
        L->SetAffectGlobalIllumination(false);
        L->SetIndirectLightingIntensity(0.f);
        L->SetVolumetricScatteringIntensity(0.f);
        L->SetUseInverseSquaredFalloff(true);
        L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetIntensity(0.f);
        L->RegisterComponent();
    }
    void Update(ADrivPawn& P,const FVector& Eye,double Darkness){
        // Threshold is deliberately later than the twilight preset. It is
        // independent of weather, tunnel shade, the clock and ride distance.
        const double Night=FMath::SmoothStep(.64,.94,Darkness);
        if(Night<=0.){
            if(On)for(auto& Cell:Pool)Cell.Hide();
            On=false;return;
        }
        On=true;
        struct Candidate {int32 Index;double Range;};
        TArray<Candidate,TInlineAllocator<64>> Near;
        constexpr int32 Limit=40;
        for(int32 I=0;I<Site.Num();++I){
            const auto& A=Site[I];
            auto* Part=A.Part.Get();
            if(!Part || !Part->IsVisible())continue;
            const double R=FVector::DistSquared(Eye,A.Lens);
            if(R<19000.*19000.)Near.Add({I,R});
        }
        Near.Sort([](const Candidate& A,const Candidate& B){return A.Range<B.Range;});
        if(Near.Num()>Limit)Near.SetNum(Limit);
        for(auto& Cell:Pool){
            if(Cell.Index!=INDEX_NONE && !Near.ContainsByPredicate([&](const Candidate& Hit){return Hit.Index==Cell.Index;}))Cell.Hide();
        }
        for(const auto& Hit:Near){
            const auto& A=Site[Hit.Index];
            Slot* Cell=Pool.FindByPredicate([&](const Slot& S){return S.Index==Hit.Index;});
            if(!Cell)Cell=Pool.FindByPredicate([](const Slot& S){return S.Index==INDEX_NONE;});
            if(!Cell)Cell=&Pool.AddDefaulted_GetRef();
            auto* L=Cell->Road.Get();
            auto* G=Cell->Glass.Get();
            if(!L){L=NewObject<USpotLightComponent>(&P);Setup(L);Cell->Road=L;}
            if(!G){G=NewObject<UPointLightComponent>(&P);Setup(G);Cell->Glass=G;}
            const bool Under=A.Model==Kind::Underpass;
            const bool Parking=A.Model==Kind::Parking;
            const bool Added=A.Model==Kind::Added;
            if(Cell->Index!=Hit.Index){
                Cell->Index=Hit.Index;
                const FVector Down(0.,0.,-1.);
                const FLinearColor White=Under?FLinearColor(1.f,.83f,.61f):FLinearColor(1.f,.676f,.365f);
                const FVector Axis=Down+A.In*(Under?.145:Parking?.46:.24);
                L->SetWorldLocationAndRotation(A.Lens+Down*10.,Axis.Rotation());
                L->SetInnerConeAngle(Under?31.f:43.f);
                L->SetOuterConeAngle(Under?77.f:78.f);
                L->SetAttenuationRadius(Under?1150.f:2770.f);
                L->SetLightColor(White);
                L->SetSourceRadius(Under?28.f:14.f);
                L->SetSpecularScale(.42f);
                G->SetLightColor(White);
                // The strip lights are long diffusers. Spread their reflected
                // light along the soffit instead of a hot disk at the centre.
                const FVector Along=FVector::CrossProduct(A.In,FVector::UpVector);
                G->SetWorldLocationAndRotation(A.Lens+Down*(Under?62.:30.),(Under?Along:A.In).Rotation());
                G->SetSourceLength(Under?117.f:37.f);
                G->SetSourceRadius(Under?19.f:10.f);
                G->SetSpecularScale(.08f);
                G->SetAttenuationRadius(Under?486.f:222.f);
                if(Added && !Cell->Post.IsValid())Cell->Post=MakePost(P);
                if(auto* M=Cell->Post.Get()){
                    if(Added)M->SetWorldLocationAndRotation(A.Lens,A.In.Rotation());
                    M->SetVisibility(Added);
                }
                L->SetVisibility(true);G->SetVisibility(true);Cell->Level=-1.f;
            }
            const float Level=float(Night*(1.-FMath::SmoothStep(12500.,19000.,std::sqrt(Hit.Range))));
            if(FMath::Abs(Cell->Level-Level)>.002f){
                Cell->Level=Level;
                L->SetIntensity(Level*(Under?37700.f:Parking?116000.f:223000.f));
                G->SetIntensity(Level*(Under?5700.f:4600.f));
            }
        }
    }
};
void DrivStreet::Add(USceneComponent* Part,const FVector& Lens,const FVector& Inward,Type Model){
    if(!Part)return;
    auto* P=Cast<ADrivPawn>(Part->GetOwner());
    if(!P || !P->Visuals)return;
    auto& Grid=P->Visuals->Streets;
    if(!Grid)Grid=MakeShared<FDrivStreetGrid>();
    Grid->Site.Add({Part,Lens,Inward.GetSafeNormal2D(),Model});
}
