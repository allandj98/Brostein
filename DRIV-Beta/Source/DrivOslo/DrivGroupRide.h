#pragma once
#include "CoreMinimal.h"
#include "DrivCadence.h"

class FSocket;
class ADrivPawn;

// The launcher owns the Internet connection and membership. This separate
// loopback channel carries neither credentials nor trainer control or pulse.
struct FDrivGroupRide
{
    static constexpr int32 MaxPeers=8;
    struct FPeer
    {
        FString Id, Name, Country;
        double WattsPerKg=-1.;
        bool bFriend=false;
        double Station=0., Speed=0., Rpm=0., Watts=0.;
        int32 Sign=1;
        // Local interpolation and animation never feed back into ride totals.
        double Display=0., Phase=.25, Travel=0., Gap=0.;
        FDrivCadence Crank;
        bool Present() const { return !Id.IsEmpty(); }
    };
    FPeer Peers[MaxPeers];
    int32 Online=0, SecondsLeft=-1;
    bool bStarted=false, bHold=false, bAdjusting=false;
    FString Buddy;
    double Spawn=-1., PaceSpeed=0., PaceGap=0., NextTrace=0.;
    int32 SpawnSign=1;
    void Pace(ADrivPawn& P,double Dt);
    bool Place(ADrivPawn& P,double End);
    double Draft=0.; // aerodynamic relief only, never scales input power
    bool Active() const { return Bridge!=nullptr; }
    bool Waiting() const { return Active() && !bStarted; }
    bool Connected() const { return SecondsLeft>=0; }
    bool Open(bool Loop);
    void Close();
    void Update(ADrivPawn& P, double Dt, double End);
private:
    FSocket* Bridge=nullptr;
    FString PrivateRoute;
    int32 Port=0;
    bool bLoop=false, bPrivate5A=false, bCanDraft=false;
    double LastTx=-100., LastRx=-100., Gate=-1.;
    void Clear();
    void Receive(const FString& Text,double Now,double End);
    double Gap(double Delta,double End) const;
};
