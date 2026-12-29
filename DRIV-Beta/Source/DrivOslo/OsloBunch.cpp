#include "OsloBunch.h"
#include "DrivGameMode.h"
#include "DrivStreetShape.h"
#include "DrivBalance.h"
#include "OsloBunchRules.h"
#include "Materials/MaterialInterface.h"
#if __has_include("DrivHub.h")
#include "DrivHub.h"
#endif

namespace OsloLocal
{
using namespace OsloBunchRules;
using Mesh=UProceduralMeshComponent;
static const TCHAR* Text(const TCHAR* No,const TCHAR* En)
{
#if __has_include("DrivHub.h")
    if(DrivHub::English())return En;
#endif
    return No;
}
static const TCHAR* Name(int Id)
{
    static const TCHAR* const No[]={TEXT("Mosjonisten"),TEXT("Birken-kongen"),TEXT("Junioren"),TEXT("Proffen"),
        TEXT("Temposyklisten"),TEXT("Elsykkeldama"),TEXT("Pensjonistgjengen"),TEXT("Hjulsugeren")};
    static const TCHAR* const En[]={TEXT("Sunday rider"),TEXT("Birken king"),TEXT("Junior"),TEXT("The pro"),
        TEXT("Time trialist"),TEXT("E-bike lady"),TEXT("Retired riders"),TEXT("Wheel sitter")};
    return Text(No[Id],En[Id]);
}

struct Rider
{
    TWeakObjectPtr<Mesh> Model;
    int Id=0, Kit=1, PassSide=0;
    bool Ready=false, OnHill=false, Reacted=false, Finished=false;
    double S=0., V=0., Watts=0., Lateral=0., Crank=0., Travel=0., NextFrame=-1.;
    double Attack=0., HillStart=0., Recovery=0., Following=0., Aero=0., FinishTime=0., StartCredit=0.;
    FDrivBodyDrive Body;
    FDrivCadence Pedals;
    FDrivEffort::FPosture Posture;
};

// Accessories use the DRV2 model's local centimetres. Independent shape
// sections keep the shared animated index buffer and all kit presets intact.
static void Equipment(Mesh* M,int Id)
{
    if(Id!=Electric && Id!=TimeTrial && Id!=Retired)return;
    using namespace DrivStreetArt;
    Shape G;
    const FColor Dark(38,48,56),Bright(183,206,216),Red(255,55,47);
    if(Id==TimeTrial){
        for(double K:{-1.,1.}){
            const V Clamp(47.6,7.9*K,85.1),Base(47.6,7.9*K,88.9),Pad(43.,9.6*K,90.1);
            const V Bend(65.,4.6*K,91.8),Tip(70.,4.*K,98.);
            G.Tube(Clamp,Base,1.6,1.3,Dark,7);G.Tube(Pad,Base,1.,1.,Dark,7);
            G.Oval(Pad,V(4.4,3.6,.89),Dark,8);
            G.Tube(Base,Bend,1.12,1.03,Dark,7);G.Tube(Bend,Tip,1.25,1.19,Dark,7);
            G.Tube(Tip,Tip+V(.7,0.,.81),1.21,1.04,Bright,7);
        }
    }else{
        if(Id==Electric){
            G.Tube(V(-5.,0.,31.),V(30.,0.,58.),5.,4.6,Dark,8);
            G.Tube(V(-4.,0.,35.),V(26.,0.,58.),2.5,2.3,FColor(82,158,151),7);
            G.Tube(V(-51.4,-4.5,34.),V(-51.4,4.5,34.),7.5,7.5,Dark);
        }
        for(double K:{-1.,1.}){
            G.Tube(V(-51.,5.*K,34.),V(-65.,7.*K,72.),.78,.72,Bright,5);
            G.Tube(V(-65.,7.*K,72.),V(-24.,3.*K,72.),.81,.79,Dark,6);
            G.Tube(V(-65.,7.*K,72.),V(-65.,0.,72.),.81,.81,Dark,6);
            G.Oval(V(-53.,10.*K,61.),V(13.,5.,13.),Id==Electric?FColor(35,104,92):FColor(155,75,42),9);
        }
        G.Oval(V(-66.,0.,72.),V(1.6,4.,2.),Red,8);
    }
    G.Submit(M,2);
}

// The compact 18-ring arm layout is checked by the existing cockpit binder.
// Bring elbows onto the pads and hands to the extensions only on fast flats.
static void Forearms(FDrivRiders& Pack,double Blend)
{
    if(Blend<.01 || Pack.Clip.Verts!=6164 || Pack.Clip.Indices!=31092)return;
    auto& Points=Pack.Positions[0];
    for(int Side=0;Side<2;++Side){
        const int First=26196+2532*Side;
        auto Index=[&](int Row,int J){return int(Pack.Clip.Index(First+6*(9*FMath::Min(Row,17)+J)+(Row==18?2:0)));};
        auto Centre=[&](int Row){
            FVector Sum=FVector::ZeroVector;
            for(int J=0;J<9;++J)Sum+=Points[Index(Row,J)];
            return Sum/9.;
        };
        const FVector Elbow=Centre(11),Wrist=Centre(18);
        const double Sign=Wrist.Y<0.?-1.:1.;
        const FVector ToPad=(FVector(42.,10.*Sign,93.)-Elbow)*Blend;
        const FVector ToGrip=(FVector(65.,4.6*Sign,95.)-Wrist)*Blend;
        for(int Row=3;Row<=18;++Row){
            const FVector Delta=Row<=11?ToPad*Fade((Row-2)/9.):FMath::Lerp(ToPad,ToGrip,(Row-11)/7.);
            for(int J=0;J<9;++J)Points[Index(Row,J)]+=Delta;
        }
        TArray<int32,TInlineAllocator<128>> Glove;
        for(int K=First+972;K<First+1272;++K)Glove.AddUnique(int(Pack.Clip.Index(K)));
        for(int K:Glove)Points[K]+=ToGrip;
    }
}

static void Draw(ADrivPawn& P,Rider& A,FDrivRiders& Pack,UMaterialInterface* Paint,
                 FVector Base,FVector Axis,double Turn,double Gap,double Clock,bool Verified)
{
    Mesh* M=A.Model.Get();
    if(!M){
        M=NewObject<Mesh>(&P);
        P.AddInstanceComponent(M);
        M->SetupAttachment(P.GetRootComponent());
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);
        M->SetGenerateOverlapEvents(false);
        M->SetCastShadow(true);
        for(int I=0;I<3;++I)M->SetMaterial(I,Paint);
        M->RegisterComponent();
        A.Model=M;
        A.Ready=false;
        Equipment(M,A.Id);
    }
    FRotator Direction=Axis.Rotation();
    const double Lean=FMath::RadiansToDegrees(std::atan(A.V*A.V*Turn/9.80665));
    Direction.Roll=DrivBalance::RollDegrees(Limit(Lean,-28.,28.),A.Crank,A.Posture.Rise,Limit(A.Watts/320.,0.,1.));
    M->SetWorldLocationAndRotation(Base,Direction);
    if(!M->IsVisible())M->SetVisibility(true);
    // Maintain continuous motion every frame while spacing out vertex uploads
    // for the middle and back of the group. Sample clocks remain independent.
    if(A.Ready && A.NextFrame>Clock)return;
    A.NextFrame=Clock+(Gap<13.?1./33.:Gap<35.?1./18.:Gap<67.?1./11.:1./6.)*(.93+.013*A.Kit);
    FDrivBodyDrive Pose=A.Body;
    Pose.Tuck=FMath::Max(Pose.Tuck,A.Aero);
    Pack.Sample(A.Crank,A.Travel,float(DrivBalance::PoseBlend(A.Posture.Rise)),float(Limit(Turn,-.14,.14)),&Pose,A.Kit);
    if(Verified && A.Id==TimeTrial)Forearms(Pack,A.Aero);
    for(int I=0;I<2;++I){
        if(!A.Ready)M->CreateMeshSection(I,Pack.Positions[I],Pack.Indices[I],Pack.Normals[I],Pack.UVs[I],Pack.Kit[A.Kit][I],{},false);
        else M->UpdateMeshSection(I,Pack.Positions[I],Pack.Normals[I],Pack.UVs[I],Pack.Kit[A.Kit][I],{});
    }
    A.Ready=true;
}
}

