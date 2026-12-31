// Dimensions are centimetres. The bicycle and workstand stay in a common
// local space, even when the shot changes from a wide shot to a macro.
namespace Bench {
struct FWorkshop {
    TWeakObjectPtr<APawn> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Stage,Figure;
    FDrivRiders Model; TArray<TWeakObjectPtr<UPointLightComponent>> Lamps;
    TArray<V> P[2],N[2];
    TArray<int32> Indices[2];
    const V Origin=V(0.,0.,132000.);
    int32 LastCut=-1;
    bool Built=false;
    FPostProcessSettings Before;
    void Release(UCameraComponent* Cam){
        if(Owner.IsValid() && Built){
            Cam->PostProcessSettings=Before;
            for(auto Lamp:Lamps)if(Lamp.IsValid())Lamp->DestroyComponent(); if(Stage.IsValid())Stage->DestroyComponent();
            if(Figure.IsValid())Figure->DestroyComponent();
            if(auto* PC=Cast<APlayerController>(Owner->GetController()))
                if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
    }
    bool Build(APawn* Pawn,UCameraComponent* Cam,const TArray<uint8>& Motion){
        Owner=Pawn;
        Before=Cam->PostProcessSettings;
        // Show the bike that the rider actually owns and selected.
        FilmKit=KitString;
        {
            TGuardValue<bool> Scope(Dressing,true);
            if(!Model.Build(Motion.GetData(),Motion.Num(),false) || Model.Clip.Verts!=23563)return false;
        }
        Model.Sample(0.,0.,0.f,0.f);
        for(int j=0;j<2;++j){
            P[j]=Model.Positions[j];N[j]=Model.Normals[j];Indices[j]=Model.Indices[j];
        }
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
        if(!Base)return false;
        auto* Suit=Base;
        if(Model.Style.Persona==1){
            if(auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivAllan.M_DrivAllan"),nullptr,LOAD_NoWarn))Suit=Skin;
        }
        auto Make=[&](UMaterialInterface* Surface){
            auto* Part=NewObject<UProceduralMeshComponent>(Pawn);
            Part->SetupAttachment(Pawn->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetRelativeLocation(Origin);
            Part->SetCastShadow(true);
            Part->RegisterComponent();
            Part->SetMaterial(0,Surface);Part->SetMaterial(1,Surface);
            return Part;
        };
        Stage=Make(Base);Figure=Make(Suit);
        FShape Room;
        Room.garage();
        // Timber battens, garage door, work light and tracks visible in the reverse angles.
        Room.box({0,-481,165},{1130,10,330},0x242e38);
        for(int j=-6;j<=6;++j){
            Room.box({j*64.,-473,132},{61.,6.,258},j%2?0x303a45:0x28313d);
            for(int k=0;k<4;++k)Room.box({j*64.,-469.,58.+k*47.},{60.,3.,1.1},0x152230);
            Room.box({j*64.,-469.,218},{46.,3.,24.},0xc1d4dc);
        }
        Room.box({-411,0,160},{9,960,320},0x263748);
        for(int i=-8;i<6;i++)Room.box({-405,i*51.,162},{5.,3.,324.},0x142331);
        for(int i=-3;i<4;++i)Room.box({-399,i*51.,155},{3.,42.,168.},0xb5d7e7);
        Room.Draw(Stage.Get(),0,true);
        auto Light=[&](V Offset,FLinearColor Tone,float Cd,float Radius,float Size){
            auto* L=NewObject<UPointLightComponent>(Pawn);
            L->SetupAttachment(Stage.Get());
            L->SetRelativeLocation(Offset);
            L->SetMobility(EComponentMobility::Movable);
            L->SetIntensityUnits(ELightUnits::Candelas);
            L->SetIntensity(Cd);
            L->SetLightColor(Tone,true);
            L->SetCastShadows(false);
            L->SetSourceRadius(Size);
            L->SetAttenuationRadius(Radius);
            L->SetVolumetricScatteringIntensity(0.f);
            L->RegisterComponent();Lamps.Add(L);
        };
        Light(V(98,-200,220),FLinearColor(.70f,.84f,1.f),57600.f,520.f,65.f);
        Light(V(-120,109,198),FLinearColor(1.f,.56f,.29f),30900.f,310.f,32.f);
        Light(V(90,132,183),FLinearColor(1.f,.63f,.39f),7600.f,176.f,18.f);
        // Opposing warm rim and cool bench bounce keep dark rubber readable.
        Light(V(199,101,106),FLinearColor(1.f,.62f,.33f),4200.f,197.f,22.f);
        Light(V(105,-39,92),FLinearColor(.55f,.8f,1.f),1030.f,120.f,24.f);
        auto& PP=Cam->PostProcessSettings;
        PP.bOverride_AutoExposureSpeedUp=PP.bOverride_AutoExposureSpeedDown=true;
        PP.AutoExposureSpeedUp=6.f;PP.AutoExposureSpeedDown=5.f;
        PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.34f;
        PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=.08f;
        PP.bOverride_DepthOfFieldFstop=true;PP.DepthOfFieldFstop=3.8f;
        PP.bOverride_DepthOfFieldFocalDistance=true;
        Built=true;
        return true;
    }
    void Tick(UCameraComponent* Cam,double Seconds){
        const double t=FMath::Clamp(Seconds,0.,23.999);
        const int32 Scene=int32(t/4.);
        const double u=t/4.-Scene;
        const auto Ease=[](double x){x=FMath::Clamp(x,0.,1.);return x*x*(3.-2.*x);};
        const double w=Ease(u);
        const bool Insert=u>.53;
        int32 Cut=2*Scene+(Insert?1:0);
        const double slide=Insert?Ease((u-.53)/.47):Ease(u/.53);
        FShape Tools;
        V Hip,Left,Right,Eye,Aim,FitAnkle(0.,0.,0.);
        double Wrist=0.;
        double Bend=0.,Nod=-.76,Fov=48.;
        bool Pumping=Scene>=4;
        double Stroke=.5-.5*cos((t-16.)*pi*1.75);
        Stroke*=1.-Ease((t-21.55)/.65);
        const double Height=59.+43.*Stroke;
        auto Torque=[&](V Bolt,double Angle,double Length){
            const double Side=(Scene==2)?1.:-1.;
            V Head=Bolt+Y*(5.*Side);
            V Axis=V(cos(Angle),0,sin(Angle));
            Tools.rod(Bolt-Y*(1.5*Side),Head,1.03,steel,12);
            Tools.rod(Head+Y*1.35,Head-Y*1.25,2.34,steel,24);
            Tools.rod(Head-Y*1.2,Head-Y*1.72,1.25,black,16);
            Tools.rod(Head-Y*1.71,Head-Y*2.,.77,steel,6);
            Tools.rod(Head,Head+Axis*(Length+4.),.91,steel,16);
            Tools.rod(Head+Axis*(Length-6.),Head+Axis*(Length+5.),1.5,orange,18);
            for(double x:{Length-5.,Length+3.})Tools.rod(Head+Axis*x,Head+Axis*(x+1.),1.6,black,16);
            return Head+Axis*Length;
        };
        const double Ratchet=.48*sin(6.8*t-.35)*(.93-.32*w);
        if(Scene==0){
            Hip=V(-28,72,87.2+1.6*Ratchet);Bend=-.065+Ratchet*.065;
            Left=V(-36,0,101.4);Right=Torque(V(-27,0,85.5),Ratchet+.12,16.);
            Nod=-.76+.12*Ratchet;
            if(!Insert){Eye=V(-128.+53.*slide,-286.+92.*slide,112.-13.*slide);Aim=V(-9.-12.*slide,5.,81.+17.*slide);Fov=49.-5.*slide;}
            else{Eye=V(-58.+27.*slide,-93.+11.*slide,103.-7.*slide);Aim=V(-23.,-1.,91.6);Fov=31.5;}
        }else if(Scene==1){
            Hip=V(43.,70.,85.+Ratchet);Bend=-.12+.041*Ratchet;
            Left=V(48,16.,85.);
            Right=Torque(V(45.,-1.,85.8),Ratchet+.22,14.);
            Nod=-.77+.07*Ratchet;
            if(!Insert){Eye=V(165.-41.*slide,-121.,129.+18.*slide);Aim=V(44.,5.,112.);Fov=43.;}
            else{Eye=V(85.+17.*slide,-80.,113.-14.*slide);Aim=V(49.,1.,87.);Fov=34.;}
        }else if(Scene==2){
            // Seated, over a footrest. The heel slides in, the rider releases
            // the collar, grips the dial and ratchets it twice.
            const double sec=t-8.;
            const V foot(143.,23.,17.1);
            const double lift=1.-Ease((sec-.24)/1.23);
            FitAnkle=foot+V(0.,2.56*lift,7.87+10.23*lift);
            const double reach=Ease((sec-1.39)/.89);
            const double release=Ease((sec-3.50)/.45);
            const double first=Ease((sec-2.28)/.32),second=Ease((sec-2.94)/.32);
            const double twist=first+second-Ease((sec-2.6)/.3)-Ease((sec-3.26)/.38);
            const double liftHand=sin(pi*reach);
            Hip=V(129.,66.,57.6);Bend=-.32-.045*reach+.045*release;
            Left=foot+V(-4.93,-4.1,12.88+lift*.92+release*7.6);
            Right=foot+V(1.68+reach*4.42,9.66-14.17*reach-.58*twist,
                         14.1+lift*.79-reach*1.78+7.8*liftHand+9.8*release);
            Wrist=.23*reach-.60*twist;
            Nod=-1.14+.054*release;
            Tools.shoe(foot,FitAnkle,.61+(first+second)*1.14,1.-.5*(first+second));
            if(!Insert){
                Eye=foot+V(78.-10.*slide,-38.+17.*slide,28.-7.*slide);
                Aim=foot+V(0.,-6.6,11.2-3.1*slide);Fov=36.;
            }else{
                Eye=foot+V(45.+9.*slide,-46.+9.*slide,35.+5.*slide);
                Aim=foot+V(2.8,-8.4,9.4);Fov=29.5;
            }
        }else if(Scene==3){
            const double StrokeX=sin(t*6.4);
            Hip=V(-51.+1.4*StrokeX,87.,56.);Bend=-.40+.04*StrokeX;Nod=-.91+.06*StrokeX;
            Left=V(-55.,6.,43.);
            V Brush(-31.+9.5*StrokeX,6.2,39.9);
            Right=Brush+V(9.,8.,7.);
            Tools.box(Brush,{9,2.8,2.2},orange);
            for(int j=0;j<10;j++)Tools.box(Brush+V(-3.6+.8*j,0.,-1.9),{.48,2.,2.6},0xc0ccce);
            Tools.rod(Brush+X*2.,Brush+V(13.,11.,10.),1.21,orange,14);
            Tools.rod(Brush+V(6.,5.,4.),Brush+V(14.,12.,11.),1.34,black,14);
            if(!Insert){Eye=V(-183.+40.*slide,-92.,63.+16.*slide);Aim=V(-36.,7.,60.);Fov=44.;}
            else{Eye=V(-63.+28.*slide,29.,12.);Aim=Brush-Z*2.;Fov=47.;}
        }else{
            Hip=V(109.+.58*sin(t*3.5),49.-11.*Stroke,75.+12.*Stroke);
            Bend=-.081+.51*Stroke;
            Left=V(97,6,Height+.5);Right=V(121,6,Height+.5);
            Nod=-.73+.15*Stroke+.48*Ease((t-22.)/1.94);
            if(Scene==4 && !Insert){Eye=V(-89.+54.*slide,-209.,87.+12.*slide);Aim=V(84.,5,68.+3.*Stroke);Fov=52.;}
            if(Scene==4 && Insert){Eye=V(196.-22.*slide,-134.,142.+5.*slide);Aim=V(109,7,103.+6.*Stroke);Fov=49.;}
            if(Scene==5 && !Insert){Eye=V(91.+13.*slide,-61.+11.*slide,41.+10.*slide);Aim=V(108.,-1.,46.);Fov=28.;}
            if(Scene==5 && Insert){Eye=V(-84.+78.*slide,-338.-64.*slide,66.+48.*slide);Aim=V(23.,9.,76.);Fov=48.;}
        }
        if(Pumping)Tools.pump(V(109.,6.,.5),Height,.39+.34*FMath::Clamp((t-16.)/6.,0.,1.)+.022*(1.-Stroke));
        const bool NewScene=Cut/2!=LastCut/2 || LastCut<0;
        Tools.Draw(Stage.Get(),1,NewScene);
        WorkshopRig::Pose(Model,Hip,Bend,Left,Right,Nod,Pumping,P,N,Indices,Scene==2?&FitAnkle:nullptr,Wrist);
        const TArray<FProcMeshTangent> Tangents;
        for(int j=0;j<2;++j){
            if(LastCut<0)Figure->CreateMeshSection(j,P[j],Indices[j],N[j],Model.UVs[j],Model.Kit[0][j],Tangents,false);
            else Figure->UpdateMeshSection(j,P[j],N[j],Model.UVs[j],Model.Kit[0][j],Tangents);
        }
        if(LastCut!=Cut){
            if(auto* PC=Cast<APlayerController>(Owner->GetController()))
                if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
            LastCut=Cut;
        }
        Cam->SetWorldLocationAndRotation(Origin+Eye,(Aim-Eye).Rotation());
        Cam->SetFieldOfView(float(Fov));
        Cam->PostProcessSettings.DepthOfFieldFocalDistance=float((Aim-Eye).Size());
    }
};
static TUniquePtr<FWorkshop> ActiveSet;
}
bool Workshop(APawn* Owner,UCameraComponent* Camera,const TArray<uint8>& Motion){
    using namespace Bench;
    if(ActiveSet && (ActiveSet->Owner.Get()!=Owner || FilmTime<0.)){
        if(ActiveSet->Owner.Get()==Owner)ActiveSet->Release(Camera);
        ActiveSet.Reset();
    }
    if(FilmTime<0.)return false;
    if(!ActiveSet){
        ActiveSet=MakeUnique<FWorkshop>();
        if(!ActiveSet->Build(Owner,Camera,Motion))return false;
    }
    if(!ActiveSet->Built)return false;
    ActiveSet->Tick(Camera,ClipTime);
    return true;
}
