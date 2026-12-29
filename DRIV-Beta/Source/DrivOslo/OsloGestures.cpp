#include "OsloGestures.h"
#include "DrivGameMode.h"
#include "DrivStreetShape.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"

// Post-sample actions for the full, indexed DRV2 mesh. Neither the baked
// crank poses nor the lower-resolution pack buffers are ever written here.
struct FOsloGestureState
{
    using V=FVector;
    enum class EHand { Bars, Drink, Visor };
    EHand Hand=EHand::Bars, Requested=EHand::Bars;
    bool Bound=false, Valid=false, Raised=false, ManualShades=false, Gold=false;
    double Clock=0., Last=-1., Heat=0., HillTime=0., NextSip=73., Check=-10., LastPower=0.;
    int32 Row[33][18]{}, Anchor[3]{};
    TArray<int32> Glove,Bottle,Shades;
    TArray<FColor> Original,Previous;
    TWeakObjectPtr<UProceduralMeshComponent> Mist,Dew;
    int32 Moisture=-1;
    TWeakObjectPtr<UMaterialInterface> Plain,OriginalMaterial;
    static double Smooth(double X) {X=FMath::Clamp(X,0.,1.); return X*X*(3.-2.*X);}
    static double Window(double T,double A,double B,double C,double D)
    {
        return Smooth((T-A)/(B-A))*Smooth((D-T)/(D-C));
    }
    void Bind(ADrivPawn& Pawn,UProceduralMeshComponent* Mesh,FDrivRiders& B)
    {
        Bound=true;
        FDrivCockpit Verify;
        const auto& Clip=B.Clip;
        if(Clip.Verts!=23563 || !Verify.Bind(Clip) || !Mesh) return;
        auto Id=[&](int32 K){return int32(Clip.Index(K));};
        for(int32 R=0;R<=32;++R)
            for(int32 J=0;J<18;++J)
                Row[R][J]=Id(112992+6*(18*FMath::Min(R,31)+J)+(R==32?2:0));
        auto Select=[&](int32 A,int32 End,TArray<int32>& Group)
        {
            for(int32 K=A;K<End;++K)Group.AddUnique(Id(K));
        };
        Select(116448,118650,Glove);
        Select(46524,47760,Bottle); // Existing bottle in its down-tube cage.
        if(B.Style.Persona==1){
            for(int32 I=B.Style.ShadeStart;I<B.Style.ShadeEnd;++I)Shades.Add(I);
        }else if(B.Style.Persona>=6 || (!B.Style.Persona && B.Style.Helmet<16)){
            Select(63846,65718,Shades);
        }
        Anchor[0]=Id(56502); Anchor[1]=Id(56502+66); Anchor[2]=Id(56502+102);
        Original=Previous=B.Kit[0][1];
        Plain=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
        Valid=true;
        if(!Plain.IsValid())return;
        // Small dispersed ice droplets, with no shadows and no collision.
        DrivStreetArt::Shape Puff;
        for(int32 J=1;J<=27;++J){
            const double T=J/27., Radius=.16+.11*std::sin(J*4.7);
            Puff.Oval({T*7.,T*3.4*std::cos(J*5.1),T*(3.*std::sin(J*5.1)-1.)},
                V(Radius*1.75,Radius,Radius),FColor(211,227,239),5);
        }
        auto Part=[&](){
            auto* M=NewObject<UProceduralMeshComponent>(&Pawn);
            Pawn.AddInstanceComponent(M);
            M->SetupAttachment(Mesh);
            M->SetCanEverAffectNavigation(false);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetCastShadow(false);
            M->SetMaterial(0,Plain.Get());
            M->SetVisibility(false);
            M->RegisterComponent();
            return M;
        };
        Mist=Part();
        Puff.Submit(Mist.Get());
        // Cheek highlights are bound to the face, not the bicycle. Skip
        // costumes with non-human geometry or an integrated shield.
        if(B.Style.Persona<=1 && !Shades.IsEmpty()){
            Dew=Part();
            for(int32 J=0;J<3;++J){
                DrivStreetArt::Shape Drops;
                for(double Sign:{-1.,1.}){
                    const double R=.119+.022*Sign;
                    const V Centre(3.15+.68*J,Sign*(7.17-.185*J),-3.01-.63*J+.16*Sign);
                    Drops.Oval(Centre,V(R,.167,R*(1.41+.63*J)),FColor(186,195,188),7);
                    Drops.Oval(Centre+V(.06,.106*Sign,.08),V(.076,.071,.091),FColor(250,253,252),5);
                }
                Dew.Get()->SetMaterial(J,Plain.Get());
                Drops.Submit(Dew.Get(),J);
            }
        }
    }

