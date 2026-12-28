#include "DrivGameMode.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Deterministic visual regression pass. Run the actual effort between scenes
// so the HUD (including its average and result) comes from the game itself.
void ADrivPawn::UpdateFtpPreview(float Dt,bool bStart)
{
    using namespace FtpHill;
    struct FShot { double At; int32 Mode; bool Hide; };
    constexpr FShot Shots[]={
        {0,0,false},{0,0,false},{45,0,true},{WarmEnd-52,0,false},
        {RiseEnd-405,2,true},{HillStart-46,0,true},{HillStart+1240,0,false},
        {Summit-1090,2,true},{Summit-366,0,true},{Summit-42,0,false},
        {Summit+270,2,false},{Summit+2100,0,true},{Coast+547,2,true},
        {Finish-70,0,false},{Finish,0,false}
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("FtpMovie")))
    {
        // Each cut is captured from a live UE viewport after 18 settling frames.
        // Advance on the simulation clock, independent of PNG encoding speed.
        constexpr FShot Cuts[]={
            {18,0,true},{WarmEnd+55,2,false},{HillStart-22,0,true},
            {Summit-1090,2,true},{Summit-43,0,false},{Summit-20,0,false},
            {Summit+247,2,false},{Coast+565,2,true},{Finish-47,0,true}
        };
        if(bStart) { PhotoIndex=0; PhotoTimer=-18.; bPausedRide=false; return; }
        if(PhotoIndex<0 || FScreenshotRequest::IsScreenshotRequested()) return;
        if(PhotoTimer>=double(PhotoIndex==5?120:60))
        {
            if(++PhotoIndex>=int32(UE_ARRAY_COUNT(Cuts))) { PhotoIndex=-1; return; }
            PhotoTimer=-18.;
        }
        const FShot& Shot=Cuts[PhotoIndex];
        if(PhotoTimer< -17.)
        {
            CameraMode=Shot.Mode; bHideHUD=Shot.Hide;
            while(!bPausedRide && Metres<Shot.At && Seconds<4000.) MoveRide(1./60.);
        }
        if(PhotoTimer>=0.)
        {
            MoveRide(1./60.); MoveRide(1./60.); MoveRide(1./120.);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Solara-Movie-%02d-%03d-"),PhotoIndex,int32(PhotoTimer)),false,true);
        }
        ++PhotoTimer;
        Animate(false); Pose();
        return;
    }
    if(bStart) { PhotoIndex=0; PhotoTimer=0.; bAtlas=true; return; }
    if(PhotoIndex<0) return;
    PhotoTimer+=FMath::Min(.1f,Dt);
    if(PhotoTimer>=1.5 && !FScreenshotRequest::IsScreenshotRequested())
    {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Solara-FTP-%02d-"),PhotoIndex),false,true);
        PhotoTimer=-.6;
    }
    if(PhotoTimer>=0. || PhotoTimer<-.39 || FScreenshotRequest::IsScreenshotRequested()) return;
    if(++PhotoIndex>=int32(UE_ARRAY_COUNT(Shots))) { PhotoIndex=-1;return; }
    const FShot& Shot=Shots[PhotoIndex];
    bAtlas=false;
    PhotoTimer=0.;
    CameraMode=Shot.Mode;
    bHideHUD=Shot.Hide;
    if(Shot.At>0.) bPausedRide=false;
    while(!bPausedRide && Metres<Shot.At && Seconds<4000.) MoveRide(1./60.);
    Animate(false);
    Pose();
}

void ADrivPawn::SaveFtpResult() const
{
    const FString Dir=FPaths::ProjectSavedDir()/TEXT("FtpHill");
    const FDateTime Now=FDateTime::Now();
    const FString File=Dir/(Now.ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT(".csv"));
    const FString Data=FString::Printf(TEXT("seconds,average_w,estimated_ftp_w,kg\n1200,%.2f,%.2f,%.1f\n"),
                                      Ftp.Average(),Ftp.Estimate(),Mass);
    if(!IFileManager::Get().MakeDirectory(*Dir,true) || !FFileHelper::SaveStringToFile(Data,*File))
        UE_LOG(LogTemp,Warning,TEXT("FTP: Could not save result to %s"),*File);
}

