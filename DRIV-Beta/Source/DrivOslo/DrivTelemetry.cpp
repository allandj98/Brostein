#include "DrivGameMode.h"
#include "U2Trainer.h"

#include "Containers/StringConv.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

namespace DrivTelemetry
{
    constexpr double SampleTimeout = 3.0;
    constexpr double HeartbeatInterval = 0.25;

    // Accept exactly DRIV,<watts>,<rpm>,<bpm> without trailing data. A zero
    // watt sample is valid when coasting and must not be treated as a dropout.
    static bool ParseSample(const uint8* Bytes, int32 Count, int32 (&Fields)[3])
    {
        if (Count < 10 || Count > 17 || FMemory::Memcmp(Bytes, "DRIV,", 5) != 0)
        {
            return false;
        }
        constexpr int32 Limits[] = {3500, 260, 250};
        int32 I = 5;
        for (int32 Field = 0; Field < 3; ++Field)
        {
            // Only the cadence slot may carry the sentinel for missing data.
            if (Field==1 && I+2<Count && Bytes[I]=='-' && Bytes[I+1]=='1' && Bytes[I+2]==',')
            {
                Fields[1]=-1;
                I+=3;
                continue;
            }
            const int32 Start = I;
            int32 Value = 0;
            while (I < Count && Bytes[I] >= '0' && Bytes[I] <= '9')
            {
                Value = 10 * Value + (Bytes[I++] - '0');
                if (Value > Limits[Field])
                {
                    return false;
                }
            }
            if (I == Start || (Field < 2 && (I >= Count || Bytes[I++] != ',')))
            {
                return false;
            }
            Fields[Field] = Value;
        }
        return I == Count;
    }

    // Status messages never refresh watts. -1 invalid, 0 control lost,
    // 1..24 confirmed gear. Only the active peer and current launch count.
    static int32 Status(const uint8* Bytes, int32 Count, const FString& Id)
    {
        if (Count!=41 || Id.Len()!=32) return -1;
        const FTCHARToUTF8 Token(*Id);
        if (Token.Length()!=32 || FMemory::Memcmp(Bytes,"DRIV,",5)!=0 ||
            FMemory::Memcmp(Bytes+5,Token.Get(),32)!=0 || Bytes[37]!=',') return -1;
        if (FMemory::Memcmp(Bytes+38,"OFF",3)==0) return 0;
        if (Bytes[38]!='G' || Bytes[39]<'0' || Bytes[39]>'2' ||
            Bytes[40]<'0' || Bytes[40]>'9') return -1;
        const int32 Gear=10*(Bytes[39]-'0')+(Bytes[40]-'0');
        return Gear>=1 && Gear<=24 ? Gear : -1;
    }

    static void Send(FSocket& Socket, int32 BridgePort, const FDrivSession& Session, const FString& Value)
    {
        ISocketSubsystem* Subsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
        if (!Subsystem || BridgePort <= 0)
        {
            return;
        }
        TSharedRef<FInternetAddr> Peer = Subsystem->CreateInternetAddr();
        Peer->SetIp(0x7f000001u);
        Peer->SetPort(BridgePort);
        const FString Message = Session.ControlId.IsEmpty() ? FString::Printf(TEXT("DRIV,%s"), *Value)
            : FString::Printf(TEXT("DRIV,%s,%s"), *Session.ControlId, *Value);
        const FTCHARToUTF8 Encoded(*Message);
        int32 Sent = 0;
        Socket.SendTo(reinterpret_cast<const uint8*>(Encoded.Get()), Encoded.Length(), Sent, *Peer);
    }

    static void SendState(FSocket& Socket, int32 BridgePort, const FDrivSession& Session, double Percent,
                          bool bStop, bool bOnGravel = false)
    {
        FString Value = TEXT("STOP");
        const auto& T=U2Trainer::Get();
        if(!bStop && !Session.ControlId.IsEmpty() && T.Erg){
            if(T.Target>=1 && T.Target<=1800){
                Value=FString::Printf(TEXT("E%d,%d"),T.Target,int32(T.Smooth));
            }
        }
        else if (!bStop && FMath::IsFinite(Percent))
        {
            if(!Session.ControlId.IsEmpty()){
                Percent*=double(FMath::Clamp(T.Difficulty,0,100))*.01;
                if(Percent<0.)Percent*=double(FMath::Clamp(T.Downhill,0,100))*.01;
            }
            // Format tenths explicitly to avoid a locale-dependent decimal comma.
            const int32 Tenths = FMath::RoundToInt32(FMath::Clamp(Percent, -2.0, 16.0) * 10.0);
            const int32 Magnitude = FMath::Abs(Tenths);
            Value = FString::Printf(TEXT("%s%d.%d"), Tenths < 0 ? TEXT("-") : TEXT(""),
                                      Magnitude / 10, Magnitude % 10);
            // Surface marker only. The Windows bridge selects the active
            // bike's own Crr. A plain heartbeat restores the base surface.
            if (bOnGravel) Value += TEXT(",100");
        }
        Send(Socket, BridgePort, Session, Value);
    }
}

