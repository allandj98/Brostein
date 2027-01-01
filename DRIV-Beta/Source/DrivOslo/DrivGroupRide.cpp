#include "DrivGroupRide.h"
#include "DrivGameMode.h"
#include "DrivBalance.h"
#include "LiveDraft5A.h"
#include "DrivManual.h"
#include "Common/UdpSocketBuilder.h"
#include "Containers/StringConv.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "IPAddress.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include <cmath>
#include <cstring>

bool FDrivGroupRide::Open(bool Loop)
{
    const TCHAR* Cmd=FCommandLine::Get();
    if (!FParse::Value(Cmd,TEXT("DrivGroupPort="),Port)) return true; // solo ride
    if (Port<1024 || Port>65535 || (DrivManualWatts()<0 && !FParse::Param(Cmd,TEXT("DrivSensorOnly"))))
        return false;
    bLoop=Loop;
    bPrivate5A=FParse::Param(Cmd,TEXT("DrivPrivate5A"));
    if(bPrivate5A && !FParse::Value(Cmd,TEXT("DrivRoute="),PrivateRoute))
        PrivateRoute=TEXT("tryvann");
    int32 BikeId=0;
    FParse::Value(Cmd,TEXT("KitBike="),BikeId);
    bCanDraft=bPrivate5A && BikeId!=2 && !FParse::Param(Cmd,TEXT("DrivNoDraft"));
    bStarted=false;
    Clear();
    Bridge=FUdpSocketBuilder(TEXT("DrivGroup")).AsNonBlocking()
        .BoundToAddress(FIPv4Address::InternalLoopback).BoundToPort(0);
    return Active();
}

void FDrivGroupRide::Close()
{
    Clear();
    if (!Bridge) return;
    Bridge->Close();
    if (ISocketSubsystem* Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)) Net->DestroySocket(Bridge);
    Bridge=nullptr;
}

void FDrivGroupRide::Clear()
{
    for (FPeer& P:Peers) P=FPeer{};
    Draft=0.;
    bHold=bAdjusting=false;
    Buddy.Empty(); Spawn=-1.;
    SecondsLeft=-1;
    Online=0;
    Gate=-1.;
}

double FDrivGroupRide::Gap(double Delta,double End) const
{
    return bLoop ? std::remainder(Delta,End) : Delta;
}

namespace DrivGroupWire
{
    static bool Number(const FString& V,double Max,double& Out)
    {
        if (V.Len()>18 || V.IsEmpty() || !V.IsNumeric()) return false;
        Out=FCString::Atod(*V);
        return FMath::IsFinite(Out) && Out>=0. && Out<=Max;
    }

    static bool Digits(const FString& V,int32 Limit)
    {
        if (V.IsEmpty() || V.Len()>Limit) return false;
        for (TCHAR Ch:V) if (Ch<'0' || Ch>'9') return false;
        return true;
    }
}

