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
        Light(V(98,-200,220),FLinearColor(.73f,.86f,1.f),69000.f,520.f,65.f);
        Light(V(-120,109,198),FLinearColor(1.f,.56f,.29f),29900.f,310.f,32.f);
        Light(V(90,132,183),FLinearColor(1.f,.63f,.39f),6600.f,176.f,18.f);
        auto& PP=Cam->PostProcessSettings;
        PP.bOverride_AutoExposureSpeedUp=PP.bOverride_AutoExposureSpeedDown=true;
        PP.AutoExposureSpeedUp=6.f;PP.AutoExposureSpeedDown=5.f;
        PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.34f;
        PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=.08f;
        PP.bOverride_DepthOfFieldFstop=true;PP.DepthOfFieldFstop=5.6f;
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
        V Hip,Left,Right,Eye,Aim;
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
            else{Eye=V(-68.+38.*slide,-115.+20.*slide,103.+5.*slide);Aim=V(-21.,-1.,93.);Fov=35.;}
        }else if(Scene==1){
            Hip=V(43.,70.,85.+Ratchet);Bend=-.12+.041*Ratchet;
            Left=V(48,16.,85.);
            Right=Torque(V(45.,-1.,85.8),Ratchet+.22,14.);
            Nod=-.77+.07*Ratchet;
            if(!Insert){Eye=V(165.-41.*slide,-121.,129.+18.*slide);Aim=V(44.,5.,112.);Fov=43.;}
            else{Eye=V(85.+17.*slide,-80.,113.-14.*slide);Aim=V(49.,1.,87.);Fov=34.;}
        }else if(Scene==2){
            Hip=V(78.,88.,58.+.8*Ratchet);Bend=-.38+.032*Ratchet;
            Left=V(61.,3.,66.);Right=Torque(V(51.4,4.,34.),.45+Ratchet,13.);
            Nod=-.93+.065*Ratchet;
            if(!Insert){Eye=V(211.-36.*slide,-139.,58.+19.*slide);Aim=V(58,8,58);Fov=47.;}
            else{Eye=V(123.-27.*slide,38.,39.-9.*slide);Aim=V(55,5,37);Fov=35.;}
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
            if(Scene==4 && !Insert){Eye=V(-104.+66.*slide,-223.,103.+9.*slide);Aim=V(80.,5,89);Fov=43.;}
            if(Scene==4 && Insert){Eye=V(196.-22.*slide,-134.,142.+5.*slide);Aim=V(109,7,103.+6.*Stroke);Fov=49.;}
            if(Scene==5 && !Insert){Eye=V(96.+18.*slide,-64.+13.*slide,40.+10.*slide);Aim=V(109.,-1.,46.);Fov=31.;}
            if(Scene==5 && Insert){Eye=V(-84.+78.*slide,-338.-64.*slide,66.+48.*slide);Aim=V(23.,9.,76.);Fov=48.;}
        }
        if(Pumping)Tools.pump(V(109.,6.,.5),Height,.39+.34*FMath::Clamp((t-16.)/6.,0.,1.)+.022*(1.-Stroke));
        const bool NewScene=Cut/2!=LastCut/2 || LastCut<0;
        Tools.Draw(Stage.Get(),1,NewScene);
        WorkshopRig::Pose(Model,Hip,Bend,Left,Right,Nod,Pumping,P,N,Indices);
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
