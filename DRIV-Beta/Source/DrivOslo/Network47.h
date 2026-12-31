#pragma once
#include "CoreMinimal.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

// The timetable and the scene refer to the same ordered, directional station list.
struct FNetwork47 {
 struct Span {double A,B,W;int Rock;bool Gravel;FString Zone,Street,Edge;};
 struct Mark {double S,Side;FString Kind,Name;};
 struct Split {double A,B; FString Key,Name; double Began=-1.,PB=0.,Result=0.;};
 TArray<Span> Roads;
 TArray<Mark> Places;
 TArray<Split> Times;
 TArray<float> Width;
 TArray<int32> Which;
 TArray<double> Turns;
 TArray<uint8> Relief;
 TArray<FVector> Water;
 TArray<FVector> Distant;
 TArray<int32> Cuts;
 FString Id,Title,Map,Story;
 bool French=false, FrRace=true, FrNight=false, FrSteady=false;
 double Warmup=0.,WarmW=160.;
 bool City=false,Extra=false,Repeat=false,Ferry=false,Surprise=false;
 double Views[12]={},Foot=0.,LastStory=-50.,Waterfall=-5000.,Ship=-5000.,Plateau=-1.,FerryTime=0.;
 int32 FrameKey=-1,PanKey=-1;
 const Span& At(double S)const{return Roads[Which[FMath::Clamp(int(S*.5),0,Which.Num()-1)]];}
 double Half(double S)const{return Width[FMath::Clamp(int(S*.5),0,Width.Num()-1)];}
 bool CanRepeat()const{return Classic() || (French && Plateau>0. && Plateau>=Roads.Last().B-4.);}
 FString Extension()const{
    if(Id==TEXT("fr-grand-seine"))return TEXT("fr-grand-final");
    if(Id==TEXT("fr-huez"))return TEXT("fr-balcons");
    if(Id==TEXT("fr-telegraphe"))return TEXT("fr-galibier");
    if(Id==TEXT("fr-telegraphe-valloire"))return TEXT("fr-galibier-valloire");
    if(Id==TEXT("fr-riviera"))return TEXT("fr-riviera-retour");
    if(Id==TEXT("fr-bedoin") || Id==TEXT("fr-malaucene") || Id==TEXT("fr-sault"))return Id+TEXT("-retour");
    if(Map==TEXT("paris48") || Id==TEXT("fr-corniches") || Id==TEXT("fr-balcons"))return Id;
    return FString();
 }
 bool Classic()const{return Id==TEXT("troll-classic") || Id==TEXT("troll-short");}
 bool Read(const FString& File,const FString& Route,int32 Rows){
  TArray<FString> Lines,F;
  if(!FFileHelper::LoadFileToStringArray(Lines,*File) || Lines.Num()<2 || Lines[0].ParseIntoArray(F,TEXT("\t"),false)!=5 ||
     F[0]!=TEXT("N47") || F[1]!=Route || FCString::Atoi(*F[3])!=Rows)return false;
  Id=Route;Title=F[4];City=F[2]==TEXT("oslo");Map=City?TEXT("oslo47"):TEXT("west47");
  French=F[2]==TEXT("paris")||F[2]==TEXT("roubaix")||F[2]==TEXT("azur")||F[2]==TEXT("ventoux")||F[2]==TEXT("oisans")||F[2]==TEXT("galibier");
  if(French)Map=F[2]+TEXT("48");
  const double End=(Rows-1)*2.;
  Width.Init(3.2f,Rows);Which.Init(0,Rows);
  for(int I=1;I<Lines.Num();I++){
   if(Lines[I].IsEmpty())continue;
   int N=Lines[I].ParseIntoArray(F,TEXT("\t"),false);if(N<5)return false;
   const double A=FCString::Atod(*F[1]),B=FCString::Atod(*F[2]);
   if(!(A>=0. && A<=End && FMath::IsFinite(B)))return false;
   if(F[0]==TEXT("S") && N==9 && A<B && B<=End){
    const double HalfW=FMath::Clamp(FCString::Atod(*F[3])*.5,1.55,8.);
    const int Rock=F[4]==TEXT("cobble")?FMath::Clamp(FCString::Atoi(*F[5]),1,5):0;
    const int J=Roads.Add(Span{A,B,HalfW,Rock,F[4]==TEXT("gravel"),F[6],F[7],F[8]});
    for(int K=FMath::CeilToInt(A*.5);K<=int(B*.5);K++){Width[K]=float(HalfW);Which[K]=J;}
   }else if(F[0]==TEXT("P")){
    Places.Add(Mark{A,B,F[3],F[4]});
    if(F[4].Contains(TEXT("Stigfoss")) || F[3]==TEXT("waterfall"))Waterfall=A;
    if(F[3]==TEXT("ship") || F[3]==TEXT("cruise"))Ship=A;
   }else if(F[0]==TEXT("T"))Turns.Add(A);
   else if(F[0]==TEXT("G") && B>A && B<=End){
    Times.Add(Split{A,B,F[3],F[4]});
    if(French && F[3].Contains(TEXT("climb-")) && !F[3].Contains(TEXT("reynard")) && B>Plateau){Foot=A;Plateau=B;}
    if(F[4].Contains(TEXT("Trollstigen")) || F[3].Contains(TEXT("troll"))){Foot=A;Plateau=B;}
   }else return false;
  }
  if(Roads.IsEmpty() || Roads.Last().B!=End)return false;
  for(int J=0;J<5;J++){
   auto W=Width;
   for(int K=1;K<Rows-1;K++)Width[K]=(W[K-1]+2*W[K]+W[K+1])*.25f;
  }
  for(int I=0;I<12;I++) Views[I]=FMath::Clamp(Places.Num()>10?Places[(Places.Num()-1)*I/11].S-36.:End*I/11.,2.,End-8.);
  Surprise=FMath::FRand()<.025f;
  return true;
 }
 void Reset(){for(auto& T:Times){T.Began=-1.;T.Result=0.;}LastStory=-50.;Story.Empty();Repeat=false;}
 void Clock(double Old,double S,double Sec,double Dt,const FString& File,bool Ranked,bool CanSave){
  if(S<=Old)return;
  for(auto& T:Times){
   if(Old>T.B || S<T.A || T.Result>0.)continue;
   FString Record=FPaths::GetPath(File)/FString::Printf(TEXT("split-%s-%s-%08x.txt"),French && Id.Contains(TEXT("fr-")) && !Id.Contains(TEXT("custom-")) ? TEXT("fr") : *Id,Ranked?TEXT("live"):TEXT("manual"),GetTypeHash(T.Key));
   if(T.Began<0. && Old<=T.A && S>=T.A){
    T.Began=Sec-Dt*(S-T.A)/(S-Old);
    T.PB=0.;
    if(Ranked)for(const auto& Prev:Times)if(Prev.Key==T.Key && Prev.Result>0. && (T.PB<=0. || T.PB>Prev.Result))T.PB=Prev.Result;
    FString Raw;
    if(Ranked && !File.IsEmpty() && FFileHelper::LoadFileToString(Raw,*Record)){
     const double Personal=FCString::Atod(*Raw);
     if(Personal>0. && (T.PB<=0. || Personal<T.PB))T.PB=Personal;
    }
   }
   if(T.Began>=0. && Old<T.B && S>=T.B){
    T.Result=Sec-Dt*(S-T.B)/(S-Old)-T.Began;
    const bool Best=Ranked && (T.PB<=0. || T.Result<T.PB);
    if(Best && CanSave && !File.IsEmpty()){
     FFileHelper::SaveStringToFile(FString::Printf(TEXT("%.3f"),T.Result),*Record,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    Story=T.Name+FString::Printf(TEXT("   %d:%05.2f"),int(T.Result/60.),FMath::Fmod(T.Result,60.))+(Best && CanSave?TEXT("   PB"):TEXT(""));
    if(French && T.PB>0.)Story+=FString::Printf(TEXT("   %+.1f s"),T.Result-T.PB);
    LastStory=Sec;
   }
  }
 }
};
