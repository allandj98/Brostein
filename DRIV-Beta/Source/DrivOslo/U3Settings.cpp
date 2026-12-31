#include "U3Settings.h"
#include "DrivHub.h"
#include "InputCoreTypes.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"

namespace U3
{
namespace
{
const TCHAR* const Profiles[]={TEXT("Lav"),TEXT("Medium"),TEXT("Høy"),TEXT("Ultra"),TEXT("Cinematic"),TEXT("Automatisk")};
const TCHAR* const Hours[]={TEXT("Tidlig morgen"),TEXT("Soloppgang"),TEXT("Formiddag"),TEXT("Midt på dagen"),TEXT("Ettermiddag"),TEXT("Golden Hour"),TEXT("Solnedgang"),TEXT("Skumring"),TEXT("Natt")};
const TCHAR* const Skies[]={TEXT("Sol"),TEXT("Lett skyet"),TEXT("Overskyet"),TEXT("Lett regn"),TEXT("Kraftig regn"),TEXT("Tåke"),TEXT("Etter regn"),TEXT("Lett snø")};
const TCHAR* const Clocks[]={TEXT("Fast"),TEXT("Dynamisk"),TEXT("Lokal tid")};
const TCHAR* const Cameras[]={TEXT("Bakfra"),TEXT("Førsteperson"),TEXT("Drone"),TEXT("Fra siden"),TEXT("Nær bakfra"),TEXT("Fra styret"),TEXT("Forfra"),TEXT("Film"),TEXT("Se bakover")};
const TCHAR* const Samples[]={TEXT("Av"),TEXT("FXAA"),TEXT("TAA"),TEXT("TSR")};
const int32 Times[]={1,2,5,10,30,60,120,300,600};
const int32 Caps[]={0,30,45,60,75,90,120,144,165,240};
const FIntPoint Sizes[]={{0,0},{1280,720},{1600,900},{1920,1080},{1920,1200},{2560,1440},{2560,1600},{3840,2160}};
struct Option{const TCHAR* Name;int32 Settings::*Member;int Min,Max,Step;};
const Option Options[]={
 {TEXT("Tid på døgnet"),&Settings::Hour,0,8,1},{TEXT("Vær"),&Settings::Weather,0,7,1},
 {TEXT("Klokke"),&Settings::TimeMode,0,2,1},{TEXT("Tidshastighet"),&Settings::Rate,0,8,1},
 {TEXT("Kamera"),&Settings::Camera,0,8,1},{TEXT("Avstand (%)"),&Settings::Distance,65,155,5},
 {TEXT("Høyde (cm)"),&Settings::Height,-40,110,5},{TEXT("Synsvinkel (grader)"),&Settings::Fov,-15,20,1},
 {TEXT("Myke bevegelser"),&Settings::Motion,0,1,1},{TEXT("Fartsfølelse"),&Settings::SpeedFeel,0,1,1},
 {TEXT("Grafikkprofil"),&Settings::Profile,0,5,1},{TEXT("Oppløsning"),&Settings::Resolution,0,7,1},
 {TEXT("Fullskjerm"),&Settings::Fullscreen,0,1,1},{TEXT("V-Sync"),&Settings::Vsync,0,1,1},
 {TEXT("FPS-grense"),&Settings::Cap,0,9,1},{TEXT("Intern oppløsning (%)"),&Settings::Screen,50,120,5},
 {TEXT("Kantutjevning"),&Settings::AA,0,3,1},{TEXT("Bevegelsesuskarphet"),&Settings::Blur,0,1,1},
 {TEXT("Teksturer"),&Settings::Texture,0,4,1},{TEXT("Skygger"),&Settings::Shadows,0,4,1},
 {TEXT("Vegetasjon"),&Settings::Plants,0,4,1},{TEXT("Tegneavstand"),&Settings::Range,0,4,1},
 {TEXT("Refleksjoner"),&Settings::Reflection,0,4,1},{TEXT("Indirekte lys"),&Settings::GI,0,4,1},
 {TEXT("Atmosfære"),&Settings::Air,0,4,1},{TEXT("Trafikk"),&Settings::Cars,0,4,1},
 {TEXT("Publikum"),&Settings::Crowd,0,4,1}};
const TCHAR* const Buses[]={TEXT("Hovedvolum"),TEXT("Sykkel"),TEXT("Vind"),TEXT("Natur"),TEXT("Trafikk"),TEXT("Andre ryttere"),TEXT("Publikum"),TEXT("Treningssignaler"),TEXT("Musikk")};
const int Starts[]={0,4,10,18,27,36};
FString Path(){return FPaths::ProjectSavedDir()/TEXT("DRIV-Visning-v3.ini");}
void SetVariable(const TCHAR* Name,int Value){
    if(auto* V=IConsoleManager::Get().FindConsoleVariable(Name))V->Set(Value,ECVF_SetByGameOverride);
}
}
Settings& Get(){static Settings S; static const bool Loaded=(S.Load(),true);(void)Loaded;return S;}
void Settings::Preset(int32 Index){
    // Profile 5 is a selection, never an Unreal scalability index.
    Profile=FMath::Clamp(Index,0,5);
    int32 Tier=Profile;
    if(Profile==5){
        const uint64 Vram=GRHIGlobals.GpuInfo.DedicatedVideoMemory/(1024ull*1024ull);
        const uint64 Ram=FPlatformMemory::GetConstants().TotalPhysical/(1024ull*1024ull);
        Tier=Vram>=7600?3:Vram>=3800?2:Vram>=1900?1:0;
#if PLATFORM_MAC
        if(!Vram)Tier=Ram>=22528?3:Ram>=14336?2:1;
#endif
        if(Ram && Ram<11000)Tier=FMath::Min(1,Tier);
        if(FPlatformMisc::NumberOfCores()<4)Tier=0;
    }
    Texture=Shadows=Plants=Range=Reflection=GI=Air=Cars=Crowd=Tier;
    const int32 Levels[]={60,70,85,100,110};
    Screen=Levels[Tier]; AA=Tier==0?1:Tier==1?2:3; Blur=0;
}
void Settings::Save(){
    FString Data;
    for(const Option& O:Options){
        // Mark a deliberate fixed setting. Older clients clamp -1 to fixed (0).
        const int V=this->*O.Member;
        Data+=FString::FromInt((O.Member==&Settings::TimeMode && V==0)?-1:V)+TEXT("\n");
    }
    for(float Level:Volume)Data+=FString::FromInt(FMath::RoundToInt(Level*100.f))+TEXT("\n");
    FFileHelper::SaveStringToFile(Data,*Path(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
void Settings::Load(){
    TArray<FString> Data;
    if(FFileHelper::LoadFileToStringArray(Data,*Path()) && Data.Num()==Starts[5]){
        int32 I=0;
        for(const Option& O:Options)this->*O.Member=FMath::Clamp(FCString::Atoi(*Data[I++]),O.Min,O.Max);
        // Prior profiles saved 18:00 even if the player only changed audio.
        if(Hour==5 && Rate==0 && Data[2]==TEXT("0"))TimeMode=2;
        for(float& Level:Volume)Level=FMath::Clamp(FCString::Atoi(*Data[I++]),0,100)*.01f;
    }
    // Re-evaluate only the automatic profile. Keep existing custom values intact.
    if(Data.Num()!=Starts[5]){Cap=3;Preset(5);}
    else if(Profile==5)Preset(5);
    int32 Index=2;
    const TCHAR* Args=DrivHub::Args();
    if(FParse::Value(Args,TEXT("U3Profile="),Index))Preset(Index);
    if(FParse::Value(Args,TEXT("U3Weather="),Index))Weather=FMath::Clamp(Index,0,7);
    if(FParse::Value(Args,TEXT("U3Hour="),Index)){Hour=FMath::Clamp(Index,0,8);TimeMode=0;}
    if(FParse::Value(Args,TEXT("U3Camera="),Index))Camera=FMath::Clamp(Index,0,8);
    if(FParse::Value(Args,TEXT("U3Clock="),Index))TimeMode=FMath::Clamp(Index,0,2);
    if(FParse::Value(Args,TEXT("U3Rate="),Index))Rate=FMath::Clamp(Index,0,8);
    if(FParse::Value(Args,TEXT("U3Panel="),Index)){Open=true;Tab=FMath::Clamp(Index,0,4);}
}
void Settings::Apply(bool Display){
    if(auto* S=GEngine?GEngine->GetGameUserSettings():nullptr){
        S->SetTextureQuality(Texture);S->SetShadowQuality(Shadows);S->SetViewDistanceQuality(Range);
        S->SetGlobalIlluminationQuality(GI);S->SetReflectionQuality(Reflection);
        S->SetFoliageQuality(Plants);S->SetVisualEffectQuality(Air);S->SetPostProcessingQuality(FMath::Max(1,Profile==5?Texture:Profile));
        S->SetAntiAliasingQuality(Profile==5?Texture:Profile);S->SetVSyncEnabled(Vsync!=0);
        const bool Offscreen=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
        const float Limit=Offscreen?30.f:float(Caps[Cap]);
        S->SetFrameRateLimit(Limit);S->SetResolutionScaleValueEx(float(FMath::Min(100,Screen)));
        S->ApplyNonResolutionSettings();
        if(Display && !FParse::Param(DrivHub::Args(),TEXT("RenderOffscreen"))){
            if(Resolution)S->SetScreenResolution(Sizes[Resolution]);
            S->SetFullscreenMode(Fullscreen?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
            S->ApplyResolutionSettings(false);
        }
    }
    SetVariable(TEXT("r.EyeAdaptationQuality"),2);
    SetVariable(TEXT("r.ScreenPercentage"),Screen);
    SetVariable(TEXT("r.AntiAliasingMethod"),AA==3?4:AA);
    SetVariable(TEXT("r.MotionBlurQuality"),Blur?2:0);
    SetVariable(TEXT("r.VolumetricFog"),Air>=2);
    SetVariable(TEXT("r.VolumetricCloud"),Air>=1);
    SetVariable(TEXT("r.SSR.Quality"),FMath::Min(Reflection,3));
    SetVariable(TEXT("r.MaxAnisotropy"),1<<Texture);

    if(auto* V=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Tonemapper.Sharpen")))V->Set(Screen<91?.58f:.34f,ECVF_SetByGameOverride);
}
int Settings::Count()const{return Starts[Tab+1]-Starts[Tab];}
double Settings::Multiplier() const{return Times[Rate];}
FString Settings::RowName(int I)const{return Tab==4?Buses[I]:Options[Starts[Tab]+I].Name;}
FString Settings::Value(int I)const{
    if(Tab==4)return FString::Printf(TEXT("%d %%"),FMath::RoundToInt(100.f*Volume[I]));
    const int K=Starts[Tab]+I;
    const Option& O=Options[K];
    const int V=this->*O.Member;
    if(K==0 && TimeMode==2)return FString::Printf(TEXT("%02d:%02d"),LocalMinutes/60,LocalMinutes%60);
    if(K==0)return Hours[V];if(K==1)return Skies[V];if(K==2)return Clocks[V];
    if(K==3)return FString::FromInt(Times[V])+TEXT("x");
    if(K==4)return Cameras[V];if(K==10 || K>=18)return Profiles[V];
    if(K==11)return V?FString::Printf(TEXT("%d × %d"),Sizes[V].X,Sizes[V].Y):FString(TEXT("Automatisk"));
    if(K==14)return V?FString::FromInt(Caps[V]):FString(TEXT("Fri"));
    if(K==16)return Samples[V];
    if(O.Max==1)return V?TEXT("På"):TEXT("Av");
    return FString::FromInt(V);
}
void Settings::Input(TFunctionRef<bool(const FKey&)> Pressed){
    if(Pressed(EKeys::F9) || (Open && Pressed(EKeys::Escape))){Open=!Open;return;}
    if(!Open)return;
    if(Pressed(EKeys::PageDown) || Pressed(EKeys::PageUp)){
        Tab=(Tab+(Pressed(EKeys::PageUp)?4:1))%5;Row=0;
    }
    Row=(Row+Count()+int(Pressed(EKeys::Down))-int(Pressed(EKeys::Up)))%Count();
    const int D=int(Pressed(EKeys::Right))-int(Pressed(EKeys::Left));
    if(!D)return;
    if(Tab==4){Volume[Row]=FMath::Clamp(Volume[Row]+float(D)*.05f,0.f,1.f);}
    else{
        const int K=Starts[Tab]+Row;const Option& O=Options[K];
        int32& V=this->*O.Member;V+=D*O.Step;
        if(V<O.Min)V=O.Max;else if(V>O.Max)V=O.Min;
        if(K==0 && TimeMode==2)TimeMode=0;
        if(K==10)Preset(V);
        else if(Profile==5 && K>=15)Profile=K==18?Shadows:Texture;
        if(K>=10)Apply(K==11 || K==12);
    }
    Save();
}
}
