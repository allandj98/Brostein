#pragma once
#include "U2Plan.h"
#include "U2Metrics.h"
#include "U2Trainer.h"

// One local rider, one game thread. The program survives world transitions
// in the library. Each new ride replaces the running copy, never the template.
namespace U2 {
struct FCourseGates {
    double Foot=0.,Summit=0.,Turn=0.,End=0.;
    bool SeparateDescent=false;
};
struct FCoach {
    FLive Live;
    FPlan Plan;
    FCourseGates Course;
    int32 Index=0, FTP=350, Intensity=100, Trim=0, Extension=0, Goal=-1;
    double Age=0., Metres=0., Energy=0., Beats=0., HeartTime=0., LastWork=-1., Fraction=0.;
    double Total=0., Done=0., Credit=0., SegmentStart=0., Remain=0., PrevPosition=0.;
    bool Manual=false, Begun=false, DescentTurn=false, Arrived=false, AllowErg=true;
    bool PresetErg=false;
    int32 PresetWatts=250;
    void RestorePreset()const{
        if(!Structured())return;
        auto& T=U2Trainer::Get();
        T.Target=PresetWatts; T.Erg=PresetErg;
    }
    double Slice(double Max)const{
        if(!Active() || Step().Unit!=0)return Max;
        const double Left=Step().Length+Extension-Age;
        return Left>1.e-7?FMath::Min(Left,Max):Max;
    }
    bool Active()const{return Plan.Steps.IsValidIndex(Index);}
    bool Structured()const{return !Plan.Steps.IsEmpty();}
    bool DoneAll()const{return Structured() && !Active();}
    const FStep& Step()const{return Plan.Steps[Index];}
    double Percent()const{return Total>0.?FMath::Clamp(100.*(Credit+(Active()?Fraction*Step().EstimateSec():0.))/Total,0.,100.):0.;}
    bool Repeat()const{
        if(!Active())return false;
        for(int32 I=Index;I<Plan.Steps.Num();++I){
            if(Plan.Steps[I].Unit==3)return true;
            if(Plan.Steps[I].Unit==5)return false;
        }
        return false;
    }
    int32 Watts(int32 Raw)const{return FMath::Clamp(FMath::RoundToInt(double(Raw)*Intensity*.01)+Trim,1,1800);}
    void Recount(){
        Total=0.;
        for(const auto& S:Plan.Steps)Total+=S.EstimateSec();
    }
    void Target(){
        auto& T=U2Trainer::Get();
        if(!Active()){Goal=T.Erg?T.Target:-1;return;}
        Goal=Step().Kind==5?(T.Erg?T.Target:-1):Watts(Step().Target(FTP,Fraction));
        if(T.Erg && Goal>0)T.Target=Goal;
    }
    void Shift(int32 Amount){
        auto& T=U2Trainer::Get();
        if(!T.Erg)return;
        const int32 NewTarget=FMath::Clamp(T.Target+Amount,1,1800);
        if(Active() && Step().Kind!=5)Trim+=NewTarget-T.Target;
        T.Target=NewTarget;Target();
    }
    void ChangeMode(){
        auto& T=U2Trainer::Get();
        T.Erg=!T.Erg;
        if(Active())AllowErg=T.Erg;
        Target();
    }
    void Enter(double Position){
        Trim=Extension=0;
        Age=Metres=Energy=Beats=HeartTime=Fraction=Remain=0.;
        Arrived=DescentTurn=false;
        SegmentStart=PrevPosition=Position;
        auto& T=U2Trainer::Get();
        if(DoneAll())T.Target=PresetWatts;
        T.Erg=Active() && Step().Erg && AllowErg;
        Target();
    }
    void Start(double Kg,bool Test,FCourseGates Gates,bool Resumed){
        *this=FCoach();
        PresetWatts=U2Trainer::Get().Target;PresetErg=U2Trainer::Get().Erg;
        Manual=Test;Course=Gates;
        Live.Init(ProfileDir(),Kg);
        FTP=Ftp();
        if(!Resumed && Selected().Valid())Plan=Selected();
        Recount();
        if(Active())Enter(0.);
        else Target();
    }
    // Called only for moving physics ticks, never for menu, pause or packet loss.
    template<class TStream>
    void Stamp(TStream& R) const {
        if(!Structured())return;
        R.Interval=Active()?Index+1:0;
        R.U2Target=Goal;
        R.U2Kind=Active()?Step().Kind:-1;
        R.U2Progress=Percent();
    }
    template<class TStream>
    void Advance(TStream& R,double Position,bool Skip){
        if(!Active())return;
        const double Weight=Step().EstimateSec();
        if(Step().Kind==1 && Age>0.)LastWork=Energy/Age;
        Done+=Weight;
        Credit+=Weight*(Skip?Fraction:1.);
        R.U2Progress=PercentPending();
        R.Row();
        ++Index;
        Enter(Position);
        Stamp(R);
        if(DoneAll() && !Manual && Percent()>=99.999)Completed(Plan.Id);
    }
    double PercentPending()const{return Total>0.?100.*Credit/Total:0.;}
    void Extend(){
        if(Active() && Extension<3600)Extension+=30;
    }
    // Segment gates use route stations, distance efforts use actual lane metres.
    // A different return lane may rebase the station at the roundabout.
    bool Tick(double Dt,double Travel,double From,double To,bool Back,bool AtEnd,
              double W,double Hr,double Cad){
        Live.Step(Dt,W,Hr,Cad);
        if(!Active())return false;
        Age+=Dt;Metres+=Travel;Energy+=Dt*W;
        if(Hr>0.){Beats+=Dt*Hr;HeartTime+=Dt;}
        const auto& S=Step();
        bool Hit=false;
        if(S.Unit==0){
            Remain=FMath::Max(0.,S.Length+Extension-Age);
            Fraction=1.-Remain/(S.Length+Extension);
            return Remain<=1.e-7;
        }
        if(!Arrived){
            double Span=1.;
            if(S.Unit==1){Span=S.Length;Remain=Span-Metres;Hit=Remain<=0.;}
            if(S.Unit==2 || S.Unit==3){
                const double Gate=S.Unit==2?Course.Foot:Course.Summit;
                Span=Gate-SegmentStart;
                Remain=Gate-To;
                Hit=!Back && (To>=Gate || (AtEnd && Gate==Course.End));
                if(Back){Remain=FMath::Abs(To-Course.Foot)+Gate-Course.Foot;Span=FMath::Max(Span,Remain);}
            }
            if(S.Unit==4){
                if(Course.SeparateDescent){
                    if(From>To+50. || PrevPosition>To+50.)DescentTurn=true;
                    Span=Course.Turn-Course.Summit;
                    Remain=DescentTurn?Course.Foot-To:Course.Turn-To;
                    Hit=DescentTurn && To>=Course.Foot;
                }else{
                    Span=Course.Summit-Course.Foot;
                    Remain=Back?To-Course.Foot:2.*Course.End-To-Course.Foot;
                    Hit=(Back && To<=Course.Foot) || (AtEnd && To<From);
                }
            }
            if(S.Unit==5){
                Span=Back?SegmentStart:Course.End-SegmentStart;
                Remain=Back?To:Course.End-To;
                Hit=AtEnd || Remain<=0.;
            }
            PrevPosition=To;
            Fraction=FMath::Clamp(1.-FMath::Max(0.,Remain)/FMath::Max(1.,Span),0.,.99999);
            if(!Hit)return false;
            if(!Extension){Fraction=1.;return true;}
            Arrived=true;Remain=Extension;
        }else Remain-=Dt;
        if(Remain<=0.)Fraction=1.;
        return Remain<=0.;
    }
    FString Save()const{
        auto& T=U2Trainer::Get();
        FString Line=FString::Printf(TEXT("PLAN2|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"),Index,FTP,Intensity,Trim,Extension,
            int32(DescentTurn),int32(Arrived),int32(T.Erg),T.Target,int32(AllowErg),int32(Begun));
        for(double V:{Age,Metres,Energy,Beats,HeartTime,LastWork,Fraction,Done,Credit,SegmentStart,Remain,PrevPosition})
            Line.Appendf(TEXT("|%.9f"),V);
        Line.ReplaceCharInline(TEXT(','),TEXT('.'));
        return Line+TEXT("|")+(Structured()?Encode(Plan):TEXT("-"))+TEXT("\n");
    }
    bool Resume(const TArray<FString>& Lines,const FString& Stream){
        if(Lines.Num()<=7){Live.Restore(Stream);return true;}
        TArray<FString> A;
        if(Lines[7].ParseIntoArray(A,TEXT("|"),false)!=25 || A[0]!=TEXT("PLAN2"))return false;
        if(A[24]!=TEXT("-") && (!Decode(A[24],Plan) || !Plan.Valid()))return false;
        Recount();
        auto N=[&](int32 J){return FCString::Atod(*A[J]);};
        for(int32 J=1;J<=23;++J)if(!FMath::IsFinite(N(J)) || FMath::Abs(N(J))>2.e9)return false;
        Index=int32(N(1));FTP=int32(N(2));Intensity=int32(N(3));Trim=int32(N(4));Extension=int32(N(5));
        DescentTurn=N(6)!=0.;Arrived=N(7)!=0.;AllowErg=N(10)!=0.;Begun=N(11)!=0.;
        if(Index<0 || Index>Plan.Steps.Num() || FTP<1 || FTP>2000 || Intensity<50 || Intensity>150 ||
           FMath::Abs(Trim)>5000 || Extension<0 || Extension>3600 || N(9)<1 || N(9)>1800)return false;
        int32 J=12;
        for(double* V:{&Age,&Metres,&Energy,&Beats,&HeartTime,&LastWork,&Fraction,&Done,&Credit,&SegmentStart,&Remain,&PrevPosition})
            *V=N(J++);
        if(Age<0. || Metres<0. || Fraction<0. || Fraction>1. || Credit<0. || Credit>Total)return false;
        auto& T=U2Trainer::Get();
        Live.Cfg.Ftp=FTP; Live.Cfg.Defaults();Live.Restore(Stream);
        T.Erg=N(8)!=0.;T.Target=int32(N(9));Target();
        return true;
    }
};
inline FCoach& Coach(){static FCoach C;return C;}
// Transient trainer guide. Never serialized into a saved ride.
inline double& TrainerGuideUntil(){static double Expiry=0.;return Expiry;}
}