void FDrivGroupRide::Receive(const FString& Text,double Now,double End)
{
    using namespace DrivGroupWire;
    TArray<FString> Lines,Fields;
    if (Text.ParseIntoArrayLines(Lines,true)<1 || Lines.Num()>MaxPeers+1) return;
    const int32 Width=Lines[0].ParseIntoArray(Fields,TEXT("|"),false);
    const bool Together=bPrivate5A && Width==7 && Fields[0]==TEXT("G2");
    if ((!Together && (Width!=3 || Fields[0]!=TEXT("G1"))) || !Digits(Fields[2],6)) return;
    double Placement=-1.;
    if(Together && (!Digits(Fields[3],20) ||
        (Fields[4]!=TEXT("-1") && Fields[4]!=TEXT("-1.000") && !Number(Fields[4],End,Placement)) ||
        (Fields[5]!=TEXT("1") && (bLoop || Fields[5]!=TEXT("-1"))) ||
        (Fields[6]!=TEXT("1") && Fields[6]!=TEXT("0")))) return;
    if (Fields[1]==TEXT("-1")) { Clear(); return; }
    if (!Digits(Fields[1],12)) return;
    const int32 Total=FCString::Atoi(*Fields[2]);
    if(bPrivate5A && (Total<Lines.Num() || Total>100))return;
    const double Delay=FCString::Atod(*Fields[1])*.001;
    // Never release the gate from elapsed local time, only from a fresh
    // explicit zero. Once underway, losing the network never pauses the ride.
    bHold=Together && Fields[6]==TEXT("1");
    Buddy=bHold && Fields[3]!=TEXT("0") ? Fields[3] : FString();
    Spawn=bStarted ? -1. : Placement;
    SpawnSign=Together && Fields[5]==TEXT("-1") ? -1 : 1;
    Gate=Now+Delay;
    Online=FCString::Atoi(*Fields[2]);
    LastRx=Now;
    FPeer Next[MaxPeers];
    for (int32 I=1;I<Lines.Num();++I)
    {
        const int32 Columns=Lines[I].ParseIntoArray(Fields,TEXT("|"),false);
        if ((Columns!=7 && !(bPrivate5A && Columns==10)) ||
            !Digits(Fields[0],20) || Fields[1].IsEmpty() || Fields[1].Len()>18 ||
            (Fields[4]!=TEXT("1") && (bLoop || Fields[4]!=TEXT("-1")))) continue;
        bool Bad=false;
        for (TCHAR Ch:Fields[1]) if (Ch<32 || Ch==127) Bad=true;
        if (Bad) continue;
        FPeer P;
        P.Id=Fields[0];
        P.Name=Fields[1];
        P.Sign=Fields[4]==TEXT("1")?1:-1;
        if (!Number(Fields[2],End,P.Station) || !Number(Fields[3],40.,P.Speed) ||
            !Number(Fields[5],260.,P.Rpm) || !Number(Fields[6],3500.,P.Watts)) continue;
        if(Columns==10){
            if(Fields[7]!=TEXT("-")){
                if(Fields[7].Len()!=2 || Fields[7][0]<'A' || Fields[7][0]>'Z' || Fields[7][1]<'A' || Fields[7][1]>'Z')continue;
                P.Country=Fields[7];
            }
            if(Fields[8]!=TEXT("-") && !Number(Fields[8],175.,P.WattsPerKg))continue;
            if(Fields[9]!=TEXT("0") && Fields[9]!=TEXT("1"))continue;
            P.bFriend=Fields[9]==TEXT("1");
        }
        P.Display=P.Station;
        for (const FPeer& Old:Peers)
        {
            if (Old.Id!=P.Id) continue;
            P.Phase=Old.Phase;
            P.Travel=Old.Travel;
            P.Crank=Old.Crank;
            if (Old.Sign==P.Sign && FMath::Abs(Gap(Old.Display-P.Station,End))<12.)
                P.Display=Old.Display;
            break;
        }
        // Preserve the mesh/colour slot across distance sorting and overtakes.
        int32 Slot=INDEX_NONE;
        for (int32 K=0;K<MaxPeers;++K)
        {
            if (Next[K].Id==P.Id) Bad=true;
            if (!Next[K].Present() && (Slot==INDEX_NONE || Peers[K].Id==P.Id)) Slot=K;
        }
        if (!Bad && Slot!=INDEX_NONE) Next[Slot]=MoveTemp(P);
    }
    for (int32 K=0;K<MaxPeers;++K) Peers[K]=MoveTemp(Next[K]);
}