    // Solve the two original bone lengths, with an outward elbow guide.
    // The palm stays centred on the target as the forearm folds back up.
    void Reach(FDrivRiders& B,V Grip,V Direction,double Weight)
    {
        if(Weight<=.00001)return;
        auto& P=B.Positions[0];auto& N=B.Normals[0];
        auto Mid=[&](int32 R){V Sum=V::ZeroVector;for(int32 I:Row[R])Sum+=P[I];return Sum/18.;};
        const V A=Mid(4),E=Mid(21),W=Mid(32);
        V Palm=V::ZeroVector;
        for(int32 I:Glove)Palm+=P[I];
        Palm/=double(Glove.Num());
        const FQuat HandTurn=FQuat::Slerp(FQuat::Identity,
            FQuat::FindBetweenNormals((Palm-W).GetSafeNormal(),Direction.GetSafeNormal()),Weight);
        const V Target=FMath::Lerp(Palm,Grip,Weight)-HandTurn.RotateVector(Palm-W);
        const V Axis=(Target-A).GetSafeNormal();
        const double U=(E-A).Size(),D=(W-E).Size();
        // A tall rider, or one who stands mid-sip, must never lengthen
        // the forearm to reach a valve below the anatomical limit.
        const double L=FMath::Clamp((Target-A).Size(),FMath::Abs(U-D)+.01,U+D-.02*Weight);
        const V Wrist=A+Axis*L;
        const double Along=FMath::Min(U,(L*L+U*U-D*D)/(2.*L));
        const V Guide=E-A+V(0.,23.,-9.)*Weight;
        const V Pole=(Guide-Axis*V::DotProduct(Guide,Axis)).GetSafeNormal();
        const V Joint=A+Along*Axis+Pole*std::sqrt(FMath::Max(0.,U*U-Along*Along));
        const FQuat Upper=FQuat::FindBetweenNormals((E-A).GetSafeNormal(),(Joint-A).GetSafeNormal());
        const FQuat Lower=FQuat::FindBetweenNormals((W-E).GetSafeNormal(),(Wrist-Joint).GetSafeNormal());
        const V Extension=Wrist-Joint-Lower.RotateVector(W-E);
        for(int32 R=2;R<=32;++R){
            const double Bend=Smooth((R-18.)/6.), Sleeve=Smooth((R-2.)/5.),Cuff=Smooth((R-28.)/4.);
            const FQuat Rotation=FQuat::Slerp(FQuat::Slerp(Upper,Lower,Bend),HandTurn,Cuff);
            for(int32 I:Row[R]){
                const V V1=A+Upper.RotateVector(P[I]-A);
                const V V2=Joint+Lower.RotateVector(P[I]-E)+Extension*Smooth((R-21.)/11.);
                const V V3=Wrist+HandTurn.RotateVector(P[I]-W);
                P[I]=FMath::Lerp(P[I],FMath::Lerp(FMath::Lerp(V1,V2,Bend),V3,Cuff),Sleeve);
                N[I]=FMath::Lerp(N[I],Rotation.RotateVector(N[I]),Sleeve).GetSafeNormal();
            }
        }
        for(int32 I:Glove){
            P[I]=Wrist+HandTurn.RotateVector(P[I]-W);
            N[I]=HandTurn.RotateVector(N[I]);
        }
        B.Style.AdjustCuff(B.Positions,B.Normals);
    }