struct FOsloBunchState
{
    TArray<OsloLocal::Rider> Riders;
    double Time=0., Player=0., Front=0., Rotation=0., Speed=0., PullUntil=0., NextCall=45., LastLine=0.;
    double Length=0., PlayerSeconds=0., LastS=0., CoffeeUntil=0., LastInvite=-120.;
    int32 Lap=1, Stage=-1;
    bool Reverse=false, Verified=false, Coffee=false, RaceOver=false;
    void Hide()
    {
        for(auto& A:Riders)if(auto* M=A.Model.Get())M->SetVisibility(false);
    }
    void Say(FOsloBunch& B,const TCHAR* No,const TCHAR* En,double Hold=5.)
    {
        B.Notice=OsloLocal::Text(No,En);LastLine=Time+Hold;
    }
    void Clear()
    {
        for(auto& A:Riders)if(auto* M=A.Model.Get())M->DestroyComponent();
        Riders.Empty();
    }
};

void FOsloBunch::Toggle(ADrivPawn& P)
{
    if(!Eligible())return;
    Disabled=!Disabled;
    if(Disabled){MapDots.Reset();State->Hide();Draft=0.;Notice.Reset();Count=Position=0;Phase.Reset();}
    else Setup(P);
}

void FOsloBunch::Lead()
{
    using namespace OsloBunchRules;
    if(!Active() || State->Coffee || State->RaceOver)return;
    auto& X=*State;
    if(Event==Wednesday || Event==GrandPrix || (Event==Dawn && X.Stage==1)){
        X.Say(*this,TEXT("Fri fart. Kjør ditt eget tempo."),TEXT("Free pace. Ride your own effort."));return;
    }
    X.PullUntil=X.Time+25.;
    if(Event==Casual){
        for(auto& A:X.Riders)if(A.Id!=Retired && A.Id!=Electric && std::abs(A.S-X.Player)<24.)A.Following=X.PullUntil;
    }
    X.Say(*this,TEXT("Din føring! Hold jevnt i 25 sekunder."),TEXT("Your pull! Hold a steady pace for 25 seconds."));
}

