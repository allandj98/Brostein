#include "DrivGhost.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

double FDrivTrace::Sample(double Value,bool Inverse) const
{
    if(Points.Num()<2 || Value<=0.)return 0.;
    const int32 X=Inverse?1:0,Y=1-X;
    int32 A=0,B=Points.Num()-1;
    if(Value>=Points[B][X])return Points[B][Y];
    while(B>A+1){
        const int32 M=A+(B-A)/2;
        if(Points[M][X]<Value)A=M;else B=M;
    }
    const double Range=Points[B][X]-Points[A][X];
    return Range>0.?FMath::Lerp(Points[A][Y],Points[B][Y],(Value-Points[A][X])/Range):Points[A][Y];
}

FString FDrivTrace::Encode() const
{
    if(Points.IsEmpty())return TEXT("-");
    FString S;
    S.Reserve(Points.Num()*20);
    for(const FVector2D& P:Points) S.Appendf(TEXT("%.6f,%.5f "),P.X,P.Y);
    return S;
}
bool FDrivTrace::Decode(const FString& Data,double Limit,bool Complete)
{
    Points.Reset();
    if(Data==TEXT("-"))return !Complete;
    const TCHAR* P=*Data;
    while(*P){
        const TCHAR* Next=P;
        auto Decimal=[](TCHAR C){return (C>=TEXT('0') && C<=TEXT('9')) || C==TEXT('.');};
        while(Decimal(*Next))++Next;
        if(Next==P || *Next!=TEXT(',') || Next-P>24)return false;
        const double T=FCString::Atod(P);
        P=++Next;
        while(Decimal(*Next))++Next;
        const double M=FCString::Atod(P);
        if(Next==P || Next-P>24 || (*Next && *Next!=TEXT(' ')) || !(T>=0. && T<=604801. && M>=0. && M<=Limit+.001))return false;
        if(Points.IsEmpty()? (T!=0. || M!=0.) : (T<=Time() || M<Length() || M-Length()>35.01*(T-Time())+.01))return false;
        Points.Emplace(T,M);
        P=Next;while(*P==TEXT(' '))++P;
    }
    return !Points.IsEmpty() && (!Complete || (Time()>0. && FMath::Abs(Length()-Limit)<.001));
}

void FDrivGhost::Init(const FString& File,const TCHAR* Cmd,bool Trainer,bool Gravel,double From,double To)
{
    Start=From;End=To;IsClimb=From>0.;Ranked=Trainer;
    if(File.IsEmpty() || To<=From)return;
    FParse::Value(Cmd,TEXT("DrivGhost="),Mode);
    FParse::Value(Cmd,TEXT("DrivGhostWatts="),Watts);
    Mode=FMath::Clamp(Mode,0,5);Watts=FMath::Clamp(Watts,1,1800);
    FString Id,Suffix;
    if(!FPaths::GetCleanFilename(File).Split(TEXT("_"),&Id,&Suffix,ESearchCase::CaseSensitive,ESearchDir::FromEnd))return;
    Base=FPaths::GetPath(File)/TEXT("GhostRider")/(Id+FString::Printf(TEXT("-%d-%d-%d-%d"),int32(From),int32(To),int32(Trainer),int32(Gravel)));
    auto Read=[this](FDrivTrace& T,const TCHAR* Key){
        const FString Name=Base+Key;
        FString Data;
        const int64 Bytes=IFileManager::Get().FileSize(*Name);
        if(Bytes>0 && Bytes<40000000 && FFileHelper::LoadFileToString(Data,*Name) && !T.Decode(Data,End-Start))T.Points.Reset();
    };
    if(Ranked)Read(Personal,TEXT(".pb"));
    Read(LastRide,TEXT(".last"));
}