    void Clothing(FDrivRiders& B,bool Kom,UProceduralMeshComponent* Mesh,double Wind)
    {
        auto& Colors=B.Kit[0][1];
        if(Original.Num()!=Colors.Num() || Colors.Num()!=B.UVs[1].Num())return;
        if(!B.Style.Enabled && Gold!=Kom && Plain.IsValid()){
            if(Kom){ OriginalMaterial=Mesh->GetMaterial(1);Mesh->SetMaterial(1,Plain.Get()); }
            else if(OriginalMaterial.IsValid())Mesh->SetMaterial(1,OriginalMaterial.Get());
            Gold=Kom;
        }
        const double Flutter=.33*Smooth((Wind-2.)/12.);
        for(int32 I=0;I<Colors.Num();++I){
            // ChangeJacket may replace only part of this array this frame.
            // Capture those changes while retaining the unmodified dye.
            if(Previous[I]!=Colors[I])Original[I]=Colors[I];
            FColor C=Original[I];
            const auto UV=B.UVs[1][I];
            const double U=UV.X-(B.Style.Persona==1?2.:0.),H=1.-UV.Y;
            const double Back=FMath::Abs(U-.5);
            const double Cloth=B.Style.Persona==1?Smooth((128.-C.A)/32.):1.;
            if(Kom && Cloth>.01){
                const double X=U*8.+(int32(H*5.)%2)*.5;
                const double Y=H*5.,Dx=X-std::floor(X)-.5,Dy=Y-std::floor(Y)-.5;
                const bool Spot=Dx*Dx+Dy*Dy<.061 && H>.065 && H<.96;
                const FColor Dye=Spot || H<.052?FColor(220,23,47):FColor(254,248,237);
                C.R=uint8(C.R+(Dye.R-C.R)*Cloth);
                C.G=uint8(C.G+(Dye.G-C.G)*Cloth);
                C.B=uint8(C.B+(Dye.B-C.B)*Cloth);
            }
            const double Wet=Heat*Smooth((H-.18)/.42)*Smooth((.11+.12*H-Back)/.124);
            const double Shade=1.-Wet*(.09+.22*Cloth);
            C.R=uint8(C.R*Shade+.5); C.G=uint8(C.G*Shade+.5); C.B=uint8(C.B*Shade+.5);
            Colors[I]=Previous[I]=C;
            if(H>.05 && H<.48 && Back<.35 && Cloth>.01 && Flutter>0.){
                const double Envelope=Window(H,.05,.12,.24,.48)*Smooth((.35-Back)/.12);
                const double Wave=std::sin(57.*H+U*15.+Last*18.)+.38*std::sin(33.*H-U*21.+Last*27.);
                B.Positions[1][I]+=B.Normals[1][I]*(Envelope*Cloth*Wave*Flutter);
            }
        }
    }
    void Pose(FDrivRiders& B,FDrivBodyDrive& Body,bool Frost,double Speed,bool Cockpit=false)
    {
        auto& P=B.Positions[0];auto& N=B.Normals[0];
        const V Face=(P[Anchor[0]]+P[Anchor[1]])*.5;
        const V Forward=(P[Anchor[0]]-P[Anchor[1]]).GetSafeNormal();
        const V Up=V::CrossProduct(Forward,P[Anchor[2]]-Face).GetSafeNormal();
        const V Side=V::CrossProduct(Up,Forward);
        const V Mouth=Face+Forward*10.65-Up*7.05;
        const bool Sip=Hand==EHand::Drink;
        const double Move=Hand==EHand::Visor?Smooth((Clock-.56)/.68):0.;
        const double Lift=Raised?1.-Move:Move;
        const V Slide=Up*(Lift*8.7)+Forward*(Lift*(B.Style.Persona==1?-1.25:1.93)+2.3*std::sin(Lift*UE_PI));
        if(Lift>0.)for(int32 I:Shades)P[I]+=Slide;
        Body.ReachBottle=0.;
        if(Sip){
            // Slide the actual bidon out along its cage before lifting it.
            // Draw the pose afresh each frame, so it rests exactly in the
            // original cage when the rider has finished drinking.
            const double Held=Window(Clock,0.,.63,3.66,4.29);
            const double Out=Window(Clock,.61,.96,3.33,3.68);
            const double Raise=Window(Clock,.79,1.68,2.61,3.5);
            Body.ReachBottle=Window(Clock,.05,.53,.75,1.24)+Window(Clock,3.05,3.54,3.76,4.24);
            const V Along=V(49.2,0.,47.8).GetSafeNormal();
            const V Base=V(-10.5,0.,27.2)+Along*22.1+V::CrossProduct(Along,V::RightVector)*7.26;
            const V Axis=(-Forward-Side*.36+Up*(.05+.085*std::sin(6.*Clock))).GetSafeNormal();
            const FQuat Tilt=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Along,Axis),Raise);
            const V Bottom=FMath::Lerp(Base+Along*(Out*14.)+Side*(Out*11.),Mouth-Axis*20.5,Raise)
                +V(9.,10.,1.)*std::sin(UE_PI*Raise);
            for(int32 I:Bottle){
                P[I]=Bottom+Tilt.RotateVector(P[I]-Base);
                N[I]=Tilt.RotateVector(N[I]);
            }
            const V Grip=Bottom+Tilt.RotateVector(Along)*(17.4-6.5*Out)+Side*2.4;
            Reach(B,Grip,FMath::Lerp(V(-.15,-.38,-1.),V(.6,-.7,.76),Raise),Held);
        }else if(Hand==EHand::Visor){
            const double Held=Window(Clock,0.,.54,1.27,1.85);
            Reach(B,Face+Side*10.3+Forward*6.+Slide,V(-.27,-.66,.9),Held);
        }
        if(auto* M=Dew.Get()){
            const int32 Level=Cockpit?0:int32(Heat>.23)+int32(Heat>.53)+int32(Heat>.78);
            if(Level!=Moisture){
                Moisture=Level;
                M->SetVisibility(Level>0);
                for(int32 I=0;I<3;++I)M->SetMeshSectionVisible(I,Level>I);
            }
            if(Level>0)M->SetRelativeLocationAndRotation(Face,FRotationMatrix::MakeFromXZ(Forward,Up).ToQuat());
        }
        if(auto* M=Mist.Get()){
            const double T=std::fmod(Body.Phase/UE_TWO_PI+.74,1.);
            const bool Visible=Frost && T>.016 && T<.45 && !Sip;
            M->SetVisibility(Visible);
            if(Visible){
                const double W=Window(T,.016,.11,.22,.45);
                M->SetRelativeScale3D(V((.7+1.7*T)*W));
                M->SetRelativeLocation(Mouth+Forward*(2.+18.*T)-V(Speed*2.5*T*T,0.,8.*T));
            }
        }
    }
};