void FOsloBunch::Setup(ADrivPawn& P)
{
    using namespace OsloBunchRules;
    MapDots.Reset();
    if(State)State->Clear();
    State.Reset();
    Count=Position=0;Draft=TargetKmh=0.;Notice.Reset();Phase.Reset();
    if((P.bShowcase && !Event) || P.bBatchPhotos || P.bSensorCheck || P.Session.bStreetDemo ||
       P.bEnebakk || P.GroupRide.Active() || P.bTrack || P.bKopparen || P.bLyse || P.RouteLength()<80. || P.PackBuffers.Clip.Verts==0)return;
    State=MakeShared<FOsloBunchState>();
    auto& X=*State;
    if(Disabled)return;
    X.Length=P.RouteLength();X.Reverse=P.bReturning;X.Lap=P.Lap;X.PlayerSeconds=P.Seconds;
    X.Player=X.LastS=P.bReturning?X.Length-P.Metres:P.Metres;
    X.Speed=P.Speed;
    FDrivCockpit Binder;
    X.Verified=Binder.Bind(P.PackBuffers.Clip);
    const bool Social=Event==Dawn || Event==Sunday;
    const bool Rare=Event==Casual && FMath::RandRange(1,100)==1;
    const int N=Event==Dawn?36:Event==Sunday?20:Event==GrandPrix?22:Event==Wednesday?8:Rare?10:9;
    TargetKmh=Social?(Pace?28.:25.):0.;
    X.Front=X.Player+3.58*(N*.5-1.)+3.9;
    X.Rotation=1.79;
    X.Riders.Reserve(N);
    for(int I=0;I<N;++I){
        auto& A=X.Riders.AddDefaulted_GetRef();
        A.Id=Event==Casual?(I==9?WheelSitter:FMath::Min(I,int(Retired))):Event==Wednesday?TimeTrial:I%5;
        A.Kit=Event==Casual?(A.Id==Retired?((I-6)*3+3):Types[A.Id].Kit):1+(I*7)%10;
        A.Crank=Wrap(.277*I,1.);
        A.V=P.Speed;
        if(Event==Casual){
            static constexpr double Gaps[]={10.,22.,35.,78.,61.,-14.,111.,111.3,111.6,-3.};
            A.S=X.Player+Gaps[I];
            A.Lateral=I>=6 && I<9?.85*(I-7):I%2==0?.74:-.74;
            if(I==9)A.Lateral=.04;
            A.V=A.S>=0.?FMath::Max(3.,P.Speed):0.;
        }else if(Event==Wednesday){
            A.StartCredit=I*12.;
            A.S=X.Player+8.25*A.StartCredit+4.;
            A.V=I?8.25:P.Speed;
            A.Lateral=.79;
        }else{
            const Slot Offset=Rotation(I,N,X.Rotation);
            A.S=X.Front+Offset.Ahead;
            A.Lateral=Offset.Across;
        }
    }
    Count=N;Position=N+1;
    if(Event==Dawn)X.Say(*this,TEXT("05.40 ved Dildonissen. Vi ruller sammen!"),TEXT("05:40 at Dildonissen. Roll out together!"),8.);
    if(Event==Wednesday)X.Say(*this,TEXT("Enkeltstart. 12 sekunder mellom rytterne, ingen dragsug."),TEXT("Individual starts. 12-second gaps and no drafting."),8.);
    if(Event==GrandPrix)X.Say(*this,TEXT("Først til Tryvannstårnet vinner!"),TEXT("First to Tryvann tower wins!"),7.);
    if(Event==Sunday)X.Say(*this,TEXT("Søndagstur. Vi venter på hverandre."),TEXT("Sunday ride. Nobody gets left behind."),7.);
    Tick(P,0.);
}