void ADrivPawn::CheckFtp()
{
    using namespace FtpHill;
    bool Ok=bMaterialReady && SetRoute(Id);
    if(Ok)
    {
        double Times[6]={};
        Difficulty=.5;
        bPausedRide=false;
        int32 Stage=0;
        for(int32 I=0;I<250000 && !bFinished;++I)
        {
            if(Stage==3) Ok&=TargetGrade()==6.;
            if(Stage==1) Ok&=TargetGrade()==5.;
            if(Stage==0 || Stage==2 || Stage==5) Ok&=TargetGrade()==0.;
            MoveRide(1./60.);
            if(Stage<6 && Metres>=Stops[Stage])
            {
                Times[Stage]=Seconds;
                ++Stage;
                Pose();
            }
        }
        for(int32 I=5;I>0;--I) Times[I]-=Times[I-1];
        Ok&=Stage==6 && bFinished && bPausedRide && Ftp.bValid && Ftp.bComplete &&
            FMath::Abs(Times[0]-600.)<.02 && FMath::Abs(Times[1]-180.)<.5 &&
            FMath::Abs(Times[2]-420.)<.5 && FMath::Abs(Times[3]-1200.)<.02 &&
            FMath::Abs(Times[4]+Times[5]-1200.)<.5 && FMath::Abs(Climbing-Gain)<.01 &&
            FMath::Abs(Ftp.Average()-350.)<1.e-5 && FMath::Abs(Seconds-3600.)<1.;
        UE_LOG(LogTemp,Display,TEXT("FTP LOOP %s | %.3f %.3f %.3f %.3f %.3f %.3f | %.3f s %.2f m %.2f hm %.2f W"),
            Ok?TEXT("PASS"):TEXT("FAIL"),Times[0],Times[1],Times[2],Times[3],Times[4],Times[5],Seconds,Distance,Climbing,Ftp.Estimate());
        ResetRide(WarmEnd);
        bPausedRide=false;
        Power=200.; Speed=WarmEnd/(WarmSeconds-5.);
        while(Metres<RiseEnd && Seconds<600.) MoveRide(.016);
        Ok&=Metres>=RiseEnd && Seconds>180.;
        UE_LOG(LogTemp,Display,TEXT("FTP RISE 200 W %.3f s"),Seconds);
        for(int32 Watts:{0,175,350,500,-1})
        {
            ResetRide(HillStart);
            bPausedRide=false;
            for(int32 I=0;I<100000 && !Ftp.bComplete;++I)
            {
                Power=Watts<0?(Ftp.Elapsed<600.?300.:400.):double(Watts);
                Ok&=TargetGrade()==6.;
                const double Dt=I%2==0?.013:.018;
                MoveRide(Watts<0 && Ftp.Elapsed<600.?FMath::Min(Dt,600.-Ftp.Elapsed):Dt);
            }
            const double Expected=Watts<0?350.:double(Watts);
            Ok&=Ftp.bValid && Ftp.bComplete && Ftp.Elapsed==TestSeconds &&
                FMath::Abs(Ftp.Average()-Expected)<1.e-5 && FMath::Abs(Seconds-1200.)<.02 &&
                FMath::Abs(Metres-Summit)<.15;
            UE_LOG(LogTemp,Display,TEXT("FTP TEST %.3f s %.2f W mean %.2f W estimated"),Ftp.Elapsed,Ftp.Average(),Ftp.Estimate());
        }
        ResetRide(Summit-1.);
        bPausedRide=false;
        for(int32 I=0;I<30;++I) MoveRide(1./60.);
        Ok&=!Ftp.bValid && Ftp.bComplete;
        ResetRide(0.);
        Ok&=Ftp.bValid && !Ftp.bComplete && Ftp.Elapsed==0. && Ftp.Average()==0.;
    }
    UE_LOG(LogTemp,Display,TEXT("FTP CHECK %s"),Ok?TEXT("PASS"):TEXT("FAIL"));
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
}