void FOsloGestures::Drink()
{
    if(!State)State=MakeShared<FOsloGestureState>();
    State->Requested=FOsloGestureState::EHand::Drink;
}

void FOsloGestures::Glasses()
{
    if(!State)State=MakeShared<FOsloGestureState>();
    State->Requested=FOsloGestureState::EHand::Visor;
    State->ManualShades=true;
}

void FOsloGestures::Apply(ADrivPawn& P,FDrivRiders& B)
{
    using EHand=FOsloGestureState::EHand;
    if(!State)State=MakeShared<FOsloGestureState>();
    auto& X=*State;
    if(!X.Bound)X.Bind(P,P.Rider.Get(),B);
    if(!X.Valid)return;
    const double Now=P.Seconds;
    if(Now<X.Last){
        X.Clock=X.Heat=X.HillTime=0.;
        X.NextSip=73.; X.Check=-10.;
        X.Hand=X.Requested=EHand::Bars;
        X.Raised=X.ManualShades=false;
    }
    const double Dt=X.Last<0.?0.:FMath::Clamp(Now-X.Last,0.,.25);
    X.Last=Now;
    X.Clock+=Dt;
    auto& Body=P.Effort.Body;
    const bool Calm=P.Speed>2. && P.Power<415. && P.Rise<.1 && FMath::Abs(Body.Bank)<.15;
    X.Heat=FMath::Clamp(X.Heat+Dt*FMath::Clamp((P.Power-122.)/23500.,-.003,.015),0.,1.);
    X.HillTime=P.Grade>4.?FMath::Max(0.,X.HillTime)+Dt:P.Grade<1.?FMath::Min(0.,X.HillTime)-Dt:0.;
    if(X.Hand==EHand::Bars && Dt>0.){
        const bool Kick=Now>4. && ((P.Power>=365. && X.LastPower<365.) ||
            (P.Power>=540. && X.LastPower<540.) || (P.Bunch.Event==1 && P.Metres>18196. && P.Metres<18203.));
        if(Now-X.Check>18. && Kick && P.Speed>2.)X.Check=Now;
        if(Calm && Now-X.Check>1.3 && X.Requested==EHand::Bars){
            if(!X.ManualShades && !X.Shades.IsEmpty() && (X.Raised?X.HillTime< -9.:X.HillTime>17.))
                X.Requested=EHand::Visor;
            else if(Now>X.NextSip && P.Grade<5.)X.Requested=EHand::Drink;
        }
        if(X.Requested==EHand::Visor && X.Shades.IsEmpty())X.Requested=EHand::Bars;
        if(X.Requested!=EHand::Bars && Now-X.Check>1.15){
            X.Hand=X.Requested; X.Requested=EHand::Bars; X.Clock=0.;
            if(X.Hand==EHand::Drink)X.NextSip=Now+181.;
        }
    }
    if(X.Hand==EHand::Drink && X.Clock>=4.29)X.Hand=EHand::Bars;
    if(X.Hand==EHand::Visor && X.Clock>=1.85){X.Hand=EHand::Bars; X.Raised=!X.Raised;}
    X.LastPower=P.Power;
    Body.Glance=X.Window(Now-X.Check,0.,.28,.52,1.06);
    X.Clothing(B,Kom,P.Rider.Get(),P.Speed+P.Atmos.Headwind);
    X.Pose(B,Body,P.Atmos.Season==2 && P.CameraMode!=1,P.Speed,P.CameraMode==1);
}
