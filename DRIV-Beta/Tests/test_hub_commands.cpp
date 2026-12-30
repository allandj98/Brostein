// Exercise the shipping lobby's queue methods without Slate or a live service.
#include "CoreMinimal.h"
#define TEXT(x) x
using FString=std::string;

struct Lobby {
    bool RideRemembered=false,PendingRide=false, SkipFilm=false, EnterSent=false, Failed=false;
    bool WaitingForImport=false, AutoFocus=false, Film=false, UseEnglish=false;
    struct { bool Cleared=false; void Empty(){Cleared=true;} } LastFinished;
    FString Error, InFlight;
    bool English() const {return UseEnglish;}
    void Note(const FString& Text,bool Bad){assert(Bad);Error=Text;}
    void StartFilm(bool){Film=true;}

    #include "../../DRIV-UE-Kilde/Hub/HubCommands.inl"

    // A slow service leaves command.json in place until it acknowledges the command.
    void Pump(){
        if(!InFlight.empty() || !Outbox.Num())return;
        InFlight=Outbox[0].Kind;
        Outbox.erase(Outbox.begin());
    }
    void Fill(){
        assert(Send("manual","251"));
        Pump();
        for(int i=0;i<14;++i)assert(Send("equip",std::to_string(i)));
        Pump();
        assert(Outbox.Num()==14 && InFlight=="manual");
    }
};

int main(){
    Lobby menu;
    menu.Fill();
    for(const char* kind:{"ride","preview","join","open","quick","resume","login","guest","note"}){
        menu.Error.clear();
        assert(!menu.Send(kind,"tryvann"));
        assert(!menu.Error.empty() && menu.Outbox.Num()==14);
        assert(!menu.PendingRide && !menu.Film && !menu.SkipFilm && !menu.LastFinished.Cleared);
    }
    menu.InFlight.clear();
    menu.Pump();
    assert(menu.Send("ride","tryvann|gravel"));
    assert(menu.PendingRide && menu.Film && menu.LastFinished.Cleared);
    assert(menu.Outbox.Last().Value=="tryvann|gravel");

    for(bool failed:{false,true}){
        Lobby ride;
        ride.Fill();
        ride.Failed=failed;
        ride.Entered();
        ride.Entered();
        ride.Returned();
        ride.Returned();
        assert(ride.Outbox.Num()==16 && ride.EnterSent && ride.WaitingForImport);
        assert(ride.Outbox[14].Kind=="entered" && ride.Outbox[15].Kind=="returned");
        assert(ride.Outbox[15].Value==(failed?"error":""));
        assert(!ride.CanExit(true) && !ride.Error.empty());
        ride.UseEnglish=true;
        assert(!ride.CanExit(false) && ride.Error.find("Try exiting")!=FString::npos);
        for(int i=0;i<14;++i){
            assert(ride.Outbox[0].Value==std::to_string(i));
            ride.InFlight.clear();
            ride.Pump();
        }
        ride.InFlight.clear();ride.Pump();
        assert(ride.InFlight=="entered");
        ride.InFlight.clear();ride.Pump();
        assert(ride.InFlight=="returned" && !ride.CanExit(true));
        ride.InFlight.clear();
        assert(ride.CanExit(false));
    }
}
