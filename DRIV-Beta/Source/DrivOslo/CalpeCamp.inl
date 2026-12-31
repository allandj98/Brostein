#include "CalpeKit.h"
#include "CalpePass.h"

struct FCalpeCamp
{
    FCalpePass Pass;
    FCalpeKit Kit;
    int32 Prepared=0,Review=0;
    double ReviewLead=6.8;
    double LastFrame=-1.;
    TWeakObjectPtr<UProceduralMeshComponent> Cyclist[6];

    explicit FCalpeCamp(bool Preview):Pass(FMath::Rand())
    {
        if(Preview){
            FParse::Value(FCommandLine::Get(),TEXT("CalpeTeam="),Review);
            FParse::Value(FCommandLine::Get(),TEXT("CalpeLead="),ReviewLead);
            if(Review<1 || Review>FCalpePass::TeamCount)Review=0;
            if(!FMath::IsFinite(ReviewLead))ReviewLead=6.8;
            ReviewLead=FMath::Clamp(ReviewLead,-25.,125.);
        }
    }
    void Hide()
    {
        for(auto& Ref:Cyclist)if(auto* Part=Ref.Get())if(Part->IsVisible())Part->SetVisibility(false);
        LastFrame=-1.;
    }
};

bool ADrivPawn::SpainTeamOnRoad() const
{
    return CalpeCamp.IsValid() && CalpeCamp->Pass.Team!=0;
}