void FDrivGhost::MakePace(const FDrivBikePhysics& Bike,double Mass,TFunctionRef<double(double)> Height,
    TFunctionRef<double(double)> Bend,TFunctionRef<bool(double)> Gravel)
{
    if(Mode!=5 || !Pace.Points.IsEmpty() || End<=Start)return;
    // Solo rider in calm air. Sample the course ahead so both time and
    // distance gaps are available even if the human rider is in front.
    const double M=Mass+Bike.Kg;
    double T=0.,S=Start,V=0.;
    Pace.Points.Emplace(0.,0.);
    while(S<End && T<604800. && Pace.Points.Num()<400000){
        const double A=FMath::Max(Start,S-9.),B=FMath::Min(End,S+9.);
        const double Slope=(Height(B)-Height(A))/(B-A);
        const double Force=Bike.Resistance(M,Slope,V,Gravel(S));
        const double StepTime=.25;
        const double Free=V-StepTime*Force/(M+1.6);
        const double DriveV=V<1.25?.5*(Free+FMath::Sqrt(Free*Free+4.*StepTime*.972*Watts/(M+1.6))):V;
        double Accel=(.972*Watts/FMath::Max(.001,DriveV)-Force)/(M+1.6);
        if(V>4.)for(double Look=0.;Look<=80. && S+Look<End;Look+=8.){
            const double K=FMath::Abs(Bend(S+Look));
            if(K>.007)Accel=FMath::Min(Accel,3.*(FMath::Sqrt(3.8/K+3.995*Look)-V));
        }
        V=FMath::Clamp(V+StepTime*FMath::Clamp(Accel,-5.2,3.5),.001,24.);
        const double Dt=FMath::Min(StepTime,(End-S)/V);
        S=Dt<StepTime?End:S+Dt*V;T+=Dt;
        if(S>=End || T-Pace.Time()>=.499)Pace.Points.Emplace(T,S-Start);
    }
    if(S<End)Pace.Points.Reset();
}

const FDrivTrace* FDrivGhost::Rival() const
{
    switch(Mode){
        case 1:return &Personal;
        case 2:return &LastRide;
        case 3:return &Previous;
        case 4:return &First;
        case 5:return &Pace;
        default:return nullptr;
    }
}

FString FDrivGhost::Label() const
{
    if(Mode==0)return FString();
    FString Name;
    switch(Mode){
        case 1:Name=TEXT("Personlig rekord");break;
        case 2:Name=TEXT("Forrige tur");break;
        case 3:Name=PreviousId?FString::Printf(TEXT("Forrige · drag %d"),PreviousId):FString(TEXT("Forrige drag"));break;
        case 4:Name=FirstId?FString::Printf(TEXT("Første · drag %d"),FirstId):FString(TEXT("Første drag"));break;
        case 5:Name=FString::Printf(TEXT("Fartsholder · %d W"),Watts);break;
        default:return FString();
    }
    if(!Running && IsClimb)return Name+TEXT(" · ved bakkestart");
    if(!Active && Mode<=2)return Name+TEXT(" · mangler spor");
    if(!Active && (Mode==3 || Mode==4))return Name+TEXT(" · tar opp");
    return Name;
}

void FDrivGhost::Compare(double Distance)
{
    const FDrivTrace* R=Rival();
    Active=Running && R && R->Points.Num()>=2;
    if(!Active)return;
    const double Target=R->Sample(Time,false);
    Station=Start+Target;
    AheadMetres=Distance-Target;
    AheadSeconds=R->Sample(Distance,true)-Time;
}

void FDrivGhost::Reset(FDrivRideStream& Stream)
{
    Running=Active=false;ResultUntil=0.;Time=Energy=0.;
    Current.Points.Reset();
    if(Stream.Interval){Stream.Row();Stream.Interval=0;++Stream.Block;}
}