void FDrivGroupRide::Update(ADrivPawn& P,double Dt,double End)
{
    if (!Bridge) return;
    const double Now=FPlatformTime::Seconds();
    // A route extension changes the station system. Never relay it as the old course.
    if(bPrivate5A && P.InNetwork() && P.Network->Id!=PrivateRoute){
        Clear();return;
    }
    if (ISocketSubsystem* Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
    {
        if (Now-LastTx>=.2)
        {
            LastTx=Now;
            const bool Moving=!P.bPausedRide && !P.Traffic.Stopped();
            FString Out=FString::Printf(TEXT("D1|%.3f|%.3f|%d|%.1f|%.1f"),P.Metres,
                Moving?P.Speed:0.,P.bReturning?-1:1,Moving?P.Rpm:0.,Moving?P.Power:0.);
            if(bPrivate5A && P.OnRates()){
                const int32 SplitMs=P.Rates.RoomClock(!P.Session.bTogether && Moving && P.bSensorOnly && P.bLive && !P.bDropped && !P.bSensorCheck);
                Out=TEXT("D3|calperates|")+Out.Mid(3)+FString::Printf(TEXT("|%d"),SplitMs);
            }else if(bPrivate5A)Out=FString(TEXT("D2|"))+PrivateRoute+TEXT("|")+Out.Mid(3);
            const bool Ready=(!P.Session.IsOpen() || P.Session.bReady) && !P.bDropped &&
                (!P.bSensorOnly || P.bLive) && !P.Dock.Asking() && !P.Dock.bFailed;
            if(bPrivate5A) Out+=Ready?TEXT("|1"):TEXT("|0");
            Out.ReplaceCharInline(TEXT(','),TEXT('.'));
            FTCHARToUTF8 Bytes(*Out);
            TSharedRef<FInternetAddr> To=Net->CreateInternetAddr();
            To->SetIp(0x7f000001u);
            To->SetPort(Port);
            int32 Sent=0;
            Bridge->SendTo(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length(),Sent,*To);
        }
        uint32 Pending=0;
        for (int32 I=0;I<16 && Bridge->HasPendingData(Pending);++I)
        {
            TSharedRef<FInternetAddr> From=Net->CreateInternetAddr();
            uint8 Packet[2048];
            int32 Count=0;
            if (!Bridge->RecvFrom(Packet,sizeof(Packet),Count,*From,ESocketReceiveFlags::None)) break;
            if (Count<6 || Count>=int32(sizeof(Packet)) || From->GetPort()!=Port ||
                From->ToString(false)!=TEXT("127.0.0.1") || std::memchr(Packet,0,Count)) continue;
            FUTF8ToTCHAR Input(reinterpret_cast<const ANSICHAR*>(Packet),Count);
            const FString FrameText(Input.Length(),Input.Get());
            if(bPrivate5A && P.OnRates() && FrameText.StartsWith(TEXT("RATES|"))){
                P.Rates.Read(FrameText.Mid(6),true);continue;
            }
            Receive(FrameText,Now,End);
        }
    }
    if (Now-LastRx>(bPrivate5A?1.3:2.) && Gate>=0.) Clear();
    bAdjusting=false;
    if (!P.bSensorOnly && Now>=NextTrace){
        NextTrace=Now+.5;
        const FString Root51=FPlatformMisc::GetEnvironmentVariable(TEXT("DRIV_QA_HOME"));
        if(!Root51.IsEmpty() && FPaths::FileExists(*(Root51/TEXT("ride-audit.qa")))){
            int32 Count51=0;double Gap51=0.;
            for(const FPeer& Rider:Peers)if(Rider.Present()){++Count51;Gap51=Rider.Gap;}
            const FString Row51=FString::Printf(TEXT("%.3f|%.3f|%.3f|%.3f|%.2f|%.2f|%d|%d|%d|%d|%d|%.5f|%.2f|%d|%d|%d|%d\n"),
                Now,P.Session.MovingTime,P.Session.MetresEarned,P.Metres,P.Speed,P.Power,
                int32(bStarted),int32(P.bPausedRide),Online,Count51,int32(bHold),Draft,Gap51,
                int32(P.Session.bTogether),int32(!Buddy.IsEmpty()),SecondsLeft,int32(P.bReturning));
            FFileHelper::SaveStringToFile(Row51,*(Root51/TEXT("motion.psv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        }
    }
    if (!Connected() && Gate<0.){if(P.OnRates())P.Rates.Room.Reset();return;}
    SecondsLeft=Gate==LastRx ? 0 : FMath::Max(1,FMath::CeilToInt32(Gate-Now));
    const double Step=FMath::Clamp(Dt,0.,.10);
    for (FPeer& Other:Peers)
    {
        if (!Other.Present()) continue;
        // Short extrapolation bridges network jitter. Freeze before the
        // timeout instead of allowing a rider to coast out of sight.
        const double Age=Now-LastRx, Rate=Other.Speed*Other.Sign;
        const double Target=Other.Station+Rate*FMath::Min(Age,.65);
        const double Old=Other.Display;
        if (Age<.65) Other.Display+=Rate*Step;
        Other.Display+=Gap(Target-Other.Display,End)*(1.-std::exp(-Step/.13));
        Other.Display=bLoop ? std::fmod(Other.Display+End,End) : FMath::Clamp(Other.Display,0.,End);
        Other.Gap=Gap(Other.Display-P.Metres,End)*(P.bReturning?-1.:1.);
        if(bStarted && bHold && Other.Id==Buddy && Age<.65 &&
            Other.Sign==(P.bReturning?-1:1) && Other.Watts>0. && Other.Speed>.1 &&
            P.Power>0. && !P.bPausedRide && !P.bDropped && !P.Traffic.Stopped()){
            bAdjusting=true;
            PaceSpeed=Other.Speed;
            PaceGap=Other.Gap;
        }
        Other.Travel+=FMath::Abs(Gap(Other.Display-Old,End));
        Other.Phase=Other.Crank.AdvanceBy(Step,Age<.65?Other.Rpm:0.,Other.Speed,Other.Phase);
    }
    LiveDraft5A::Peer Nearby[MaxPeers];
    int32 N=0;
    for(int32 I=0;I<MaxPeers;++I){
        const auto& R=Peers[I];
        if(!R.Present())continue;
        Nearby[N++]={R.Gap,R.Speed,LiveDraft5A::Lateral(I,R.Gap),R.Sign==(P.bReturning?-1:1)};
    }
    Draft=LiveDraft5A::Step(Draft,Step,P.Speed,
        bCanDraft && bStarted && Connected() && !P.bPausedRide && !P.bDropped && !P.Traffic.Stopped(),
        Now-LastRx,Nearby,N);
}

// A late arrival may choose an initial station exactly once. The odometer
// and FIT clock start at zero. A reconnect can never use this path.
bool FDrivGroupRide::Place(ADrivPawn& P,double End)
{
    if(bStarted || Spawn<0. || Spawn>End || P.Distance!=0. || P.Session.MovingTime!=0. ||
       P.Session.Resumed || P.Metres!=0.) return true;
    if(!P.Session.MarkTogether()) return false;
    P.Metres=Spawn; P.bReturning=SpawnSign<0;
    P.Session.Progress.Last=Spawn;
    P.Session.Progress.bStarted=!P.bReturning;
    P.Session.bReturnValid=P.bReturning;
    return true;
}

// Couple the two velocities with a damped, bounded acceleration. Never
// modify a sensor reading, ERG prescription, trainer grade or odometer.
void FDrivGroupRide::Pace(ADrivPawn& P,double Dt)
{
    if(!bAdjusting || P.bPausedRide || P.Power<=0. || P.bDropped || Dt<=0.) return;
    const double Aim=FMath::Clamp(PaceSpeed+.23*PaceGap,0.,24.);
    const double Delta=FMath::Clamp((Aim-P.Speed)*(1.-std::exp(-Dt*1.8)),-1.5*Dt,1.5*Dt);
    if(FMath::Abs(Delta)>.000001 && P.Session.MarkTogether())
        P.Speed=FMath::Clamp(P.Speed+Delta,0.,24.);
}

void ADrivPawn::PoseGroup()
{
    static_assert(FDrivGroupRide::MaxPeers<=FDrivRiders::Count);
    const TArray<FProcMeshTangent> Tangents;
    const double End=(Path.Num()-1)*2.;
    const bool Loop=bTrack || IsOsloLoop();
    // Keep equal-position riders side by side. Stagger a dense start grid
    // slightly in the view only. The received station and HUD gaps stay exact.
    double Occupied[FDrivGroupRide::MaxPeers]={};
    for (int32 I=0;I<FDrivGroupRide::MaxPeers;++I)
    {
        const auto& Peer=GroupRide.Peers[I];
        UProceduralMeshComponent* Mesh=Pacers[I].Get();
        const bool Visible=Peer.Present() && FMath::Abs(Peer.Gap)<180. &&
            !(Tour.Active && Peer.Sign<0 && Peer.Display<Tour.Stop());
        if (Mesh->IsVisible()!=Visible) Mesh->SetVisibility(Visible);
        if (!Visible) continue;
        const double Dir=Peer.Sign;
        const double Offset=LiveDraft5A::Lateral(I,Peer.Gap);
        double S=Peer.Display;
        for (int32 Pass=0;Pass<I/2;++Pass)
        {
            bool Clear=true;
            for (int32 K=I%2;K<I;K+=2)
            {
                if (!Pacers[K]->IsVisible() || GroupRide.Peers[K].Sign!=Peer.Sign) continue;
                const double Diff=Loop ? std::remainder(S-Occupied[K],End) : S-Occupied[K];
                if (FMath::Abs(Diff)>=2.05) continue;
                S+=Dir*2.06-Diff;
                Clear=false;
            }
            if (Clear) break;
        }
        Occupied[I]=S;
        if (!Loop) S=FMath::Clamp(S,0.,End);
        const auto Lane=[&](double D)
        {
            if (Loop) D-=std::floor(D/End)*End;
            if(bTrack)return LaneAt(D);
            if(Tour.Active && Dir<0.)D-=Tour.Stop();
            const auto& Points=Dir>0.?UpLane:DownLane;
            const double T=D*.5;
            const int32 N=FMath::Clamp(FMath::FloorToInt32(T),0,Points.Num()-2);
            return Points[N]+(Points[N+1]-Points[N])*(T-N);
        };
        const double Half=Dir*.514/FMath::Clamp((Lane(S+1.)-Lane(S-1.)).Size()*.005,.70,1.30);
        const FVector F=Lane(S+Half), R=Lane(S-Half);
        const FVector Axis=(DrivPath::Smooth(Lane,S+Half)-DrivPath::Smooth(Lane,S-Half)).GetSafeNormal();
        FVector Base=DrivPath::Smooth(Lane,S)+FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal()*(100.*Offset);
        Base.Z=.5*(F.Z+R.Z)-.095-2.8*Offset*(3.04+Offset)/(3.35*3.35);
        const FVector A=(Lane(S)-Lane(S-5.*Dir))*.01, B=(Lane(S+5.*Dir)-Lane(S))*.01;
        const double Bend=2.*(A.X*B.Y-A.Y*B.X)/FMath::Max(1.,A.Size2D()*B.Size2D()*(A+B).Size2D());
        FRotator Turn=Axis.Rotation();
        const double Bank=FMath::RadiansToDegrees(FMath::Atan(Peer.Speed*Peer.Speed*Bend/9.80665));
        Turn.Roll=DrivBalance::RollDegrees(FMath::Clamp(Bank,-30.,30.),Peer.Phase,0.,FMath::Min(1.,Peer.Watts/250.));
        Mesh->SetWorldLocationAndRotation(Base,Turn);
        // A rider can return to a different rendering slot after a brief
        // disconnect. Tie the jersey palette to the opaque room identity.
        const int32 Kit51=1+int32(GetTypeHash(Peer.Id)%FDrivGroupRide::MaxPeers);
        PackBuffers.Sample(Peer.Phase,Peer.Travel,0.f,float(FMath::Clamp(Bend*1.028,-.14,.14)));
        for (int32 J=0;J<2;++J)
            Mesh->UpdateMeshSection(J,PackBuffers.Positions[J],PackBuffers.Normals[J],
                PackBuffers.UVs[J],PackBuffers.Kit[Kit51][J],Tangents);
    }
}
