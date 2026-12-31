#include "DrivHub.h"
#include "RHI.h"
#include "DynamicRHI.h"
#include "Misc/App.h"
#include "HAL/IConsoleManager.h"
#include "U2Metrics.h"
#include "U2Trainer.h"
#include "U2Plan.h"
#include "U2Coach.h"
#include "U3Settings.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "DrivBikePhysics.h"
#include "VelodromePath.h"
#include "Kopparen.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SWindow.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "UnrealClient.h"
#include "RenderingThread.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/FileManager.h"
#include "Containers/Ticker.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Async/Async.h"
#include "GameFramework/Pawn.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "DrivRiders.h"
#include "Components/PointLightComponent.h"
#include "WorkshopRig.inl"
#include "Misc/Base64.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <wincrypt.h>
#include <dpapi.h>
#include "Windows/HideWindowsPlatformTypes.h"
#pragma comment(lib, "Crypt32.lib")
#endif

namespace DrivHub {
// Only the protected blob is ever queued for the service's file-based IPC.
static void ClearInput(void* Buffer,SIZE_T Size){
    volatile uint8* P=static_cast<uint8*>(Buffer);
    while(Size--)*P++=0;
}
static FString ProtectLogin(const FString& User,const TCHAR* Password,int32 Length,bool Remember){
#if PLATFORM_WINDOWS
    uint8 Bytes[1024]={};
    const auto Encode=[&](const TCHAR* Src,int32 Count,int32 Pos){
        return ::WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,Src,Count,
            reinterpret_cast<char*>(Bytes+Pos),int32(sizeof(Bytes))-Pos-2,nullptr,nullptr);
    };
    int32 Used=Encode(*User,User.Len(),0);
    if(!Used)return FString();
    Bytes[Used++]='\n';
    const int32 Size=Encode(Password,Length,Used);
    if(!Size){ClearInput(Bytes,sizeof(Bytes));return FString();}
    Used+=Size;
    Bytes[Used++]='\n';
    Bytes[Used++]=Remember?'1':'0';
    DATA_BLOB InputBlob{static_cast<unsigned long>(Used),Bytes},OutputBlob{};
    const bool Ok=::CryptProtectData(&InputBlob,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&OutputBlob)!=0;
    ClearInput(Bytes,sizeof(Bytes));
    if(!Ok)return FString();
    FString Result=FBase64::Encode(OutputBlob.pbData,OutputBlob.cbData);
    ::LocalFree(OutputBlob.pbData);
    return Result;
#else
    return FString();
#endif
}
static FString KitString=TEXT(" -DrivPersona=0 -RiderHeight=175 -RiderBuild=1 -KitBike=0");
static bool ChangeKit=false, OnRoad=false;
static bool Ready=false, EnterSent=false, Leaving=false, Failed=false, Returning=false, WaitingForImport=false, Armed=false;
static FString Parameters, WorldMode, FilmKit;
static double FilmTime=-1., ClipTime=0., ClockOffset=0., RideMetres=0., RidePower=0.;
static bool IsPaused=true, Dressing=false;
static constexpr double FilmLength=24.;
using FFiles=TMap<FString,TArray<uint8>>;
static TFuture<FFiles> Preparing;
static FFiles Prepared;
static void Preload(const FString& World){
    const FString Dir=(World==TEXT("DRIV-Beta") ? FPaths::ProjectContentDir() : (FPaths::ProjectContentDir()/TEXT("Rides")/World))/TEXT("DrivData");
    Preparing=Async(EAsyncExecution::ThreadPool,[Dir](){
        FFiles Data;
        for(const TCHAR* File : {TEXT("rider.drv"),TEXT("peloton.drv")}){
            TArray<uint8> Bytes;
            if(FFileHelper::LoadFileToArray(Bytes,*(Dir/File)))Data.Add(File,MoveTemp(Bytes));
        }
        return Data;
    });
}
bool LoadMotion(TArray<uint8>& Bytes,const TCHAR* Path){
    if(OnRoad && Prepared.RemoveAndCopyValue(FPaths::GetCleanFilename(Path),Bytes))return true;
    return FFileHelper::LoadFileToArray(Bytes,Path);
}
static double GarageAngle=0., CameraYaw=0., Zoom=0., Bias=.197, Vertical=0.;
static int Lens=0;
static FTSTicker::FDelegateHandle HubTicker;
bool Enabled(){static bool Active=FParse::Param(FCommandLine::Get(),TEXT("DrivHub")); return Active;}
bool Lobby(){return Enabled() && !OnRoad;}
const TCHAR* Args(){return OnRoad?*Parameters:FCommandLine::Get();}
const TCHAR* Appearance(){return Dressing?*FilmKit:Lobby()?*KitString:Args();}
bool TakeChange(){bool Value=ChangeKit; ChangeKit=false;return Value;}
bool InRide(){return OnRoad;}
// The station-specific test driver is separate from manual playback.
static FString QAKey;
FString CityKey(){ FString X=MoveTemp(QAKey); QAKey.Empty(); return X; }
static double QATarget=0.;
static int32 QAChoice=0, QARate=1, QAPending=0;
static bool QAAssisted=false;
static double QARideSeconds=0.;
int32 PlaybackTest(int32 Rate,int32 Pending,bool Assisted,double Elapsed){
    QARate=Rate;QAPending=Pending;QAAssisted=Assisted;QARideSeconds=Elapsed;
    const int32 Request=QAChoice;
    QAChoice=0;
    return Request;
}
double TestDistance(){return QATarget;}
static int32 RaceCount=-1;
void ReportRace(int32 Count){RaceCount=Count;}
// Offscreen QA measurement counts real frames, never the accelerated physics steps.
static double Sample47=0.,Previous47=0.,Slow47=0.;
static int Count47=0,Miss47=0;
static FString Frames50;
static int32 Output50=-1,Frame50=0;
static bool Coasting50=false,Hold50=false;
bool HoldStation(){return Hold50 && QATarget>0.;}
bool CoastTest(){return Coasting50;}
void RideFrame(bool IsReady,bool Paused,double Metres,double Power){
    if(Sample47>0. && IsReady && !Paused){
        const double T=FPlatformTime::Seconds();
        if(Previous47>0.){
            Frames50+=FString::Printf(TEXT("%.4f,%.3f,%.1f\n"),(T-Previous47)*1000.,Metres,Power);
            Slow47=FMath::Max(Slow47,T-Previous47);
            if(T-Previous47>.025)++Miss47;
        }
        Previous47=T;
        ++Count47;
    }
    Ready=IsReady;IsPaused=Paused;RideMetres=Metres;RidePower=Power;
}
bool StartOnce(bool Paused,bool Available,bool Handled){
    if(!OnRoad || !Armed)return false;
    if(!Paused || Handled){Armed=false;return false;}
    if(!Available)return false;
    Armed=false;
    return true;
}
// Never tear down a world during a Slate event. Stop drawing the 3D view,
 // let the ticker drain outstanding work, and then let the engine exit normally.
 static int32 PendingShutdown=0;
 static void RequestDrivExit(){
    if(PendingShutdown==0)PendingShutdown=1;
 }
 static bool PumpShutdown(){
    if(!PendingShutdown)return false;
    if(PendingShutdown==1){
        if(GEngine && GEngine->GameViewport)GEngine->GameViewport->bDisableWorldRendering=true;
        ++PendingShutdown;
    }else if(PendingShutdown==2){
        ++PendingShutdown;
        FlushRenderingCommands();
        FPlatformMisc::RequestExit(false);
    }
    return true;
 }