// Reactions use uninterrupted simulated seconds, including assisted preview
// rates. No rider can gain distance simply because the display runs faster.
void FOsloBunch::Tick(ADrivPawn& P,double Dt)
{
    using namespace OsloBunchRules;
    using OsloLocal::Text;
    MapDots.Reset();
    if(!Active())return;
    auto& X=*State;
    if(P.IsPhotoTour() || P.GroupRide.Active() || P.Traffic.Stopped()){
        Draft=0.;X.Hide();return;
    }
    const double Length=P.RouteLength();
    const bool Loop=P.IsOsloLoop() && !P.bFree;

    const double Here=P.bReturning?Length-P.Metres:P.Metres;
    const bool Racing=Event==GrandPrix || Event==Wednesday;
    const bool Social=Event==Dawn || Event==Sunday;
    const bool EndLap=Loop && P.Lap>X.Lap;
    const bool Summit=P.bReturning && !X.Reverse && (Event==GrandPrix || Event==Sunday);
    const bool TimedFinish=Event==Wednesday && EndLap;
    if(X.RaceOver)return;
    if(Summit || TimedFinish){
        if(Racing){
            // Riders in the time trial started before us. Only their
            // individual elapsed finish times determine the final order.
            const double Finish=TimedFinish?P.LastLapTime:P.Seconds;
            Position=1;
            for(const auto& A:X.Riders)if(A.Finished && A.FinishTime<Finish)++Position;
        }
        X.RaceOver=true;X.Hide();Draft=0.;
        Phase=Text(TEXT("I mål"),TEXT("Finished"));
        Notice=Racing?FString::Printf(TEXT("%s %d %s %d"),Text(TEXT("Målplassering"),TEXT("Finish position")),Position,Text(TEXT("av"),TEXT("of")),Count+1)
                      :Text(TEXT("Takk for turen. Kaffepause på toppen!"),TEXT("Good ride. Coffee at the summit!"));
        return;
    }
    if(EndLap && Event==Dawn){
        X.Coffee=true;X.CoffeeUntil=X.Time+45.;
        X.Say(*this,TEXT("Kaffe ved Dildonissen! Takk for turen."),TEXT("Coffee at Dildonissen! Good ride."),45.);
    }
    const double Elapsed=P.Seconds-X.PlayerSeconds;
    const double Step=Limit(Elapsed>0.?Elapsed:(!P.bPausedRide?Dt:0.),0.,4.);
    double Moved=Here-X.LastS;
    if(EndLap)Moved+=Length;
    if(X.Reverse!=P.bReturning || Length!=X.Length || Moved< -2. || Moved>FMath::Max(50.,42.*Step)){
        Setup(P);
        return;
    }
    X.PlayerSeconds=P.Seconds;X.LastS=Here;X.Lap=P.Lap;
    X.Player+=Moved;X.Time+=Step;
    if(X.Coffee && (X.Time>X.CoffeeUntil || Here>130.)){
        X.Hide();X.RaceOver=true;Count=Position=0;Draft=0.;Notice.Reset();Phase.Reset();return;
    }
    const bool Kong=(P.bFree && P.Roam.Kongsveien) || (P.bDawn && P.Metres<2060.) ||
                    (P.Tour.Special && P.Metres>1540. && P.Metres<3480.);
    const bool Release=Event==Dawn && Here>=18208. && Here<23108. && !X.Coffee;
    const bool Regroup=Event==Dawn && Here>=23108. && Here<24298. && !X.Coffee;
    const bool Pull=X.Time<X.PullUntil && !Release && !X.Coffee;
    const int Stage=X.Coffee?4:Release?1:Regroup?2:Pull?3:0;
    const double T=X.Time;
    if(Stage!=X.Stage){
        if(Release)X.Say(*this,TEXT("Frislipp! Først til Ingierstrand bad."),TEXT("Open pace! First to Ingierstrand beach."),7.);
        if(Regroup)X.Say(*this,TEXT("Samling ved Ingierstrand. Vent på feltet."),TEXT("Regroup at Ingierstrand. Wait for the bunch."),8.);
        if(X.Stage==3 && Stage==0)X.Say(*this,TEXT("Takk for føringen. Legg deg på hjul!"),TEXT("Nice pull. Take a wheel!"));
        X.Stage=Stage;
    }
    if(Social && Stage==0 && T>=X.NextCall){
        X.NextCall=T+100.;
        X.Say(*this,TEXT("Tar du neste føring? Trykk L."),TEXT("Take the next pull? Press L."),8.);
    }
    if(!X.Coffee && T>=X.LastLine)Notice.Reset();
    const int N=X.Riders.Num();
    // The leader has an independent target, adjusted for hills. The social
    // rides ease off if the bunch splits and roll back on after a regroup.
    if(Social){
        const double Nominal=Target(TargetKmh,P.Grade);
        const double NormalGap=Limit(14.+9.*std::sin(.019*T),4.,28.);
        const double Desired=Pull?-4.2:Regroup?6.:NormalGap;
        const double Error=X.Player+Desired-X.Front;
        const double Cruise=Regroup?FMath::Min(Nominal,5.25):Nominal;
        // The paceline has its own cruise pace inside a short gap.
        // A stretched group closes on the player even after a fast descent.
        const double Chase=Fade((std::abs(Error)-9.)/21.);
        const double Begin=Cruise+.060*Error;
        const double Catch=P.Speed+.19*Error;
        const double Aim=Pull?P.Speed+.23*Error:Begin+(Catch-Begin)*Chase;
        const double Together=Limit(Aim,FMath::Max(0.,P.Speed-2.5),P.Speed+2.5);
        const double Goal=X.Coffee?0.:Limit(Together,0.,20.);
        X.Speed+=Limit(Goal-X.Speed,-3.9*Step,2.3*Step);
        X.Front+=X.Speed*Step;
        if(!Release && !X.Coffee)X.Rotation+=Step*FMath::Min(.96,X.Speed*.122);
        Phase=X.Coffee?Text(TEXT("Kaffestopp"),TEXT("Coffee stop")):
            Release?Text(TEXT("Frislipp"),TEXT("Open pace")):
            Regroup?Text(TEXT("Samling"),TEXT("Regroup")):
            Pull?Text(TEXT("Din føring"),TEXT("Your pull")):Text(TEXT("Belgisk rulle"),TEXT("Rotating paceline"));
    }else if(Racing){
        Phase=Event==Wednesday?Text(TEXT("Enkeltstart"),TEXT("Time trial")):
            Length-Here<260.?Text(TEXT("Sluttspurt"),TEXT("Final sprint")):Text(TEXT("Bakkeritt"),TEXT("Hill race"));
    }else Phase.Reset();

    const double End=P.bReturning && P.Tour.Active?Length-P.Tour.Stop():Length;
    auto Station=[&](double S){
        const double Q=Loop?Wrap(S,Length):Limit(S,0.,End);
        return P.bReturning?Length-Q:Q;
    };
    auto Point=[&](double S){return P.LaneAt(Station(S));};
    // Render stations and all AI physics in the active lane: correct even
    // on the descent, on the loop seam and after a free-ride branch switch.

    double Remaining=Step;
    do{
        const double H=FMath::Min(.05,Remaining);
        const double Player=Step>0.?X.Player-Moved*(Remaining-H)/Step:X.Player;
        double RetiredSpeed=0.;
        for(int I=0;I<N;++I){
            auto& A=X.Riders[I];
            if(A.Finished)continue;
            const double Gap=A.S-Player;
            const bool Race=Racing||Release;
            const bool Normal=Event==Casual;
            const Type Spec=Types[A.Id];

            // Circulate casual encounters outside view. The waiting e-bike
            // enters from behind once there is enough road for the pass.
            if(Normal && A.Id!=WheelSitter && (Gap< -62. || Gap>214.)){
                if(A.Id==Retired){
                    const double StartGroup=Player+148.;
                    for(int J=6;J<9;++J){
                        X.Riders[J].S=StartGroup+(J-7)*.23;
                        X.Riders[J].Reacted=false;
                    }
                }else{
                    const bool Pass=A.Id==Electric || (A.Id==Pro && P.Power<320.) || A.Id==TimeTrial;
                    A.S=Player+(Pass?-35.-I:115.+8.*I);
                    A.V=Pass?FMath::Min(17.,P.Speed+1.5):FMath::Max(P.Speed*.8,4.);
                    A.OnHill=A.Reacted=false;A.Following=A.Attack=A.Recovery=0.;
                }
                continue;
            }
            if(A.S<0. && A.Id==Electric){
                if(Player<16.)continue;
                A.S=Player-13.;A.V=FMath::Min(14.,P.Speed+1.6);
            }
            if(Normal && A.Id==Electric && Kong && !A.OnHill && std::abs(Gap)>48. && Player>18.){
                A.S=Player-14.;A.V=P.Speed+1.;A.OnHill=true;
            }
            const double Grade=(Point(A.S+5.).Z-Point(A.S-5.).Z)*.1;
            const double Curve=P.Curvature(Station(A.S));
            const double LimitV=FMath::Min(23.,std::sqrt(3.65/FMath::Max(.001,std::abs(Curve))));
            const bool Uphill=Grade>2.35;
            double Power=Spec.Watts;
            double TargetSide=Race?(A.Lateral<0.?-.76:.76):(I%2?.76:-.76);
            double Shelter=Wind(-Gap,A.Lateral);
            if(Normal){
                if(!A.OnHill && Uphill){
                    A.HillStart=A.S;
                    if(A.Id==Junior)A.Attack=T+17.;
                    A.OnHill=true;
                }
                if(Grade<1.1 && !(Kong && A.Id==Electric))A.OnHill=false;
                if(A.Id==Tourist)Power=165.+25.*std::sin(.042*T);
                if(A.Id==Birken){
                    if(Gap<8. && Gap> -2. && T>A.Recovery){
                        A.Attack=T+16.;A.Recovery=T+55.;
                        if(T>X.LastLine)X.Say(*this,TEXT("Birken-kongen nekter å slippe deg forbi!"),TEXT("Birken king refuses to be passed!"));
                    }
                    if(T<A.Attack)Power=Limit(P.Power*1.19+52.,305.,565.);
                    else if(Uphill && T<A.Recovery)Power=155.;
                }
                if(A.Id==Junior){
                    Power=T<A.Attack?514.:Uphill?198.:217.;
                    if(A.OnHill && A.S-A.HillStart>195. && A.S-A.HillStart<355.){
                        Power=127.;
                        if(!A.Reacted && std::abs(Gap)<25. && T>X.LastLine){
                            A.Reacted=true;X.Say(*this,TEXT("Junioren sprakk. Det var litt tidlig å gå."),TEXT("Junior blew up. A bit early to attack!"));
                        }
                    }
                }
                if(A.Id==Electric){
                    Power=Kong?(Uphill?588.:322.):Uphill?412.:174.;
                    TargetSide=-.78;
                    if(Kong && Gap> -2. && Gap<3. && !A.Reacted){
                        A.Reacted=true;
                        X.Say(*this,TEXT("Elsykkeldama: Jeg har bare på øko!"),TEXT("E-bike lady: It's only in eco mode!"));
                    }
                }
                if(A.Id==Retired){
                    // The trio makes room before a faster cyclist catches it.
                    const double Open=Fade((Gap-6.)/14.);
                    TargetSide=(I-7)*.87*Open+(I==7?-.78:(I==6?-.78:.78))*(1.-Open);
                    if(I==7)Power-=36.*(1.-Open);
                }
                if(!A.Reacted && Gap<-.6 && Gap> -5. && (A.Id==Tourist || A.Id==TimeTrial || A.Id==Pro)){
                    A.Reacted=true;A.Following=T+21.+I*4.;
                    if(T>X.LastLine)X.Say(*this,TEXT("Du har fått selskap på hjulet."),TEXT("You've picked up a follower."));
                }
                if(A.Id==WheelSitter){
                    const bool SummitSprint=T>=1200. && (End-Station(A.S)<148. ||
                        (Grade>1.2 && Point(A.S+135.).Z<Point(A.S+48.).Z));
                    if(SummitSprint && !A.Attack){A.Attack=T+23.;X.Say(*this,TEXT("20 minutter på hjul og nå spurt?!"),TEXT("Twenty minutes on your wheel, now a sprint?!"));}
                    if(!A.Attack)A.Following=T+1.;
                    else Power=T<A.Attack?830.:169.;
                }
                if(A.Id==Pro && Gap>2. && Gap<9. && T-X.LastInvite>85. && T>X.LastLine){
                    X.LastInvite=T;
                    X.Say(*this,TEXT("Proffen: Tar du en føring? L"),TEXT("Pro: Take a pull? L"));
                }
            }else if(Race){
                if(Event==Wednesday)Power=(Pace?285.:170.)+I*16.;
                else if(Event==GrandPrix)Power=(Pace?255.:152.)+(I*37)%151+(End-A.S<202.?122.:0.);
                else Power=(Pace?244.:165.)+(I*23)%103+((I%7==0 && T<35.+X.LastLine)?67.:0.);
            }
            // Account for preceding wheels in the same file. A clear other
            // file permits an overtake without going through the rider.
            double Ahead=1.e6,WithSpeed=100.;
            bool Left=true,Right=true;
            for(int J=0;J<N;++J)if(J!=I){
                const auto& Other=X.Riders[J];
                const double D=Other.S-A.S;
                if(std::abs(D)<3.1){if(Other.Lateral<0.)Left=false;else Right=false;}
                if(D<=0. || D>14.)continue;
                Shelter=FMath::Max(Shelter,Wind(D,Other.Lateral-A.Lateral));
                if(std::abs(Other.Lateral-A.Lateral)<.59 && D<Ahead){Ahead=D;WithSpeed=Other.V;}
            }
            if(Ahead<5.6 && WithSpeed<A.V+.25 && A.Id!=Retired){
                if(Left)TargetSide=-.76;
                else if(Right)TargetSide=.76;
            }
            double Next=PowerStep(A.V,H,Power,Spec.Mass+8.,Spec.CdA,Grade,Event==Wednesday?0.:Shelter,LimitV);
            if(Social && !Release){
                const Slot Place=Rotation(I,N,X.Rotation);
                TargetSide=Place.Across;
                const double Along=X.Front+Place.Ahead;
                const double Delta=Along-A.S;
                const double Aim=X.Coffee?0.:Limit(X.Speed+Limit(.92*Delta,-6.,6.),0.,LimitV);
                Next=A.V+Limit(Aim-A.V,-4.6*H,3.25*H);
                Power=Limit(((Spec.Mass+8.)*9.807*(Grade*.01+.004)+.605*Spec.CdA*Next*Next*(1.-Shelter))*Next/.972,0.,545.);
            }else if(Release){
                // The first riders wait beyond the Ingierstrand sprint
                // line in two files rather than disappearing up the road.
                const Slot Queue=Rotation(I,N,X.Rotation);
                const double ToGo=23108.+3.58*(N*.5-1.)+4.+Queue.Ahead-A.S;
                const double Approach=std::sqrt(3.6*FMath::Max(0.,ToGo));
                Next=FMath::Min(Next,FMath::Max(Approach,A.V-3.4*H));
                if(ToGo<72.)TargetSide=Queue.Across;
            }else if(Normal && A.Following>T){
                const double Wheel=-3.0-(A.Id==WheelSitter?0.:A.Id*2.5);
                const double Aim=Limit(P.Speed+.75*(Wheel-Gap),0.,LimitV);
                Next=A.V+Limit(Aim-A.V,-4.7*H,3.*H);
                TargetSide=Gap< -2.3?.09:-.78;
            }
            if(A.Id==Retired && Normal){
                if(I==6)RetiredSpeed=Next;
                else if(Gap>20.)Next=RetiredSpeed;
            }
            // Keep a shoulder clear of the player, and brake behind another
            // bike while two independent racers are switching files.
            if(std::abs(Gap)<3.65){
                if(!A.PassSide)A.PassSide=A.Lateral<0.?-1:1;
                TargetSide=.73*A.PassSide;
            }else A.PassSide=0;
            if((Race||Normal) && Ahead<3.2)
                Next=FMath::Min(Next,FMath::Max(0.,WithSpeed+(Ahead-2.45)*1.16));
            A.Lateral+=Limit(TargetSide-A.Lateral,-H*.75,H*.75);
            if(A.PassSide){
                const double Clearance=.69*Fade((3.6-std::abs(Gap))/1.5);
                A.Lateral=A.PassSide*FMath::Max(Clearance,std::abs(A.Lateral));
            }
            A.V=Next;
            A.Watts=Power;
            const double Scale=Limit((Point(A.S+1.)-Point(A.S-1.)).Size()*.005,.70,1.55);
            const double Before=A.S;
            A.S+=H*Next/Scale;
            if(A.Id==WheelSitter && A.S<0.)A.S=0.;
            if((!Loop || Event==Wednesday) && A.S>=End){
                const double Fraction=Limit((End-Before)/FMath::Max(.0001,A.S-Before),0.,1.);
                A.FinishTime=T-Remaining+H*Fraction+A.StartCredit;
                A.Finished=true;
            }
            A.Travel+=Next*H;
            const double Cadence=Next>15.8 || X.Coffee?0.:FDrivCadence::DemoCadence(Next,Power,Grade);
            A.Crank=A.Pedals.AdvanceBy(H,Cadence,Next,A.Crank);
            A.Posture.Step(H,Next>1. && (Power>412. || (Grade>7. && Power>210.)),.32,1.23,1.62);
            A.Body.Step(H,Next,Cadence,Power,Curve,P.Curvature(Station(A.S+8.)));
            A.Aero+=Limit((A.Id==TimeTrial && Grade<2.5 && Next>5.?1.:0.)-A.Aero,-H*1.7,H*1.7);
        }
        Remaining-=H;
    }while(Remaining>.000001);
    double Relief=0.,Nearest=30.;
    int Closest=-1;
    Count=0;Position=1;
    auto* Paint=P.Pacers.Num()?P.Pacers[0]->GetMaterial(0):P.Rider->GetMaterial(0);
    for(int I=0;I<N;++I){
        auto& A=X.Riders[I];
        const double Gap=A.S-X.Player,D=std::abs(Gap);
        if(!A.Finished && A.S>=0.)Relief=FMath::Max(Relief,Wind(Gap,A.Lateral));
        if(A.Finished ? A.FinishTime<T : Gap-A.StartCredit*8.25>0.)++Position;
        if(!A.Finished && A.S>.2 && D<3500. && (Loop || A.S<End-.3))MapDots.Add(Point(A.S));
        const bool Visible=!A.Finished && Gap> -35. && Gap<175. && A.S>.2 && (Loop || A.S<End-.3);
        if(!Visible){
            if(auto* M=A.Model.Get())if(M->IsVisible())M->SetVisibility(false);
            continue;
        }
        ++Count;
        if(D<Nearest){Closest=I;Nearest=D;}
        const FVector F=(Point(A.S+1.)-Point(A.S-1.)).GetSafeNormal();
        const FVector Side=FVector::CrossProduct(FVector::UpVector,F).GetSafeNormal();
        FVector Base=Point(A.S)+Side*(A.Lateral*100.);
        Base.Z-=2.8*A.Lateral*(3.04+A.Lateral)/(3.35*3.35);
        OsloLocal::Draw(P,A,P.PackBuffers,Paint,Base,F,P.Curvature(Station(A.S)),D,T,X.Verified);
    }
    if(Event!=Casual)Count=N;
    else if(Closest>=0 && T>=X.LastLine){
        const auto& A=X.Riders[Closest];
        Notice=FString::Printf(TEXT("%s   %.0f W"),OsloLocal::Name(A.Id),A.Watts);
    }
    Draft=Event==Wednesday || X.Coffee?0.:Draft+(Relief-Draft)*(1.-std::exp(-4.*Step));
}
