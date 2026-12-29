#include "OsloJournal.h"
#include "DrivGameMode.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"

namespace OsloTimes {
static bool Test(const ADrivPawn& P){
#if __has_include("DrivHub.h")
    if(P.Session.bAssisted)return true;
#endif
    return P.bShowcase || P.Session.bCheck || P.Session.bStreetDemo || P.bSensorCheck;
}
static void Write(const FString& File,const FString& Body){
    const FString Tmp=File+TEXT(".part");
    if(FFileHelper::SaveStringToFile(Body,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        IFileManager::Get().Move(*File,*Tmp,true);
}
static TArray<double> Read(const FString& Path,int32 Limit){
    TArray<FString> Rows;
    TArray<double> Out;
    if(IFileManager::Get().FileSize(*Path)>Limit*32ll || !FFileHelper::LoadFileToStringArray(Rows,*Path) || Rows.Num()>Limit)return Out;
    for(const FString& R:Rows){
        const double Value=FCString::Atod(*R);
        if(!R.IsNumeric()|| !FMath::IsFinite(Value)||Value<0.||Value>99999999.)return {};
        Out.Add(Value);
    }
    return Out;
}
static FString F(double T){return FString::Printf(TEXT("%.5f\n"),T);}
static FString Time(double T){const int S=FMath::RoundToInt32(T);return FString::Printf(TEXT("%d:%02d"),S/60,S%60);}
}
void FOsloJournal::Init(ADrivPawn& P,const FString& Id){
    if(P.bBatchPhotos || OsloTimes::Test(P))return;
    Enabled=true; Course=Id;
    Eligible=P.Session.IsOpen();
    const FDateTime Now=FDateTime::Now();
    Today=Now.ToString(TEXT("%Y%m%d"));
    Week=(Now-FTimespan::FromDays(int32(Now.GetDayOfWeek()))).ToString(TEXT("%Y%m%d"));
    const double End=P.RouteLength();
    if(P.bDawn){
        Climbs.Add({TEXT("Kongsveien"),0.,1936.});
        Climbs.Add({TEXT("Sandvadsvingene"),15762.,18208.});
        Climbs.Add({TEXT("Ingierstrand"),18208.,23108.});
    }else if(P.Tour.Active){
        if(P.Tour.Special)Climbs.Add({TEXT("Kongsveien"),1540.,3476.});
        const double Peak=P.Tour.Special?21326.:36074.;
        Climbs.Add({TEXT("Grefsenkollen"),Peak-4120.,Peak});
        Climbs.Add({TEXT("Tryvann"),P.Tour.Climb(),P.Tour.Climb()+5590.});
    }else if(P.bEnebakk){
        // Stations follow the smoothed elevation samples in IK Hero's GPX.
        Climbs.Add({TEXT("Durudkneika"),62350.,62820.});
        Climbs.Add({TEXT("Hauketo – Ljabru"),79110.,79970.});
        Climbs.Add({TEXT("Skullerudknekkeren"),82610.,83060.});
    }else if(P.bMaridalen)Climbs.Add({TEXT("Hammeren – Skar"),4000.,8380.});
    else if(P.bRing3)Climbs.Add({TEXT("Ring 3"),5020.,11568.});
    else if(P.IsTryvann()||P.bValley){
        if(P.bValley)Climbs.Add({TEXT("Olaf Bulls vei"),P.Valley.Foot,P.Valley.Top});
        Climbs.Add({TEXT("Tryvann"),P.Valley.Climb+50.,P.Valley.Climb+5590.});
    }
    if(!P.bFree)Trace.Add(0.);
    if(!Eligible)return;
    // Manual power and sensor rides get independent personal bests. All
    // files live in the current profile (including the temporary guest).
    Directory=FPaths::GetPath(P.Session.File)/TEXT("Oslo")/(P.bSensorOnly?TEXT("Rulle"):TEXT("Manuell"));
    IFileManager::Get().MakeDirectory(*Directory,true);
    // Keep the original Enebakk record key when removing its group event.
    Key=Directory/(Course+(P.Session.bGravel?TEXT("-grus"):TEXT("-vei"))+FString::FromInt(P.bEnebakk?5:P.Bunch.Event));
    TArray<double> Tables=OsloTimes::Read(Directory/TEXT("watt.dat"),5);
    if(Tables.Num()==5)for(int J=0;J<5;J++)Records[J]=Tables[J];
    Tables=OsloTimes::Read(Key+TEXT(".segment"),3*Climbs.Num());
    if(Tables.Num()==3*Climbs.Num())for(int J=0;J<Climbs.Num();J++){
        Climbs[J].Best=Tables[3*J];
        if(Tables[3*J+1]==FCString::Atod(*Today))Climbs[J].Day=Tables[3*J+2];
    }
    Tables=OsloTimes::Read(Directory/TEXT("week.dat"),3);
    if(Tables.Num()==3 && Tables[0]==FCString::Atod(*Week)){Weekly=Tables[1];WeekBest=Tables[2];}
    if(!P.bFree){
        const int N=FMath::CeilToInt32(End/10.)+1;
        BestTrace=OsloTimes::Read(Key+TEXT(".ghost"),N);
        bool OK=BestTrace.Num()==N && BestTrace[0]==0.;
        for(int J=1;OK && J<N;J++)OK=BestTrace[J]>BestTrace[J-1];
        if(!OK)BestTrace.Reset();
        if(BestTrace.Num())BestTime=BestTrace.Last();
    }
    Challenge=FString::Printf(TEXT("Uka   ·   %.1f / 100 km"),Weekly*.001);
}
void FOsloJournal::Second(ADrivPawn& P,double Joules){
    if(!Eligible || OsloTimes::Test(P))return;
    Energy.Add((Energy.IsEmpty()?0.:Energy.Last())+Joules);
    const int Width[]={60,300,600,1200,3600};
    for(int J=0;J<5;J++)if(Energy.Num()>=Width[J]){
        double Total=Energy.Last()-(Energy.Num()>Width[J]?Energy.Last(Width[J]):0.);
        Peaks[J]=FMath::Max(Peaks[J],Total/Width[J]);
        if(Peaks[J]>Records[J]+.01){
            if(!J && Records[J]>0. && Peaks[J]>WeekBest+3.){
                Message=FString::Printf(TEXT("Ukebeste   ·   1 min   ·   %.0f W"),Peaks[J]);
                Until=P.Seconds+4.;
            }
            Records[J]=Peaks[J];
        }
    }
    WeekBest=FMath::Max(WeekBest,Peaks[0]);
    Challenge=FString::Printf(TEXT("Uka   %.1f / 100 km  ·  1 min %.0f W"),(Weekly+P.Distance)*.001,WeekBest);
    Dirty=true;
}
void FOsloJournal::Step(ADrivPawn& P,double S,double End,double Dt,bool Cross){
    if(!Eligible)return;
    if(OsloTimes::Test(P)){Eligible=false;return;}
    if(Weekly+P.Distance>=100000. && Weekly+P.Distance-P.Speed*Dt<100000.){
        Message=TEXT("Ukesmålet nådd   ·   100 km i Oslo");Until=P.Seconds+10.;
    }
    if(P.bReturning || P.bFree || P.Metres<=S)return;
    auto When=[&](double D){return P.Seconds-Dt*FMath::Clamp((P.Metres-D)/(P.Metres-S),0.,1.);};
    if(!Trace.Num())Trace.Add(0.);
    const int EndIndex=FMath::CeilToInt32(End/10.);
    while(Trace.Num()<=EndIndex && P.Metres>=FMath::Min(Trace.Num()*10.,End)){
        Trace.Add(When(FMath::Min(Trace.Num()*10.,End))-StartClock);
    }
    if(BestTime>0. && BestTrace.Num()>1 && ShowGhost){
        const int J=FMath::Min(int(P.Metres/10.),BestTrace.Num()-2);
        const double U=(P.Metres-J*10.)/FMath::Min(10.,End-J*10.);
        Delta=(P.Seconds-StartClock)-FMath::Lerp(BestTrace[J],BestTrace[J+1],U);
        Split=FString::Printf(TEXT("Ghost   %+.1f s   ·   PB %s"),Delta,*OsloTimes::Time(BestTime));
    }
    for(auto& Gate:Climbs){
        if(Gate.Clock<0. && S<=Gate.Start && P.Metres>Gate.Start){
            Gate.Clock=When(Gate.Start); Message=Gate.Name+TEXT("   ·   Tidtaking startet");Until=P.Seconds+4.;
        }
        if(Gate.Clock<0.)continue;
        if(P.Metres<Gate.End){
            Split=Gate.Name+TEXT("   ")+OsloTimes::Time(P.Seconds-Gate.Clock);
            if(Gate.Best>0.)Split+=TEXT("   ·   PB ")+OsloTimes::Time(Gate.Best);
            continue;
        }
        const double Time=When(Gate.End)-Gate.Clock;
        if(Time>0.){
            const bool PB=Gate.Best<=0. || Time<Gate.Best;
            if(PB)Gate.Best=Time;
            King=Gate.Day<=0. || Time<=Gate.Day;
            if(King)Gate.Day=Time;
            P.Gestures.Kom=King;
            Message=Gate.Name+TEXT("   ")+OsloTimes::Time(Time)+(PB?TEXT("   ·   Personlig rekord"):King?TEXT("   ·   Dagens KOM"):TEXT(""));
            Until=P.Seconds+9.;Dirty=true;
        }
        Split.Empty();Gate.Clock=-1.;
    }
    if(P.Metres>=End){
        if(Trace.Num()==EndIndex+1 && Trace.Last()>0. && (!BestTime || Trace.Last()<BestTime)){
            BestTrace=Trace;BestTime=Trace.Last();Dirty=true;
        }
        if(Cross){Trace.Reset();Trace.Add(0.);StartClock=P.Seconds;}
        if(!P.Bunch.Event || !P.bDawn){Message=TEXT("I mål    ·    Y   Se høydepunktene");Until=P.Seconds+12.;}
    }
}
void FOsloJournal::Save(ADrivPawn& P){
    if(!Eligible || !Dirty || OsloTimes::Test(P) || Directory.IsEmpty() || P.Distance<1.)return;
    FString PowerLog,SplitLog,History;
    for(double V:Records)PowerLog+=OsloTimes::F(V);
    for(auto& Gate:Climbs)SplitLog+=OsloTimes::F(Gate.Best)+Today+TEXT("\n")+OsloTimes::F(Gate.Day);
    for(double V:BestTrace)History+=OsloTimes::F(V);
    OsloTimes::Write(Directory/TEXT("watt.dat"),PowerLog);
    OsloTimes::Write(Directory/TEXT("week.dat"),Week+TEXT("\n")+OsloTimes::F(Weekly+P.Distance)+OsloTimes::F(WeekBest));
    if(!SplitLog.IsEmpty())OsloTimes::Write(Key+TEXT(".segment"),SplitLog);
    if(!History.IsEmpty())OsloTimes::Write(Key+TEXT(".ghost"),History);
    Dirty=false;
}

void FOsloJournal::Visual(ADrivPawn& P,double Dt){
    if(!Enabled)return;
    if(Reel>=0.){PlayReel(P,Dt);return;}
    if(!P.bPausedRide && P.Seconds>=NextSample && !P.IsPhotoTour()){
        NextSample=P.Seconds+.48;
        Samples.Add(Moment{P.Rider->GetComponentLocation(),P.Rider->GetComponentRotation(),P.Seconds,
            P.Phase,P.Distance,P.Power,P.Speed,P.Metres,P.bReturning,P.Rpm});
    }
    // An eased uncut aerial move follows the real rider through open scenic stretches.
    if(Drone && !P.bPausedRide && P.CameraMode==0 && P.VistaMode==0 && !P.IsPhotoTour()){
        auto Shot=[&](double Centre){
            return 1.-FMath::SmoothStep(15.,67.,FMath::Abs(P.Metres-Centre));
        };
        double Rise=P.bDawn?Shot(20835.)+Shot(23025.):P.bMaridalen?Shot(3120.)+Shot(12445.):
            P.bValley?Shot(2025.)+Shot(12490.):P.IsTryvann()?Shot(3110.)+Shot(5750.):
            P.Tour.Active?Shot(P.Tour.Climb()+3110.)+Shot(P.Tour.Peak()-210.):
            P.bFree && P.Roam.Edges[P.Roam.Current].Tag==TEXT("coast")?Shot(P.RouteLength()*.55):0.;
        if(Rise>0.){
            const FVector Foot=P.Rider->GetComponentLocation();
            const FVector Axis=P.Rider->GetForwardVector();
            const FVector Side=FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal();
            const FVector Rig=Foot-Axis*1120.+FVector(0,0,840.)+Side*(355.*std::sin(P.Seconds*.22));
            const FVector Aim=Foot+Axis*670.+FVector(0,0,79.);
            P.Cam->SetWorldLocationAndRotation(FMath::Lerp(P.Cam->GetComponentLocation(),Rig,Rise),
                FQuat::Slerp(P.Cam->GetComponentQuat(),(Aim-Rig).Rotation().Quaternion(),Rise));
        }
    }
    GhostAt=-1.;
    const double Time=P.Seconds-StartClock;
    if(Eligible && !P.bReturning && !P.bFree && ShowGhost && Time>0. && Time<BestTime && BestTrace.Num()>1 && !P.IsPhotoTour()){
        int A=0,B=BestTrace.Num()-1;
        while(B-A>1){int C=(A+B)/2;if(BestTrace[C]<Time)A=C;else B=C;}
        GhostAt=A*10.+FMath::Min(10.,P.RouteLength()-A*10.)*(Time-BestTrace[A])/(BestTrace[B]-BestTrace[A]);
    }
    if(GhostAt<0. || FMath::Abs(GhostAt-P.Metres)>105.){
        if(Ghost.IsValid())Ghost->SetVisibility(false);
        return;
    }
    auto* M=Ghost.Get();
    if(!M){
        M=NewObject<UProceduralMeshComponent>(&P);
        M->SetupAttachment(P.GetRootComponent());
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(false);
        M->SetMaterial(0,P.Rider->GetMaterial(0));M->SetMaterial(1,P.Rider->GetMaterial(0));
        M->RegisterComponent();Ghost=M;
    }
    const FVector Dir=(P.VisualAt(GhostAt+.75)-P.VisualAt(GhostAt-.75)).GetSafeNormal();
    const FVector Across=FVector::CrossProduct(FVector::UpVector,Dir).GetSafeNormal();
    M->SetWorldLocationAndRotation(P.VisualAt(GhostAt)-Across*94.,Dir.Rotation());
    M->SetVisibility(true);
    auto& Pack=P.PackBuffers;
    Pack.Sample(FMath::Fmod(Time*1.45,1.),GhostAt,0.f,0.f,&P.Effort.Body,1);
    for(int I=0;I<2;I++){
        TArray<FColor> Paint;
        Paint.Reserve(Pack.Positions[I].Num());
        for(const auto& C:Pack.Kit[1][I])Paint.Add(FColor(75+C.R/2,169+C.G/3,245,255));
        if(M->GetNumSections()<=I) M->CreateMeshSection(I,Pack.Positions[I],Pack.Indices[I],Pack.Normals[I],Pack.UVs[I],Paint,{},false);
        else M->UpdateMeshSection(I,Pack.Positions[I],Pack.Normals[I],Pack.UVs[I],Paint,{});
    }
}
