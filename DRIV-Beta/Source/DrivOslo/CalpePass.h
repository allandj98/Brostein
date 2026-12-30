#pragma once
#include "CoreMinimal.h"

// Scenery, never competitors. Route metres and active seconds only. No
// access to the account, paceline, resistance, drafting or timing state.
struct FCalpePass
{
    static constexpr int32 TeamCount=23;
    FRandomStream Dice;
    int32 Team=0,Last=0,Order[TeamCount]={},Index=TeamCount;
    bool Opposite=false;
    double Due=0.,DueTime=0.,Earliest=0.,PreviousTime=0.,PreviousStation=0.;
    double Leader=0.,Pace=0.,Age=0.,Travel=0.,CadenceBias=0.;
    explicit FCalpePass(int32 Seed):Dice(Seed)
    {
        for(int32 I=0;I<TeamCount;++I)Order[I]=I+1;
    }
    void Reset(double Time,double Station)
    {
        Team=0;Opposite=false;
        PreviousTime=Time;
        PreviousStation=Station;
        Due=Station+Dice.RandRange(15,20);
        DueTime=Time+8.;
        Earliest=Time;
    }
    int32 Draw()
    {
        if(Index>=TeamCount){
            for(int32 J=TeamCount-1;J>0;--J)std::swap(Order[J],Order[Dice.RandRange(0,J)]);
            if(Last==Order[0])std::swap(Order[0],Order[Dice.RandRange(1,TeamCount-1)]);
            Index=0;
        }
        Last=Order[Index++];
        return Last;
    }
    static double Ease(double X)
    {
        X=FMath::Clamp(X,0.,1.);
        return X*X*(3.-2.*X);
    }
    double Sign() const {return Opposite?-1.:1.;}
    double Ahead(int32 K) const
    {
        const double Phase=K*1.913+Age*.614;
        return Leader-PreviousStation-Sign()*(2.69*(K/2)+.084*(K%2)-.089*std::sin(Phase));
    }
    // The entire group waits for the last axle to clear the player before
    // returning to the lane. Oncoming pairs never cross the centre line.
    double Lane(int32 K) const
    {
        const double Wave=.028*std::sin(K*1.87+Age*1.66);
        if(Opposite)return -.84-1.06*(K%2)+Wave;
        const double Clear=Ease((Leader-PreviousStation-10.)/16.);
        return -.82+1.06*(K%2)+1.58*Clear+Wave;
    }
    template<class Check>
    bool Update(double Time,double Station,double Length,double Velocity,double Slope,const Check& Clear)
    {
        const double Dt=Time-PreviousTime;
        if(Due==0. || Dt<0. || Dt>3. || Station<PreviousStation-.1 ||
           Station>PreviousStation+36.*Dt+1.){
            Reset(Time,Station);
            return false;
        }
        PreviousTime=Time;
        PreviousStation=Station;
        if(Dt<=0.)return Team!=0;
        if(!Team){
            if(Time<Earliest || (Station<Due && Time<DueTime) || Station+195.>Length ||
               Station<14. || Velocity<.85)return false;
            // After a descent use the opposite lane instead of an impossible
            // sprint. A short bend needn't exclude a whole mountain road.
            const bool Meet=Opposite || Velocity>15. || Slope< -6.;
            Earliest=Time+.45;
            if(!Clear(Meet))return false;
            Opposite=Meet;
            Team=Draw();
            Leader=Station+(Opposite?152.:-9.);
            Age=Travel=0.;
            CadenceBias=Dice.RandRange(-25,25)*.1;
            Pace=Opposite?FMath::Clamp(11.8+.73*Slope,4.2,16.5):Velocity+2.55;
            // Distance for rolling roads, time for long climbs. Delay traffic
            // until this group clears, then allow a gap for normal road life.
            Due=Station+Dice.RandRange(780,1250);
            DueTime=Time+Dice.RandRange(102,148);
        }else{
            const double Cruise=FMath::Clamp(11.8-.73*Sign()*Slope,4.2,16.5);
            const double Target=Opposite?Cruise:FMath::Clamp(Velocity+2.55,Cruise*.88,18.4);
            Pace+=FMath::Clamp(Target-Pace,-2.3*Dt,1.6*Dt);
            Age+=Dt;
            Travel+=Pace*Dt;
            Leader+=Sign()*Pace*Dt;
        }
        if(Leader-Station>175. || Leader-Station< -35. || Leader>Length-9. || Leader<3.){
            Team=0;
            Opposite=!Opposite;
            Earliest=Time+23.;
        }
        return Team!=0;
    }
};
