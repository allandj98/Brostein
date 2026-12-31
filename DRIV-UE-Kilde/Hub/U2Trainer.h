#pragma once
#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"

// Shared on the game thread between the lobby, the Norway world and Kongsveien.
// Watts are a request. Applied is populated only by an acknowledged bridge reply.
namespace U2Trainer {
enum EAction : int32 { Plus, Minus, Confirm, Back, Camera, Display, Up, Down, Left, Right,
                       Pause, Stop, Repeat, Next, Toggle, None };
inline const TCHAR* ActionName(int32 A){
    static const TCHAR* Names[]={TEXT("Gir / watt +"),TEXT("Gir / watt −"),TEXT("Bekreft"),TEXT("Tilbake"),
        TEXT("Kamera"),TEXT("Skjermvisning"),TEXT("Opp"),TEXT("Ned"),TEXT("Venstre"),TEXT("Høyre"),
        TEXT("Pause"),TEXT("Pissestopp"),TEXT("Ett drag til"),TEXT("Neste intervall"),TEXT("SIM / ERG"),TEXT("Ingen")};
    return Names[FMath::Clamp(A,0,int32(None))];
}
inline const TCHAR* ButtonName(int32 N){
    static const TCHAR* Names[]={TEXT("Venstre"),TEXT("Opp"),TEXT("Høyre"),TEXT("Ned"),TEXT("A"),TEXT("B"),TEXT("Y"),TEXT("Z"),
        TEXT("V øvre"),TEXT("V midtre"),TEXT("V nedre"),TEXT("V strøm"),TEXT("H øvre"),TEXT("H midtre"),TEXT("H nedre"),
        TEXT("Knapp 16"),TEXT("H strøm"),TEXT("Knapp 18")};
    return N>=0 && N<18 ? Names[N]:TEXT("—");
}
struct Settings {
    int32 Target=250,Step=5,Difficulty=100,Downhill=100,Applied=0;
    bool Erg=false,Smooth=true,Relief=false,Available=false,SimAvailable=false,Bars=false;
    // Raw active-high bit positions after SF2 protobuf varint decoding.
    int32 Binding[18]={Left,Up,Right,Down,Confirm,Back,Camera,Display,
        Minus,Stop,Pause,None,Plus,Next,Repeat,None,None,None};
    int32 Sequence=-1;
    uint32 Held=0,Pending=0;
    double At=-100.,LastInput=-100.,RepeatAt=0.,PressAt=0.;
    FString Name(int32 A) const {
        for(int32 N=0;N<18;++N)if(Binding[N]==A)return ButtonName(N);
        return TEXT("—");
    }
    void ResetInput(){
        Pending=Held=0;At=LastInput=-100.;Sequence=-1;RepeatAt=PressAt=0.;
    }
    void ResetLink(){
        ResetInput();Applied=0;Relief=Available=SimAvailable=Bars=false;
    }
    void Feed(uint32 Raw,uint32 Edges,double Now,bool InRide=false){
        if(Now-LastInput>.40)Pending=0;
        uint32 HoldMask=0,TapMask=0;
        for(int32 N=0;N<18;++N){
            const int32 A=Binding[N];
            if(A<0 || A>=None)continue;
            if(Raw&(1u<<N))HoldMask|=1u<<A;
            if(Edges&(1u<<N))TapMask|=1u<<A;
        }
        const uint32 Both=(1u<<Plus)|(1u<<Minus);
        if(((HoldMask|TapMask)&Both)==Both){
            HoldMask&=~Both;TapMask&=~Both;Pending&=~Both;
        }
        // Faster shifts only on the road. Use the normal cadence when
        // adjusting an ERG target or navigating the menu. Never catch up
        // with a burst of shifts after a stalled frame or a missing packet.
        const bool QuickShift=InRide && !Erg;
        if((Held&Both)!=(HoldMask&Both) || (TapMask&Both)){
            RepeatAt=Now+(QuickShift ? .31 : .52);PressAt=Now;
        }
        if((HoldMask&Both) && Now>=RepeatAt && Now-PressAt<=8.){
            TapMask|=(HoldMask&Both);RepeatAt=Now+(QuickShift ? .13 : .18);
        }
        if(TapMask){LastInput=Now;Pending|=TapMask;}
        Held=HoldMask;At=Now;
    }
    bool Take(int32 A){
        if(A<0 || A>=None || !(Pending&(1u<<A)))return false;
        Pending&=~(1u<<A);
        return FPlatformTime::Seconds()-LastInput<=.40;
    }
    // Replies carry their own sequence. Dropped/stale replies cannot refresh
    // the measurement watchdog or re-arm a held key after a disconnect.
    bool Packet(const uint8* Bytes,int32 Count,const FString& Id,double Now){
        if(Count!=58 || Id.Len()!=32 || FMemory::Memcmp(Bytes,"DRIV,",5) || Bytes[37]!=',' || Bytes[38]!='U')return false;
        for(int32 N=0;N<32;++N)if(Id[N]!=TCHAR(Bytes[N+5]))return false;
        int32 Index=39;
        auto Number=[&](int32 Digits){
            int32 Out=0;
            for(int32 N=0;N<Digits;++N){
                int32 C=Bytes[Index++];
                Out=(Out<<4)+(C>='0' && C<='9'?C-'0':C-'A'+10);
            }
            return Out;
        };
        for(int32 N=39;N<Count;++N){
            if(!((Bytes[N]>='0' && Bytes[N]<='9')||(Bytes[N]>='A' && Bytes[N]<='F')))return false;
        }
        const int32 Raw=Number(5),Taps=Number(5),W=Number(4),Flags=Number(1),Id16=Number(4);
        if(W>1800 || Raw>=262144 || Taps>=262144)return false;
        const int32 Difference=(Id16-Sequence)&65535;
        if(Sequence>=0 && Now-At<1. && (Difference==0 || Difference>32767))return true;
        Sequence=Id16;Available=(Flags&1)!=0;Relief=(Flags&2)!=0;
        SimAvailable=(Flags&4)!=0;Bars=(Flags&8)!=0;Applied=Available?W:0;
        if(!Bars)Pending=0;
        Feed(Bars?Raw:0,Bars?Taps:0,Now,true);
        return true;
    }
};
inline Settings& Get(){static Settings Value;return Value;}
}
