#include "DrivGameMode.h"
#include "U2Coach.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/DateTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#if !0
#include "Gasbu.h"
#endif

void ADrivPawn::SetupTraining()
{
    if(!Session.IsOpen() || Session.bCheck || bShowcase || Session.bStreetDemo)return;
    const double RoadLength2=(Path.Num()-1)*2.;
    U2::FCourseGates Gates2{0.,RoadLength2,RoadLength2,RoadLength2,false};
    if(OnRates()){Gates2.Foot=FCalpeRates::Start;Gates2.Summit=FCalpeRates::Finish;}
    else if(bHamar && !bHamarLong)Gates2={DrivGasbu::Foot,DrivGasbu::Gate,DrivGasbu::Decision,RoadLength2,true};
    else if(IsTryvann() || bValley){
        const double Approach2=bValley?Valley.Climb:0.;
        Gates2.Foot=Approach2+FDrivSegment::StartGate;
        Gates2.Summit=FMath::Min(RoadLength2,Approach2+FDrivSegment::FinishGate);
    }else if(Tour.Active)Gates2.Foot=Tour.Climb();
    U2::Coach().Start(Mass,!bSensorOnly,Gates2,Session.Resumed);
    if(U2::Coach().Live.View==0)PanelMode=2;
    double Foot=0.,Gate=(Path.Num()-1)*2.;
#if !0
    if(IsTryvann()){Foot=FDrivSegment::StartGate;Gate=FDrivSegment::FinishGate;}
    else if(OnRates()){Foot=FCalpeRates::Start;Gate=FCalpeRates::Finish;}
    else if(bHamar && !bHamarLong){Foot=DrivGasbu::Foot;Gate=DrivGasbu::Gate;}
    if(bFree)return;
#endif
    Session.Ghost.Init(Session.File,FCommandLine::Get(),bSensorOnly,Session.bGravel,Foot,Gate);
    // A validated result without a trace cannot give a live time split.
    if(IsTryvann() || OnRates()){
        int32 Pb=0;
        const TCHAR* Flag=IsTryvann()?TEXT("DrivTryvannBestMs="):TEXT("DrivRatesBestMs=");
        FParse::Value(FCommandLine::Get(),Flag,Pb);
        if(Pb<=0 || FMath::Abs(Session.Ghost.Personal.Time()*1000.-Pb)>1.)
            Session.Ghost.Personal.Points.Reset();
        if(Session.Resumed)Session.Ghost.Ranked=false;
    }
    if(Session.Resumed && IFileManager::Get().FileExists(*(Session.File+TEXT(".together"))))
        Session.MarkTogether();
    if(Session.Resumed){
        if(!ResumeRide()){
            bDataReady=false;
            Session.Fail(TEXT("Kunne ikke lese lagret tur. Velg lagre i dagboka."));
            return;
        }
        UpdateGrade();Animate(false);Pose();
    }
    MakePacer();
    Session.Ghost.Compare(FMath::Max(0.,Metres-Foot));
}

void ADrivPawn::MakePacer()
{
    Session.Ghost.MakePace(Session.Bike,Mass,[this](double S){return ElevationAt(S);},
        [this](double S){
#if !0
            if(bTrack)return 0.;
#endif
            return Curvature(S);
        },[this](double S){
#if !0
            if(bKopparen)return Kopparen::IsGravel(S);
#endif
            return Session.bGravel;
        });
}

