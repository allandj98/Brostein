#pragma once

// Parcent to Coll de Rates. Gate distances are route stations, not odometer readings.
// Bump the course revision everywhere if the centreline or either gate changes.
struct FCalpeRates
{
    static constexpr int Start=29726, Finish=36226;
    static constexpr int MaxMs=604800000;
    static constexpr bool Valid(int Ms) {return Ms>=(Finish-Start)*1000/35 && Ms<=MaxMs;}
    double Elapsed=0., Joules=0., Previous=0., Entry=0.;
    bool Running=false, Done=false, Qualified=false;
    int BestMs=0;
    double BestStart=0.,BestEnd=0.,BestRoad=0.;
    bool Interrupted=false;
    void Stop(){if(Running)Qualified=false;}
    void Reset(bool Jump)
    {
        Elapsed=Joules=Previous=Entry=0.;
        Running=Done=Qualified=false;
        Interrupted|=Jump;
    }
    int Milliseconds() const {return Elapsed>0. && Elapsed<=604800.?int(Elapsed*1000.+.5):0;}
    // Stop and invalidate on every discontinuity. Idle seconds while still
    // unpaused count in full. Interpolate both gates inside the physics step.
    bool Advance(double From,double To,double Dt,double Power,double Before,bool SensorOK)
    {
        if(Done || To<=Start)return false;
        if(!(Dt>0. && Dt<=.1 && To>=From && To-From<=35.*Dt+1.e-5 &&
             Power>=0. && Power<=3500.) || (Running && From!=Previous)){
            Reset(true);return false;
        }
        double Count=Dt;
        if(!Running){
            if(From>Start || To==From)return false;
            Running=true;
            double Padding=Dt*(Start-From)/(To-From);
            Count-=Padding;
            Entry=Before+Padding;
            Qualified=!Interrupted;
        }
        Previous=To;
        Qualified=Qualified && SensorOK;
        if(To>=Finish && To>From){
            Count-=Dt*(To-Finish)/(To-From);
            Running=false;Done=true;
        }
        Elapsed+=Count;
        Joules+=Count*Power;
        if(!Done)return false;
        Qualified=Qualified && Joules>0. && Valid(Milliseconds());
        return true;
    }
    // The independent diary split must agree. Only the fastest qualified
    // attempt may be submitted, even if a ride contains several full laps.
    void Confirm(double Recorded,double Road)
    {
        Qualified=Done && Qualified && Road>(Finish-Start)*.95 && Road<(Finish-Start)*1.05 && Recorded>Elapsed-.0001 && Recorded<Elapsed+.0001;
        if(Qualified && (!BestMs || Milliseconds()<BestMs)){
            BestMs=Milliseconds(); BestStart=Entry; BestEnd=Entry+Recorded; BestRoad=Road;
        }
    }
};