void ADrivPawn::ReadDevice(int32 Shift)
{
    if (!Socket)
    {
        return;
    }

    // Only one game socket owns localhost:47639. Forget the peer when a
    // different pawn takes that binding, including across editor sessions.
    static TWeakObjectPtr<ADrivPawn> BridgePawn;
    static int32 ActiveBridgePort = 0;
    if (BridgePawn.Get() != this)
    {
        U2Trainer::Get().ResetLink();
        BridgePawn = this;
        ActiveBridgePort = 0;
    }
    const double Now = FPlatformTime::Seconds();
    if(Now-U2Trainer::Get().At>1.)U2Trainer::Get().ResetLink();
    if (Now-Session.GearReceivedAt>=DrivTelemetry::SampleTimeout) Session.TrainerGear=0;
    if (bLive && Now - LastPacket >= DrivTelemetry::SampleTimeout)
    {
        // Stop before switching ports or accepting new data. Never substitute
        // demo power during a live ride after a Bluetooth interruption.
        DrivTelemetry::SendState(*Socket, ActiveBridgePort, Session, 0.0, true);
        ActiveBridgePort = 0;
        U2Trainer::Get().ResetLink();
        Session.TrainerGear=0;
        bPausedRide = true;
        bDropped = true;
        bLive = false;
        Power = Rpm = Bpm = Speed = 0.0;
    }

    // Drain a bounded number of packets per frame. The socket is non-blocking
    // and bound only to 127.0.0.1. Keep the first bridge's port until timeout.
    uint32 Pending = 0;
    for (int32 N = 0; N < 32 && Socket->HasPendingData(Pending); ++N)
    {
        ISocketSubsystem* Subsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
        if (!Subsystem)
        {
            break;
        }
        TSharedRef<FInternetAddr> From = Subsystem->CreateInternetAddr();
        uint8 Packet[64];
        int32 Count = 0;
        if (!Socket->RecvFrom(Packet, sizeof(Packet), Count, *From, ESocketReceiveFlags::None))
        {
            break;
        }
        if (From->ToString(false) != TEXT("127.0.0.1") || From->GetPort() <= 0 ||
            From->GetPort() == 47639 || (ActiveBridgePort && ActiveBridgePort != From->GetPort()))
        {
            continue;
        }
        if(ActiveBridgePort && Count==58 && U2Trainer::Get().Packet(Packet,Count,Session.ControlId,Now)){
            if(Session.bControlOff && (U2Trainer::Get().Available || U2Trainer::Get().SimAvailable))
                Session.bControlOff=false;
            continue;
        }
        if (ActiveBridgePort && Count==41 && Session.ControlsGrade())
        {
            const int32 Status=DrivTelemetry::Status(Packet, Count, Session.ControlId);
            if (Status==0)
            {
                Session.bControlOff=true;
                Session.TrainerGear=0;
                LastSent=Now-DrivTelemetry::HeartbeatInterval;
                UE_LOG(LogTemp,Display,TEXT("DRIV: Trainer control unavailable, continuing with measurements."));
            }
            else if (Status>0)
            {
                if(bFree && !bPausedRide && RouteLength()-Metres<180. && Session.TrainerGear>0 && Status!=Session.TrainerGear)
                    Roam.Select(*this,Status>Session.TrainerGear?1:-1);
                if (Session.TrainerGear!=Status)
                    UE_LOG(LogTemp,Verbose,TEXT("DRIV: Trainer gear %d."),Status);
                Session.TrainerGear=Status;
                Session.GearReceivedAt=Now;
            }
            continue;
        }
        int32 Fields[3];
        if (!DrivTelemetry::ParseSample(Packet, Count, Fields))
        {
            continue;
        }
        if (!ActiveBridgePort)
        {
            if (IsPhotoTour()) UpdatePhotos(0.f,true);
            if (!bDropped && !bLive && bDataReady && Session.MovingTime<=0.) ResetRide(0.);
            ActiveBridgePort = From->GetPort();
            bPausedRide = true; // Always require a deliberate start when switching to hardware.
            LastSent = Now - DrivTelemetry::HeartbeatInterval;
        }
        LastPacket = Now;
        Power = Fields[0];
        Session.Stream.bHasCadence = Fields[1]>=0;
        Rpm = FMath::Max(0,Fields[1]);
        Bpm = Fields[2];
        bLive = true;
        bDropped = false;
    }

    // An explicit, single shift must not affect the grade heartbeat timer.
    // Recheck state after draining the socket in case an OFF was pending.
    if (Shift!=0 && !U2Trainer::Get().Erg && ActiveBridgePort && bSensorOnly && Session.bReady && Session.ControlsGrade() &&
        bLive && !bDropped && bDataReady && !IsPhotoTour())
    {
        DrivTelemetry::Send(*Socket,ActiveBridgePort,Session,Shift>0?TEXT("UP"):TEXT("DN"));
    }

    // The bridge has its own watchdog. Keep sending STOP during pauses so
    // the loss of one UDP datagram cannot leave simulation mode running.
    if (ActiveBridgePort && Now - LastSent >= DrivTelemetry::HeartbeatInterval)
    {
        // Windows expects the same signed grade used by physics and the HUD.
        // Only direct launches with the separate Python bridge use the old
        // untagged protocol and the in-game difficulty multiplier.
        const bool bLegacy=!bSensorOnly && !Session.IsOpen();
        const bool bControl=bLegacy || (bSensorOnly && Session.bReady && Session.ControlsGrade());
        const bool bStop=!bControl || bPausedRide || Traffic.Stopped() || !bDataReady ||
            !bLive || bDropped || IsPhotoTour();
        DrivTelemetry::SendState(*Socket, ActiveBridgePort, Session, bLegacy?TargetGrade():Grade,
                                 bStop, OnGravel());
        LastSent = Now;
    }
}