// Use the same animation and road coordinates as a pack rider. A separate
// component keeps it out of the drafting and collision models.
void ADrivPawn::PoseRival()
{
    const FDrivGhost& G=Session.Ghost;
    if(!G.Active || G.Mode==5 || !Session.bTrainer || GroupRide.Active() || bReturning || bShowcase || IsPhotoTour() || FMath::Abs(G.AheadMetres)>115. || !PackBuffers.Clip.Verts){
        if(RivalMesh)RivalMesh->SetVisibility(false);
        return;
    }
    const bool Create=!RivalMesh;
    if(Create){
        RivalMesh=NewObject<UProceduralMeshComponent>(this);
        RivalMesh->SetupAttachment(GetRootComponent());
        RivalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        RivalMesh->SetCastShadow(false);
        RivalMesh->RegisterComponent();
        UMaterialInterface* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
        for(int J=0;J<2;++J){
            RivalMesh->SetMaterial(J,Paint?Paint:Rider->GetMaterial(J));
            for(const FColor& C:PackBuffers.Kit[1][J]){
                const int32 L=(int32(C.R)+C.G+C.B)/3;
                RivalKit[J].Emplace(J?28:14+L/3,J?234:90+L/2,J?255:140+L*2/5);
            }
        }
    }
    RivalMesh->SetVisibility(true);
    const double S=G.Station;
    const FVector A=VisualAt(S-.514), B=VisualAt(S+.514);
    const FVector T=(B-A).GetSafeNormal();
    const FVector Side=FVector::CrossProduct(FVector::UpVector,T).GetSafeNormal();
    const FDrivTrace* Ref=G.Rival();
    const double V=Ref?(Ref->Sample(G.Time+.15,false)-Ref->Sample(FMath::Max(0.,G.Time-.15),false))/.30:0.;
    FRotator Rotation=T.Rotation();
    const double K=Curvature(S);
    Rotation.Roll=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(V*V*K/9.80665)),-32.,32.);
    RivalMesh->SetWorldLocationAndRotation((A+B)*.5-Side*106.,Rotation);
    PackBuffers.Sample(V<.2?.25:G.Time*1.48,S,0.f,float(FMath::Clamp(K,-.14,.14)),nullptr,1);
    const TArray<FProcMeshTangent> Tangents;
    for(int J=0;J<2;++J){
        if(Create) RivalMesh->CreateMeshSection(J,PackBuffers.Positions[J],PackBuffers.Indices[J],
            PackBuffers.Normals[J],PackBuffers.UVs[J],RivalKit[J],Tangents,false);
        else RivalMesh->UpdateMeshSection(J,PackBuffers.Positions[J],PackBuffers.Normals[J],
            PackBuffers.UVs[J],RivalKit[J],Tangents);
    }
}

void ADrivPawn::TrainingFrame()
{
    if(!Session.bReady || bShowcase || Session.bCheck || !Session.Stream.bEnabled || IsPhotoTour())return;
    const double Now=FPlatformTime::Seconds();
    auto& R=Session.Stream;
    if(!Session.ReconnectText.IsEmpty()){
        const double Elapsed=Now-Session.ReconnectAt;
        if(Elapsed>25. || !bPausedRide)Session.ReconnectText.Reset();
        else if(bLive && LastPacket>=Session.ReconnectAt+1. && !bDropped)
            Session.ReconnectText=TEXT("Tilkoblet · mellomrom for å fortsette");
        else if(Elapsed>17.)Session.ReconnectText=TEXT("Fant ikke rulla · prøv F6 igjen");
    }
    const bool Stopped=bPausedRide || Traffic.Stopped();
    if(Stopped && Session.WasMoving){
        U2::Coach().Live.Pause();
        R.Row();
        ++R.Block;
        Session.PausedAt=Now;
        Session.Ghost.SaveNow=true;
    }
    if(!Stopped && Session.PausedAt>=0.){
        R.PauseSeconds+=FMath::Max(0.,Now-Session.PausedAt);
        Session.PausedAt=-1.;
    }
    Session.WasMoving=!Stopped;
    if(Session.MovingTime>0. && Session.MetresEarned>0. && (Session.Ghost.SaveNow || Session.MovingTime>=Session.NextSnapshot)){
        Session.Ghost.SaveNow=false;
        Session.NextSnapshot=Session.MovingTime+5.;
        Session.RecoveryFailed=!WriteSnapshot();
    }
}

