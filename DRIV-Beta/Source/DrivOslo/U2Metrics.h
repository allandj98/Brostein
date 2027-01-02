#pragma once
#include <cmath>
#ifndef DRIV_METRICS_TEST
#include "CoreMinimal.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#endif

namespace U2 {
    // Inclusive ceilings. Anything below the first ceiling, including coasting,
    // counts in zone one. A missing channel never contributes to a time sum.
    struct FPhysiology {
        int Ftp=350,MaxHR=190,Rest=50,Threshold=165;
        int Power[6]={},Heart[4]={};
        int View=1,Custom[6]={1,6,7,9,12,15};
        bool OwnPower=false,OwnHeart=false;
        FPhysiology(){Defaults();}
        void Defaults(){
            constexpr int watts[]={55,75,90,105,120,150},pulse[]={72,82,87,92};
            if(!OwnPower)for(int i=0;i<6;i++)Power[i]=Ftp*watts[i]/100;
            if(!OwnHeart)for(int i=0;i<4;i++)Heart[i]=MaxHR*pulse[i]/100;
        }
        int Zone(double value,bool hr=false)const{
            int i=0;
            while(i<(hr?4:6) && value>(hr?Heart[i]:Power[i]))i++;
            return i;
        }
        bool Valid()const{
            if(Ftp<50||Ftp>700||MaxHR<100||MaxHR>250||Rest<20||Rest>=Threshold||Threshold>=MaxHR||View<0||View>4)return false;
            for(int i=0;i<6;++i)if(Power[i]<(i?Power[i-1]+1:1)||Power[i]>4999||Custom[i]<0||Custom[i]>19)return false;
            for(int i=0;i<4;++i)if(Heart[i]<(i?Heart[i-1]+1:1)||Heart[i]>=MaxHR)return false;
            return true;
        }
    };
    struct FChannel {
        double Time=0.,Sum=0.,Current=-1.;
        void Add(double dt,double value){
            Current=value;
            if(value>=0.){Time+=dt;Sum+=dt*value;}
        }
        double Avg()const{return Time>0.?Sum/Time:-1.;}
    };
    struct FTelemetry {
        FPhysiology Cfg;
        FChannel Power,Heart,Cadence;
        double Kg=0.,WattsZone[7]={},HeartZone[5]={};
        double Samples[30]={},Fourth=0.,Part=0.,Energy=0.;
        int Used=0,Windows=0,View=1;
        void Pause(){Used=0;Part=Energy=0.;Power.Current=Heart.Current=Cadence.Current=-1.;}
        void NextView(){View=(View+1)%5;}
        // Last N completed active seconds. No zero-padding on start or resume.
        double Mean(int count)const{
            if(count<1||count>30||Used<count)return -1.;
            double sum=0.;
            for(int i=1;i<=count;i++)sum+=Samples[(Used-i)%30];
            return sum/count;
        }
        double NP()const{return Windows?std::sqrt(std::sqrt(Fourth/Windows)):-1.;}
        double IFactor()const{return Windows?NP()/Cfg.Ftp:-1.;}
        double TSS()const{return Windows?Power.Time*IFactor()*IFactor()/36.:-1.;}
        void Step(double dt,double watts,double bpm,double rpm){
            if(!(dt>0. && dt<=3600.))return;
            if(!(watts>=0. && watts<=5000.))watts=-1.;
            if(!(bpm>0. && bpm<=255.))bpm=-1.;
            if(!(rpm>=0. && rpm<=300.))rpm=-1.;
            if(watts<0.)Pause();
            Power.Add(dt,watts);Heart.Add(dt,bpm);Cadence.Add(dt,rpm);
            if(bpm>0.)HeartZone[Cfg.Zone(bpm,true)]+=dt;
            if(watts<0.)return;
            WattsZone[Cfg.Zone(watts)]+=dt;
            while(dt>1.e-10){
                const double slice=dt<1.-Part?dt:1.-Part;
                Part+=slice;Energy+=slice*watts;dt-=slice;
                if(Part<1.-1.e-9)continue;
                Samples[Used%30]=Energy;
                Used++;Part=Energy=0.;
                if(Used>=30){
                    const double m=Mean(30);
                    Fourth+=m*m*m*m;++Windows;
                }
            }
        }
        double Value(int metric)const{
            switch(metric){
                case 0:return Power.Current;
                case 1:return Mean(3);
                case 2:return Mean(5);
                case 3:return Mean(10);
                case 4:return Mean(30);
                case 5:return Power.Current>=0.&&Kg>0.?Power.Current/Kg:-1.;
                case 6:return Power.Avg();
                case 7:return NP();
                case 8:return IFactor();
                case 9:return TSS();
                case 10:return Heart.Current;
                case 11:return Heart.Avg();
                case 12:return Heart.Current>0.?Heart.Current*100./Cfg.MaxHR:-1.;
                case 13:return Cadence.Current;
                case 14:return Cadence.Avg();
                case 15:return Power.Time>0.?Power.Sum/1000.:-1.;
                case 16:return Power.Time>0.?Power.Sum/(4184.*.24):-1.;
                case 17:return Power.Current>=0.?Cfg.Zone(Power.Current)+1:-1.;
                case 18:return Heart.Current>0.?Cfg.Zone(Heart.Current,true)+1:-1.;
                case 19:return Power.Avg()>=0.&&Kg>0.?Power.Avg()/Kg:-1.;
                default:return -1.;
            }
        }
    };
#ifndef DRIV_METRICS_TEST
    inline FString& ProfileDir(){static FString Path;return Path;}
    inline FPhysiology& Settings(){static FPhysiology Config;return Config;}
    inline int Ftp(){return Settings().Ftp;}
    inline int Zone(int Watts){return Settings().Zone(Watts);}
    inline FLinearColor Tint(int Index){
        static const FColor Colors[]={FColor(162,182,202),FColor(102,186,255),FColor(99,227,186),
            FColor(254,211,99),FColor(255,158,85),FColor(255,107,141),FColor(219,155,255)};
        return FLinearColor::FromSRGBColor(Colors[FMath::Clamp(Index,0,6)]);
    }
    inline FLinearColor ZoneColor(int Watts){return Tint(Zone(Watts));}
    inline const TCHAR* Views(int Id){
        static const TCHAR* const Names[]={TEXT("Minimalistisk"),TEXT("Standard"),TEXT("Intervall"),TEXT("Avansert"),TEXT("Egendefinert")};
        return Names[FMath::Clamp(Id,0,4)];
    }
    inline const TCHAR* Caption(int Index,bool En=false){
        static const TCHAR* const Labels[]={TEXT("Watts"),TEXT("3 s W"),TEXT("5 s W"),TEXT("10 s W"),TEXT("30 s W"),TEXT("W/kg"),TEXT("Avg W"),
            TEXT("NP · W"),TEXT("IF"),TEXT("TSS"),TEXT("HR"),TEXT("Avg HR"),TEXT("% max HR"),TEXT("RPM"),TEXT("Avg RPM"),
            TEXT("Work · kJ"),TEXT("Est. kcal"),TEXT("Power zone"),TEXT("HR zone"),TEXT("Avg W/kg")};
        if(En)return Labels[FMath::Clamp(Index,0,19)];
        static const TCHAR* const Names[]={TEXT("Watt"),TEXT("W · 3 s"),TEXT("W · 5 s"),TEXT("W · 10 s"),TEXT("W · 30 s"),TEXT("W/kg"),TEXT("Snitt W"),
            TEXT("NP · W"),TEXT("IF"),TEXT("TSS"),TEXT("Puls"),TEXT("Snittpuls"),TEXT("% makspuls"),TEXT("RPM"),TEXT("Snitt RPM"),
            TEXT("Arbeid · kJ"),TEXT("Ca. kcal"),TEXT("Wattsone"),TEXT("Pulssone"),TEXT("Snitt W/kg")};
        return Names[FMath::Clamp(Index,0,19)];
    }
    inline void LoadProfile(const FString& Dir){
        ProfileDir()=Dir;
        auto& S=Settings();S=FPhysiology();
        if(Dir.IsEmpty())return;
        FString Body;
        auto ReadSmall=[&](const FString& File){
            const int64 Bytes=IFileManager::Get().FileSize(*File);
            return Bytes>0&&Bytes<2048&&FFileHelper::LoadFileToString(Body,*File);
        };
        if(ReadSmall(Dir/TEXT("training-v2.txt"))){
            TArray<FString> Parts;Body.ParseIntoArray(Parts,TEXT("|"),false);
            if(Parts.Num()==24 && Parts[0]==TEXT("D2")){
                auto N=[&](int I){return FCString::Atoi(*Parts[I]);};
                FPhysiology Tmp;
                Tmp.Ftp=N(1);Tmp.MaxHR=N(2);Tmp.Rest=N(3);Tmp.Threshold=N(4);Tmp.View=N(5);
                Tmp.OwnPower=N(6)!=0;Tmp.OwnHeart=N(7)!=0;
                for(int I=0;I<6;I++){Tmp.Power[I]=N(8+I);Tmp.Custom[I]=N(18+I);}
                for(int I=0;I<4;I++)Tmp.Heart[I]=N(14+I);
                Tmp.Defaults();
                if(Tmp.Valid()){S=Tmp;return;}
            }
        }
        if(ReadSmall(Dir/TEXT("diary-ftp.txt"))){
            const int N=FCString::Atoi(*Body);
            if(N>=50 && N<=700){S.Ftp=N;S.Defaults();}
        }
    }
    inline bool SaveProfile(){
        if(ProfileDir().IsEmpty())return true;
        const auto& S=Settings();
        const FString File=ProfileDir()/TEXT("training-v2.txt"),Tmp=File+TEXT(".tmp");
        FString Body=FString::Printf(TEXT("D2|%d|%d|%d|%d|%d|%d|%d"),S.Ftp,S.MaxHR,S.Rest,S.Threshold,S.View,int(S.OwnPower),int(S.OwnHeart));
        auto Append=[&](int N){Body+=TEXT("|");Body+=FString::FromInt(N);};
        for(int N:S.Power)Append(N);
        for(int N:S.Heart)Append(N);
        for(int N:S.Custom)Append(N);
        return FFileHelper::SaveStringToFile(Body,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) &&
            IFileManager::Get().Move(*File,*Tmp,true,false,false,true);
    }
    struct FLive : FTelemetry {
        void Init(const FString& Profile,double Weight){
            *this=FLive();
            if(Profile!=ProfileDir())LoadProfile(Profile);
            Kg=Weight;Cfg=Settings();View=Cfg.View;
        }
        void Restore(const FString& StreamFilename){
            const int64 Size=IFileManager::Get().FileSize(*StreamFilename);
            if(Size<=0||Size>96*1024*1024)return;
            double Last=0.,Paused=0.;int Block=0;
            FFileHelper::LoadFileToStringWithLineVisitor(*StreamFilename,[&](FStringView Line){
                if(Line.Len()>1024)return;
                TArray<FString> P;FString(Line).ParseIntoArray(P,TEXT("|"),false);
                if(P.Num()<11)return;
                auto Number=[&](int i){return FCString::Atod(*P[i]);};
                const double T=Number(0);
                if(!(T>Last && T<=604800.))return;
                const int NextBlock=P.Num()>13?FCString::Atoi(*P[13]):0;
                const double NextPause=P.Num()>14?Number(14):0.;
                if(NextBlock!=Block||T-Last>1.000001||NextPause>Paused)Pause();
                Step(FMath::Min(1.,T-Last),Number(4),Number(6),Number(5));
                Last=T;Paused=NextPause;Block=NextBlock;
            });
            Pause();
        }
    };
#endif
}