void FDrivGhost::Step(FDrivRideStream& Stream,const FString& File,double From,double To,double Dt,
    double WattsNow,int32 Lap,bool Back,bool Finish,double Moving,double Metres,double Up,double Kcal)
{
    if(Dt<=0.)return;
    const double OldM=Stream.Metres,OldH=Stream.Up,OldK=Stream.Kcal;
    auto Emit=[&](double Fraction,bool Seal){
        if(Fraction<=0.)return;
        Stream.Step(File,Fraction>=1.?Moving:Moving-Dt*(1.-Fraction),
            FMath::Lerp(OldM,Metres,Fraction),FMath::Lerp(OldH,Up,Fraction),FMath::Lerp(OldK,Kcal,Fraction),WattsNow,Lap,Seal);
    };
    if(Back || End<=Start || From>=End || (IsClimb && To<=Start) || To<From){
        Emit(1.,Finish);return;
    }
    double A=0.;
    if(!Running){
        if(From>Start+1.5){Emit(1.,Finish);return;}
        if(From<Start && To>From) A=FMath::Clamp((Start-From)/(To-From),0.,1.);
        Emit(A,true);
        Stream.Row();++EffortId;if(Stream.U2Kind<0)Stream.Interval=EffortId;
        Current.Points.Reset();Current.Points.Emplace(0.,0.);
        Running=true;Time=Energy=RoadMetres=0.;
    }
    const bool Done=To>=End;
    const double B=Done && To>From?FMath::Clamp((End-From)/(To-From),A,1.):1.;
    const double Count=Dt*(B-A),Distance=FMath::Clamp(To-Start,0.,End-Start);
    Time+=Count;Energy+=WattsNow*Count;
    // The replay uses route stations. The diary, FIT and finish card use the same lane odometer.
    RoadMetres+=(Metres-OldM)*(B-A);
    if(Time-Current.Time()>=.5 || Done){
        if(Done && Current.Points.Num()>1 && Time-Current.Time()<.000002)Current.Points.Pop();
        Current.Points.Emplace(Time,Distance);
    }
    Compare(Distance);
    Stream.EndAt=Done && Stream.U2Kind<0?Moving-Dt*(1.-B):-1.;
    Emit(B,Done||Finish);Stream.EndAt=-1.;
    if(!Done)return;
    ResultTime=Time;ResultMetres=RoadMetres;ResultWatts=Energy/FMath::Max(Time,.000001);
    ResultNumber=EffortId;HasGap=Active;ResultGap=Active?AheadSeconds:0.;
    ResultUntil=FPlatformTime::Seconds()+11.;
    if(!FirstId){First=Current;FirstId=EffortId;}
    if(Fastest.Points.IsEmpty() || Time<Fastest.Time())Fastest=Current;
    Previous=MoveTemp(Current);PreviousId=EffortId;
    SaveNow=true;Running=Active=false;
    if(Stream.U2Kind<0)Stream.Interval=0;
    if(B<1.)Emit(1.,Finish);
}

bool FDrivGhost::Commit()
{
    if(Base.IsEmpty() || Previous.Points.IsEmpty())return true;
    auto Save=[this](const FDrivTrace& Trace,const TCHAR* Extension){
        const FString Dest=Base+Extension, Temp=Dest+TEXT(".tmp");
        return FFileHelper::SaveStringToFile(Trace.Encode(),*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
            && IFileManager::Get().Move(*Dest,*Temp,true);
    };
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Base),true);
    const bool Last=Save(Previous,TEXT(".last"));
    if(!Ranked)return Last;
    return (Personal.Time()>0. && Personal.Time()<=Fastest.Time() ? true : Save(Fastest,TEXT(".pb"))) && Last;
}

FString FDrivGhost::Snapshot() const
{
    return FString::Printf(TEXT("%d|%d|%d|%d|%.9f|%.6f|%d|%d|%.9f\n"),EffortId,FirstId,PreviousId,int32(Running),Time,Energy,Mode,Watts,RoadMetres)
        +First.Encode()+TEXT("\n")+Previous.Encode()+TEXT("\n")+Fastest.Encode()+TEXT("\n")+Current.Encode()+TEXT("\n");
}
bool FDrivGhost::Restore(const TArray<FString>& Lines,int32 Offset)
{
    if(Lines.Num()<Offset+5)return false;
    TArray<FString> H;
    const int32 Fields=Lines[Offset].ParseIntoArray(H,TEXT("|"),false);
    if(Fields!=8 && Fields!=9)return false;
    EffortId=FCString::Atoi(*H[0]);FirstId=FCString::Atoi(*H[1]);PreviousId=FCString::Atoi(*H[2]);
    Running=H[3]==TEXT("1");Time=FCString::Atod(*H[4]);Energy=FCString::Atod(*H[5]);
    Mode=FMath::Clamp(FCString::Atoi(*H[6]),0,5);Watts=FMath::Clamp(FCString::Atoi(*H[7]),1,1800);
    RoadMetres=Fields==9?FCString::Atod(*H[8]):0.;
    const bool Valid=RoadMetres>=0. && RoadMetres<2.5e7 && EffortId>=0 && EffortId<100000 && Time>=0. && Time<604801. && Energy>=0. && Energy<2.e9 &&
        First.Decode(Lines[Offset+1],End-Start,FirstId!=0) && Previous.Decode(Lines[Offset+2],End-Start,PreviousId!=0)
        && Fastest.Decode(Lines[Offset+3],End-Start,PreviousId!=0) && Current.Decode(Lines[Offset+4],End-Start,false)
        && (!Running || (!Current.Points.IsEmpty() && Current.Time()<=Time+.001));
    if(Valid && Running && Fields==8)RoadMetres=Current.Length();
    return Valid;
}