bool ADrivPawn::WriteSnapshot()
{
    if(Session.File.IsEmpty() || Session.bStreetDemo || Session.Ghost.End<=0.)return true;
    // Assisted launches have no receipt. Never overwrite a valid trainer ride.
    if(IFileManager::Get().FileExists(*(Session.File+TEXT(".assisted"))))return true;
    auto& R=Session.Stream;
    R.Row();R.Flush(Session.File);
    if(!R.Pending.IsEmpty() || !R.bEnabled)return false;
    const int64 Bytes=IFileManager::Get().FileSize(*(Session.File+TEXT(".stream")));
    if(Bytes<=0)return false;
    int32 Repeat=0;
    double LastLap=0.,LapStart=0.,BestLap=0.;
#if !0
    Repeat=int32(bHamarAgain);
    LastLap=LastLapTime;LapStart=LapStartTime;BestLap=BestLapTime;
#endif
    // The receipt and the stream byte boundary are one atomic generation.
    FString Data=FString::Printf(TEXT("DRIV1|%d|%.6f|%.6f|%.6f|%.6f|%.6f|%d\n"),
        Session.bTrack?Session.TrackLaps:Session.Finishes,Session.MetresEarned,Session.Ascent,Session.Kilocalories,
        Session.Best,Session.MovingTime,int32(Session.bTrainer));
    Data.Appendf(TEXT("DRIV2|%lld|%d|%.6f|%lld|%.6f|%.6f|%d|%d|%d|%.6f|%d|%d|%.6f|%.6f|%d|%d|%d|%.6f|%.6f|%.6f|%.6f|%.6f|%.6f|%d|%d|%.6f|%.6f|%.6f|%.6f|%d|%.6f|%.6f\n"),
        Bytes,int32(DemoWatts),Metres,FDateTime::UtcNow().ToUnixTimestamp(),(Path.Num()-1)*2.,Session.LegTime,
        int32(bReturning),int32(Session.Progress.bStarted),int32(Session.bReturnValid),R.PauseSeconds,R.Block,Lap,
        ClimbTimer.Elapsed,ClimbTimer.Joules,int32(ClimbTimer.bRunning),int32(ClimbTimer.bFinished),Repeat,LastLap,LapStart,BestLap,
        Mass,Distance,Seconds,Session.Finishes,Session.TrackLaps,Work,Climbing,HeartSeconds,HeartSum,PanelMode,Difficulty,NPower);
    Data+=Session.Ghost.Snapshot()+U2::Coach().Save();
    // Keep DRIV1, DRIV2, ghost and PLAN2 field positions unchanged for existing clients.
    if(InNetwork()){
        Data.Appendf(TEXT("N47|%s|%d|%d|%d"),*Network->Id,int32(Network->Extra),int32(Network->Repeat),Network->Times.Num());
        for(const auto& Split47:Network->Times)
            Data.Appendf(TEXT("|%.9f|%.9f|%.9f"),Split47.Began,Split47.Result,Split47.PB);
        Data+=TEXT("\n");
    }
    const FString Dest=Session.File+TEXT(".resume"),Tmp=Dest+TEXT(".tmp");
    return FFileHelper::SaveStringToFile(Data,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        && IFileManager::Get().Move(*Dest,*Tmp,true);
}

bool ADrivPawn::ResumeRide()
{
    TArray<FString> Lines,H,Totals;
    const FString Name=Session.File+TEXT(".resume");
    if(IFileManager::Get().FileSize(*Name)>128000000 || !FFileHelper::LoadFileToStringArray(Lines,*Name) ||
        Lines.Num()<7 || Lines[0].ParseIntoArray(Totals,TEXT("|"),false)!=8 || Totals[0]!=TEXT("DRIV1") ||
        Lines[1].ParseIntoArray(H,TEXT("|"),false)!=33 || H[0]!=TEXT("DRIV2"))return false;
    auto N=[&](int32 I){return FCString::Atod(*H[I]);};
    auto V=[&](int32 I){return FCString::Atod(*Totals[I]);};
    for(int I=1;I<H.Num();++I)if(!FMath::IsFinite(N(I)) || FMath::Abs(N(I))>1.e11)return false;
    for(int I=1;I<Totals.Num();++I)if(!FMath::IsFinite(V(I)) || V(I)<0. || V(I)>1.e9)return false;
    if(N(3)<0. || N(3)>N(5) || V(7)!=int32(Session.bTrainer) ||
        N(1)!=IFileManager::Get().FileSize(*(Session.File+TEXT(".stream"))) || N(21)<35. || N(21)>200. ||
        V(6)<=0. || V(6)>604800. || V(2)>V(6)*35.+1. || !Session.Ghost.Restore(Lines,2))return false;
    if(InNetwork() && Lines.Num()>8){
        TArray<FString> NetFields;
        if(Lines[8].ParseIntoArray(NetFields,TEXT("|"),false)<5 || NetFields[0]!=TEXT("N47"))return false;
        const bool Extra47=NetFields[2]==TEXT("1"),Repeat47=NetFields[3]==TEXT("1");
        if((!Extra47 && NetFields[2]!=TEXT("0")) || (!Repeat47 && NetFields[3]!=TEXT("0")))return false;
        if(Extra47 && (N(24)<1. || N(9)!=0. || N(7)!=0. || N(8)==0.))return false;
        if(Repeat47 && (!Network->CanRepeat() || N(7)==0. || N(9)==0. || N(24)<1.))return false;
        if(NetFields[1]!=Network->Id){
            // Never treat the persisted string as a file path. Resolve only legitimate continuations.
            const bool Ferry47=Network->Id==TEXT("troll-grand") && NetFields[1]==TEXT("custom-eidsdal");
            const bool Fjord47=Network->Classic() && NetFields[1]==TEXT("troll-fjord");
            const bool France48=Network->French && !Network->Extension().IsEmpty() && Network->Extension()==NetFields[1];
            if(!Extra47 || (!Ferry47 && !Fjord47 && !France48))return false;
            Network->Ferry=Ferry47;
            Session.bReturnValid=true;bPausedRide=true;
            if(!NetworkContinue(France48?Network->Extension():Ferry47?TEXT("custom-eidsdal"):TEXT("troll-fjord")))return false;
        }
        if(NetFields.Num()!=5+Network->Times.Num()*3 || FCString::Atoi(*NetFields[4])!=Network->Times.Num())return false;
        Network->Extra=Extra47;Network->Repeat=Repeat47;
        int32 Pos47=5;
        for(auto& Split47:Network->Times){
            Split47.Began=FCString::Atod(*NetFields[Pos47++]);
            Split47.Result=FCString::Atod(*NetFields[Pos47++]);
            Split47.PB=FCString::Atod(*NetFields[Pos47++]);
            if(!(Split47.Began>=-1. && Split47.Began<=N(23)+.001 &&
                 Split47.Result>=0. && Split47.Result<=N(23)+.001 &&
                 Split47.PB>=0. && Split47.PB<=604801.))return false;
        }
    }
    if(N(5)!=(Path.Num()-1)*2.)return false;
    Session.MetresEarned=V(2);Session.Ascent=V(3);Session.Kilocalories=V(4);Session.Best=V(5);Session.MovingTime=V(6);
    Session.NextSave=V(6)+60.;Session.NextSnapshot=V(6)+5.;
    Metres=N(3);Session.LegTime=N(6);bReturning=N(7)!=0.;
    Session.Progress.bStarted=N(8)!=0.;Session.Progress.Last=Metres;
    Session.bReturnValid=N(9)!=0.;
    auto& R=Session.Stream;
    R.PauseSeconds=N(10)+FMath::Max(0.,double(FDateTime::UtcNow().ToUnixTimestamp())-N(4));
    R.Block=int32(N(11))+1;Lap=int32(N(12));R.bWritten=true;
    R.Metres=V(2);R.Up=V(3);R.Kcal=V(4);R.Elapsed=R.LastRow=V(6);R.Next=FMath::FloorToDouble(V(6))+1.;
    R.Interval=Session.Ghost.Running?Session.Ghost.EffortId:0;
    ClimbTimer.Elapsed=N(13);ClimbTimer.Joules=N(14);ClimbTimer.bRunning=N(15)!=0.;ClimbTimer.bFinished=N(16)!=0.;
#if !0
    bHamarAgain=N(17)!=0.;LastLapTime=N(18);LapStartTime=N(19);BestLapTime=N(20);
    Journal.Eligible=false;
#endif
    Mass=N(21);Distance=N(22);Seconds=N(23);Session.Finishes=int32(N(24));Session.TrackLaps=int32(N(25));
    Work=N(26);Climbing=N(27);HeartSeconds=N(28);HeartSum=N(29);PanelMode=int32(N(30));Difficulty=N(31);NPower=N(32);
    Session.bCompleted=Session.Finishes>0;
    if(!U2::Coach().Resume(Lines,Session.File+TEXT(".stream")))return false;
    U2::Coach().Stamp(R);
    Session.PausedAt=FPlatformTime::Seconds();
    bPausedRide=true;Speed=0.;
    return true;
}