void Leave(bool Error){
    if(!OnRoad){RequestDrivExit();return;}
    Leaving=true;Failed|=Error;Armed=false;QATarget=0.;
    QAChoice=QAPending=0;QARate=1;QAAssisted=false;QARideSeconds=0.;
}
void View(const FVector& Base,const FVector& Axis,FVector& Rig,FVector& Aim,double& Fov)
{
    const double Time=FPlatformTime::Seconds();
    const FVector Across=FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal();
    const double A=CameraYaw+.085*FMath::Sin(Time*.37);
    const double Distance=360.-Zoom;
    const FVector Look=-Axis*FMath::Cos(A)+Across*FMath::Sin(A);
    Rig=Base-Look*Distance+FVector::UpVector*(97.+Vertical+6.*FMath::Sin(Time*.48));
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Look).GetSafeNormal();
    Fov=54.;
    Aim=Base-Right*(Bias*Distance*1.025)+FVector::UpVector*(79.+Vertical);
}
using Obj=TSharedPtr<FJsonObject>;
using Val=TSharedPtr<FJsonValue>;
using Arr=TArray<Val>;
using Col=FLinearColor;
static const Col Paper=FLinearColor::FromSRGBColor(FColor(240,239,236));
static const Col Muted=FLinearColor::FromSRGBColor(FColor(184,183,178));
static const Col Blue=FLinearColor::FromSRGBColor(FColor(223,222,216));
static const Col Mint=FLinearColor::FromSRGBColor(FColor(188,245,119));
static const Col Gold=FLinearColor::FromSRGBColor(FColor(255,204,122));
static const Col Pink=FLinearColor::FromSRGBColor(FColor(255,135,143));
static const Col Ink=FLinearColor::FromSRGBColor(FColor(23,23,23));
static const Col Card=FLinearColor::FromSRGBColor(FColor(32,32,32));
static const Col Panel=FLinearColor::FromSRGBColor(FColor(44,44,44));
static const Col Line=FLinearColor::FromSRGBColor(FColor(67,67,67));
static Col Op(Col C,float A){C.A=A;return C;}
static FString Txt(const Obj& O,const TCHAR* Key,FString Fallback=FString()){
    FString V; return O && O->TryGetStringField(Key,V)? V:Fallback;
}
static double Num(const Obj& O,const TCHAR* Key,double Fallback=0.){
    double V;return O && O->TryGetNumberField(Key,V)?V:Fallback;
}
static bool Yes(const Obj& O,const TCHAR* Key){
    bool B=false;return O && O->TryGetBoolField(Key,B) && B;
}
static Obj Child(const Obj& O,const TCHAR* Key){
    const Obj* V=nullptr;return O && O->TryGetObjectField(Key,V)?*V:nullptr;
}
static const Arr& Items(const Obj& O,const TCHAR* Key){
    static Arr Empty;
    const Arr* V=nullptr;return O && O->TryGetArrayField(Key,V)?*V:Empty;
}
static FString I(int32 V){return FString::FromInt(V);}
static FString Decimal(double V){return FString::Printf(TEXT("%.1f"),V).Replace(TEXT("."),TEXT(","));}
static Obj Find(const Arr& A,const FString& Id){
    for(const auto& V:A) if (Txt(V->AsObject(),TEXT("id"))==Id) return V->AsObject();
    return nullptr;
}
static bool Write(const FString& Path,const FString& Data){
    return FFileHelper::SaveStringToFile(Data,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
static FString Read(const FString& Path){
    FString Out;
    FFileHelper::LoadFileToString(Out,*Path);
    return Out;
}
static TSharedPtr<SWidget> Widget;
static TWeakPtr<SWindow> Win;
static FProcHandle Service;
static FString Root,QA;
void ClearPedal(){QATarget=0.;}
void RecordTest(const FString& State,int32 Effort){
    if(!QA.IsEmpty()) FFileHelper::SaveStringToFile(State,*(QA/FString::Printf(TEXT("ghost-%d.txt"),Effort)),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
#include "HubLanguage.inl"
#include "HubAudio.inl"
static void Travel(bool Riding){
    if(!GEngine || !GEngine->GameViewport)return;
    UGameViewportClient* Viewport=GEngine->GameViewport;
    UWorld* Current=Viewport->GetWorld();
    if(!Current)return;
    if(Riding){
        OnRoad=true;Ready=EnterSent=Leaving=Failed=false;
        Armed=FParse::Param(Args(),TEXT("DrivAutoStart")) && !FParse::Param(Args(),TEXT("DrivPreview")) &&
            !Parameters.Contains(TEXT("-DrivGroupPort="));
        Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
        FSlateApplication::Get().SetAllUserFocusToGameViewport();
        GEngine->SetMaxFPS(FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))?30.f:60.f);
    }else{
        Leaving=OnRoad=Armed=Ready=false;
        U2::Coach().RestorePreset();
        Returning=true;
        Parameters.Empty();Prepared.Empty();
        GEngine->SetMaxFPS(FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))?30.f:45.f);
    }
    const FString Mode=Riding?WorldMode:FString(TEXT("DrivGameMode"));
    UGameplayStatics::OpenLevel(Current,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("game=/Script/DrivOslo.")+Mode);
}
static bool Closed=false;
void Close(){
    if(Closed)return;
    Closed=true;
    AudioEnd();
    // Release the pooled completion event before the Windows task system shuts down.
    if(Preparing.IsValid()){Preparing.Wait();Preparing.Reset();}
    Prepared.Empty();
    if(HubTicker.IsValid())FTSTicker::RemoveTicker(HubTicker);
    if(Service.IsValid()){
        // On forced shutdown never overwrite an outstanding command. The service
        // also observes parent.pid and shuts down when this process exits.
        if(FPlatformProcess::IsProcRunning(Service) && !OnRoad){
            const FString Cmd=Root/TEXT("command.json"), Tmp=Root/TEXT("pending.txt");
            if(!FPaths::FileExists(Cmd) && Write(Tmp,TEXT("{\"action\":\"close\",\"value\":\"\"}")))
                IFileManager::Get().Move(*Cmd,*Tmp,false,false,false,true);
        }
        FPlatformProcess::CloseProc(Service);
    }
    Widget.Reset();
}
#include "Workshop.inl"
#include "HubDraw.inl"
#include "RouteGallery.inl"
#include "HubUI.inl"
void Attach(APlayerController* PC){
    if(!PC || !GEngine || !GEngine->GameViewport) return;
    UGameViewportClient* VP=GEngine->GameViewport;
    Win=VP->GetWindow();
    PC->SetShowMouseCursor(true);
    if(!Widget.IsValid()){
        // LoadMap destroys the outgoing pawn before EndPlay(LevelTransition).
        // Login, device forwarding and the lobby ticker belong to the process.
        FCoreDelegates::OnEnginePreExit.AddStatic(&DrivHub::Close);
        auto Hub=SNew(SDrivLobby);
        Widget=Hub;
        AudioInit();
        HubTicker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak=TWeakPtr<SDrivLobby>(Hub)](float) {
            if(auto UI=Weak.Pin()){AudioPump();UI->Pump();return true;}return false;
        }),0.f);
    }else if(Returning){
        Returning=false;
        StaticCastSharedPtr<SDrivLobby>(Widget)->Returned();
    }else return;
    VP->AddViewportWidgetContent(Widget.ToSharedRef(),100);
    FInputModeUIOnly Input;
    Input.SetWidgetToFocus(Widget);
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Input);
    FSlateApplication::Get().SetKeyboardFocus(Widget,EFocusCause::SetDirectly);
    if(Win.IsValid()) Win.Pin()->SetTitle(FText::FromString(TEXT("Brostein")));
}
}