void ADrivPawn::PoseCalpeCamp()
{
    if(!bDataReady || !PackBuffers.Clip.Verts)return;
    if(!CalpeCamp)CalpeCamp=MakeShared<FCalpeCamp>(bShowcase);
    auto& C=*CalpeCamp;
    auto& Event=C.Pass;
    const bool Review=bShowcase && C.Review>0;
    if(Review){
        Event.Team=C.Review;
        Event.Leader=Metres+C.ReviewLead;
        Event.PreviousStation=Metres;
        Event.Age=Seconds;
        Event.Pace=10.9;
        Event.Travel=Seconds*Event.Pace;
        Event.Opposite=FParse::Param(FCommandLine::Get(),TEXT("CalpeOpposite"));
    }
    else{
        if(bShowcase || IsPhotoTour() || Session.bCheck || bReturning){
            Event.Reset(Seconds,Metres);
            C.Hide();
            return;
        }
        auto CanPass=[this](bool Opposite){
            FVector Car;
            if(Traffic.VergeCar(Car))return false;
            if(Session.Ghost.Active && Session.Ghost.Mode!=5 && FMath::Abs(Session.Ghost.AheadMetres)<130.)return false;
            for(const auto& Peer:GroupRide.Peers)
                if(Peer.Present() && FMath::Abs(Peer.Gap)<185.)return false;
            // A pass needs a clear local approach. An oncoming team keeps
            // its lane throughout and can approach around a bend.
            if(!Opposite)for(double D=Metres-9.;D<Metres+19.;D+=4.){
                if(FMath::Abs(Curvature(D))>.080)return false;
            }
            return true;
        };
        if(!Event.Update(Seconds,Metres,RouteLength(),Speed,Grade,CanPass)){
            if(C.LastFrame>=0.)C.Hide();
            return;
        }
        if(C.LastFrame==Seconds)return;
    }
    const bool NewKit=C.Prepared!=Event.Team;
    if(NewKit){
        C.Kit=FCalpeKit{};
        C.Prepared=0;
        if(!C.Kit.Build(PackBuffers,Event.Team)){
            C.Hide();
            return;
        }
        C.Prepared=Event.Team;
    }
    const TArray<FProcMeshTangent> Tangents;
    // The components are owned by this actor. The weak references cannot
    // retain a previous world or keep a component alive after the ride.
    UMaterialInterface* Paint=nullptr;
    for(int32 K=0;K<6;++K)
    {
        auto& Art=C.Kit.ForRider(K);
        UProceduralMeshComponent* Mesh=C.Cyclist[K].Get();
        const bool Create=!Mesh || NewKit;
        if(!Mesh){
            if(!Paint)Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
            Mesh=NewObject<UProceduralMeshComponent>(this);
            Mesh->SetupAttachment(GetRootComponent());
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(true);
            Mesh->RegisterComponent();
            for(int32 J=0;J<3;++J)Mesh->SetMaterial(J,Paint?Paint:Rider->GetMaterial(0));
            C.Cyclist[K]=Mesh;
        }
        const double S=Metres+Event.Ahead(K);
        const double Lane=Event.Lane(K);
        // The road mesh samples the same cross sections every two metres.
        // Apply its crown at each contact instead of sliding a level pack
        // across the player's line on a climb.
        auto Line=[this,Lane](double D){
            const FVector Centre=At(D);
            const FVector Axis=At(D+2.)-At(D-2.);
            const FVector Side=FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal();
            const int32 Row=15+4*FMath::Clamp(FMath::RoundToInt32(.5*D),0,Path.Num()-1);
            const double HalfWidth=SpainBytes.IsValidIndex(Row)?FMath::Clamp(.02*SpainBytes[Row],2.8,3.68):3.68;
            const double Drop=2.8*FMath::Square(Lane*3.68/(HalfWidth*3.35));
            return Centre+Side*(Lane*100.)-FVector::UpVector*Drop;
        };
        const double Half=Event.Sign()*.514/FMath::Clamp((Line(S+1.)-Line(S-1.)).Size()*.005,.72,1.34);
        const FVector Front=DrivPath::Smooth(Line,S+Half),Rear=DrivPath::Smooth(Line,S-Half);
        const FVector Direction=(Front-Rear).GetSafeNormal();
        const double Kappa=Event.Sign()*Curvature(S);
        const double Pitch=(Front.Z-Rear.Z)/1.028;
        const double Standing=FCalpePass::Ease((Pitch-5.6)/3.1)*
            FCalpePass::Ease((FMath::Sin(Event.Age*.337+K*1.718)-.32)/.56);
        constexpr double Cadence[]={91.2,89.6,93.3,87.7,90.3,92.5};
        const double Crank=Event.Age*((Cadence[K]+Event.CadenceBias)/60.)+.237*K+.017*FMath::Sin(Event.Age*1.3+K);
        FRotator Heading=Direction.Rotation();
        const double Bank=FMath::RadiansToDegrees(FMath::Atan(Event.Pace*Event.Pace*Kappa/9.80665));
        Heading.Roll=DrivBalance::RollDegrees(FMath::Clamp(Bank,-28.,28.),Crank,Standing,.89);
        Mesh->SetWorldLocationAndRotation((Front+Rear)*.5-FVector::UpVector*.095,Heading);
        if(!Mesh->IsVisible())Mesh->SetVisibility(true);
        // Reuse only the scratch pose buffers. The peers' colours, clocks,
        // real positions and mobile timing/drafting state stay untouched.
        PackBuffers.Sample(Crank,Event.Travel,float(DrivBalance::PoseBlend(Standing)),float(FMath::Clamp(Kappa*1.028,-.14,.14)));
        Art.Fit(PackBuffers);
        for(int32 J=0;J<3;++J){
            const auto& P=J==2?Art.DyeP:PackBuffers.Positions[J];
            const auto& N=J==2?Art.DyeN:PackBuffers.Normals[J];
            const auto& UV=J==2?Art.DyeUV:PackBuffers.UVs[J];
            const auto& Dye=J==2?Art.Print:J==1?Art.Jersey:Art.Body[K];
            if(Create)Mesh->CreateMeshSection(J,P,J==2?Art.DyeI:PackBuffers.Indices[J],N,UV,Dye,Tangents,false);
            else Mesh->UpdateMeshSection(J,P,N,UV,Dye,Tangents);
        }
    }
    C.LastFrame=Seconds;
}
