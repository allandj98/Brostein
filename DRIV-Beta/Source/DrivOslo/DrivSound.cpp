#include "DrivGameMode.h"
#include "U3Settings.h"
#include "U3Mix.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace DrivForest
{
    constexpr int32 FrameBytes=2*sizeof(int16);
    static FString AuditFile(){return FPaths::ProjectSavedDir()/TEXT("U3-sound.pcm");}

    // Perceptual falloff from a source position in world centimetres.
    // Both angular gain and distance use the live camera, including cuts.
    struct FSource
    {
        FVector Origin,Right,Forward;
        FU3Mix::Feed Car,Pack,Fans;
        double Range=0.;
        uintptr_t Key=0;
        void Hear(const FVector& Place, FU3Mix::Feed& Bus, double Radius, uintptr_t Id=0){
            const FVector Delta=(Place-Origin)*.01;
            const double Distance=Delta.Size();
            if(Distance>Radius*18.)return;
            const FVector Axis=Delta/FMath::Max(1.,Distance);
            const double Level=(.91+.09*FVector::DotProduct(Axis,Forward))/
                               (1.+FMath::Square(Distance/Radius));
            if(Level<=Bus.Level)return;
            Bus.Level=Level;Bus.Pan=.76*FVector::DotProduct(Axis,Right);
            if(Id){Range=Distance;Key=Id;}
        }
        void Vehicle(const UProceduralMeshComponent* Mesh){
            if(IsValid(Mesh) && Mesh->IsVisible())
                Hear(Mesh->GetComponentLocation()+FVector(0.,0.,68.),Car,9.,reinterpret_cast<uintptr_t>(Mesh));
        }
        void Riders(const UProceduralMeshComponent* Mesh){
            if(IsValid(Mesh) && Mesh->IsVisible() && !Mesh->bHiddenInGame)
                Hear(Mesh->GetComponentLocation()+FVector(0.,0.,58.),Pack,5.);
        }
        void Cheer(const UProceduralMeshComponent* Mesh){
            if(IsValid(Mesh) && Mesh->IsVisible())Hear(Mesh->GetComponentLocation(),Fans,11.);
        }
    };
}

void ADrivPawn::StartForest()
{
    StopForest();
    FString User;
    const bool Audit=bShowcase && !bQuickShots && CaptureLimit>0 && CaptureHz>0 &&
        FParse::Param(FCommandLine::Get(),TEXT("U3SoundAudit")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
        FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User) && !User.IsEmpty();
    if(!Audit && FParse::Param(FCommandLine::Get(),TEXT("nosound")))return;
    U3Mix=MakeShared<FU3Mix>();
    U3Mix->Audit=Audit;
    // The original ambient bed remains optional. A corrupt asset can never
    // suppress the bicycle, training signals, or the rest of the soundscape.
    if(!bTrack && !InSpain()){
        const FString File=FPaths::ProjectContentDir()/TEXT("DrivData/forest.pcm");
        if(!FFileHelper::LoadFileToArray(ForestPCM,*File) || ForestPCM.Num()<4096 ||
           ForestPCM.Num()%DrivForest::FrameBytes!=0)ForestPCM.Empty();
    }
    if(Audit)return;
    ForestWave=NewObject<USoundWaveProcedural>(this);
    ForestWave->SetSampleRate(FU3Mix::Rate);
    ForestWave->NumChannels=2;
    ForestWave->Duration=INDEFINITELY_LOOPING_DURATION;
    ForestWave->bLooping=false;
    ForestAudio=UGameplayStatics::CreateSound2D(this,ForestWave.Get(),1.f,1.f,0.f,nullptr,false,false);
    if(!ForestAudio){StopForest();return;}
    UpdateForest();
}

void ADrivPawn::U3TrainingCue(bool End)
{
    if(U3Mix && !bMuted && !bPausedRide && bDataReady)U3Mix->Cue(End);
}

void ADrivPawn::UpdateForest()
{
    if(!U3Mix || !Cam || !Rider)return;
    FU3Mix& Mix=*U3Mix;
    if(!Mix.Audit && (!IsValid(ForestAudio.Get()) || !IsValid(ForestWave.Get())))return;
    if(bMuted || bPausedRide || !bDataReady){
        if(bForestStarted && !bForestPaused){
            ForestAudio->SetPaused(true);
            bForestPaused=true;
        }
        return;
    }
    if(Mix.Audit && CaptureN<=Mix.Captured)return;
    auto& C=Mix.In;
    const auto& Settings=U3::Get();
    for(int32 J=0;J<9;++J)C.Bus[J]=FU3Mix::Unit(Settings.Volume[J]);
    C.Speed=FMath::Clamp(Speed,0.,36.);
    C.Rpm=FMath::Clamp(Rpm,0.,240.);
    C.Drive=FMath::Clamp(Drive.Rpm,0.,240.);
    C.Standing=Effort.Stance(0);
    C.Load=FU3Mix::Unit(Power/490.);
    C.Bike=Session.Bike.AeroPct>=19.?2:Session.Bike.Kg>8.5?1:0;
    C.Track=bTrack; C.Gravel=OnGravel() || OnCobbles(); C.Spanish=InSpain();
    C.Rain=Settings.Rain;C.Wet=Settings.Wet;C.Night=Settings.Night;
    C.Wind=FMath::Abs(Atmos.Headwind);
    const double S=Metres,End=RouteLength(),Nearest=FMath::Min(S,End-S);
    auto Around=[S](double Centre,double Radius){return 1.-FMath::SmoothStep(.18*Radius,Radius,FMath::Abs(S-Centre));};
    const double Ring=bFree && Roam.Current==7?(Roam.Reverse?End-S:S):
        Tour.Active?Tour.RingAt(S,bReturning):bRing3?S:-1.;
    const double Lyse=bReverse?End-S:S;
    auto Inside=[](double D,double A,double B){
        return FMath::SmoothStep(A-12.,A+10.,D)*(1.-FMath::SmoothStep(B-8.,B+14.,D));
    };
    C.Hall=bTrack?1.:bHamar?1.-FMath::SmoothStep(63.,125.,Nearest):0.;
    C.Bore=bLyse?Inside(Lyse,1940.,3040.):Ring>=0.?Inside(Ring,4798.,4840.)+Inside(Ring,6478.,6972.)+
        Inside(Ring,10320.,Tour.Active?11670.:11642.)+(Tour.Active?Inside(Ring,13092.,13228.):0.):0.;
    C.Bore=FMath::Max(C.Bore,FU3Mix::Unit(Settings.Shelter-C.Hall));
    const double Alt=ElevationAt(S);
    C.High=FMath::SmoothStep(350.,920.,Alt);
    C.City=bRing3 || Ring>=0.?1.:bHamar?1.-FMath::SmoothStep(1800.,4000.,Nearest):
        bMaridalen?1.-FMath::SmoothStep(820.,1240.,Nearest):bDawn?(S<12060. || S>28020.?1.:0.):
        bFree?.66:bValley?Inside(S,18100.,22830.):IsTryvann()?1.-FMath::SmoothStep(150.,1700.,S):0.;
    if(InSpain() && SpainBytes.Num()>=16){
        // Read the imported curb flags around the listener to estimate
        // street density. No synthetic stations are written into the route.
        const int32 Count=FMath::Min(Path.Num()-1,(SpainBytes.Num()-12)/4);
        int32 Kerbs=0;
        for(int32 J=-16;J<=16 && Count>0;++J){
            const int32 Index=(int32(S*.5)+J+Count)%Count;
            const uint8* Row=SpainBytes.GetData()+12+Index*4;
            if(Row[1]==1 || Row[2]==1)++Kerbs;
        }
        C.City=FMath::SmoothStep(1.,23.,double(Kerbs));
    }
    C.Stream=bMaridalen?Around(4300.,160.)+Around(13366.,160.):bValley?Around(Valley.Skanse,210.):
        bLyse?Inside(Lyse,460.,1390.):0.;
    C.Shore=InSpain()?(1.-FMath::SmoothStep(6.,27.,Alt)):
        bDawn?Inside(S,19600.,25800.):bLyse?1.-FMath::SmoothStep(65.,380.,Lyse):0.;
    C.Farm=bMaridalen?Around(12200.,114.):bValley?Around(5830.,125.):bDawn?Around(18750.,105.):0.;
    C.Cafe=InSpain()?C.City*.53:bMaridalen?Around(8416.,43.):IsTryvann()?Around(1950.,45.):
        bDawn?Around(18224.,40.):bValley?Around(553.,42.):bRing3?Around(3080.,42.):0.;
    if(InNetwork()){
        C.City=Network->City?.78:0.;C.Shore=1.-FMath::SmoothStep(4.,48.,Alt);
        C.Stream=1.-FMath::SmoothStep(25.,440.,FMath::Abs(Network->Waterfall-Metres));
    }
    C.Forest=(1.-.78*C.City)*(1.-.78*C.High);
    DrivForest::FSource Hearing{Cam->GetComponentLocation(),Cam->GetRightVector(),Cam->GetForwardVector(),{},{},{}};
    const FVector BikeDelta=(Rider->GetComponentLocation()+FVector(0.,0.,76.)-Hearing.Origin)*.01;
    C.Near=.21+.93/(1.+.024*BikeDelta.SizeSquared());
    C.BikePan=.46*FVector::DotProduct(BikeDelta/FMath::Max(1.,BikeDelta.Size()),Hearing.Right);
    FVector Car=FVector::ZeroVector,Verge=Car;
    if(Traffic.SoundCar(Car))Hearing.Hear(Car,Hearing.Car,8.,1);
    if(Traffic.VergeCar(Verge))Hearing.Hear(Verge,Hearing.Car,9.,2);
    if(bHamar && HamarActors.Num()>=4){
        Hearing.Vehicle(HamarActors[2].Get());
        Hearing.Vehicle(HamarActors[3].Get());
    }
    const auto& Region=Tour.Active?Tour.East:Valley;
    if(Ring>=0.)for(const auto& Unit:Region.Fleet)Hearing.Vehicle(Unit.Body.Get());
    for(const auto& Other:Pacers)Hearing.Riders(Other.Get());
    for(const auto& Fan:SignHolders)Hearing.Cheer(Fan.Get());
    for(const auto& Fan:Region.Fans)Hearing.Cheer(Fan.Get());
    C.Pack=Hearing.Pack;
    C.Car=Hearing.Car;
    C.Crowd=InNetwork()?(Network->City?.27+.71*(1.-FMath::SmoothStep(15.,420.,RouteLength()-Metres)):.57*(1.-FMath::SmoothStep(5.,94.,RouteLength()-Metres))):InFlanders()?FlandersCrowd():bTrack?.28:Hearing.Fans.Level;
    if(InNetwork() && Network->French){
        const auto& N=*Network;
        const auto& Surface=N.At(S);
        C.Pavement=Surface.Rock>0?.37+.135*Surface.Rock:0.;
        C.City=N.Map==TEXT("paris48")?.92:Surface.Zone==TEXT("town")?.73:0.;
        C.Shore=N.Map==TEXT("azur48")?C.Shore:0.;
        C.Cafe=Surface.Zone==TEXT("medtown") || Surface.Zone==TEXT("city")?.72:0.;
        C.Crowd=N.FrRace?FMath::Max(C.City*.42,C.Crowd):0.;
        auto RingBell=[&](double Offset48){
            if(Offset48>=0. && Offset48<14. && Speed>.1)
                C.Chime=FMath::Max(C.Chime,FMath::Exp(-.33*Offset48));
        };
        for(const auto& Mark:N.Places){
            if(Mark.Kind==TEXT("bell"))RingBell(S-Mark.S);
            if(Mark.Kind==TEXT("hairpin") && Mark.Name==TEXT("Virage 7") && N.FrRace){
                C.Crowd=FMath::Max(C.Crowd,1.-FMath::SmoothStep(8.,88.,FMath::Abs(Mark.S-S)));
                if(FMath::Abs(S-Mark.S)<62.)C.Chime=.61*FMath::Exp(-5.*FMath::Fmod(Seconds,.49));
            }
        }
        for(const auto& T:N.Times)if(T.Key.StartsWith(TEXT("lap-")) && T.B>=RouteLength()-.5)RingBell(S-T.A);
    }
    C.CrowdPan=Hearing.Fans.Pan;
    const double Dt=Seconds-Mix.LastTime;
    const bool Joined=Mix.Started && Dt>0. && Dt<.34 && FMath::Abs(S-Mix.LastDistance)<16.;
    if(Joined){
        const double Slow=(Mix.LastSpeed-Speed)/Dt-9.80665*Grade*.01;
        C.Brake=FMath::SmoothStep(.62,2.42,Slow)*FU3Mix::Unit(Speed/4.);
        if(Mix.LastGear>0 && Session.TrainerGear>0 && Mix.LastGear!=Session.TrainerGear)Mix.ShiftLevel=1.;
        if(Session.Stream.U2Kind<0 && !Mix.Finished && ClimbTimer.bFinished)U3TrainingCue(true);
        else if(Session.Stream.U2Kind<0 && !Mix.Running && ClimbTimer.bRunning)U3TrainingCue(false);
        if(Hearing.Key && Hearing.Key==Mix.CarKey){
            const double Radial=FMath::Clamp((Hearing.Range-Mix.LastCarDistance)/Dt,-49.,49.);
            C.Car.Pitch=343./(343.+Radial);
        }
    }else if(Dt!=0.)C.Brake=0.;
    if(Session.Stream.U2Kind<0 && Mix.Started && Lap>Mix.LastLap && Dt>0. && Dt<.34)U3TrainingCue(true);
    Mix.Started=true; Mix.LastTime=Seconds; Mix.LastSpeed=Speed; Mix.LastDistance=S;
    Mix.LastGear=Session.TrainerGear; Mix.LastLap=Lap; Mix.Running=ClimbTimer.bRunning;
    Mix.Finished=ClimbTimer.bFinished;Mix.CarKey=Hearing.Key;Mix.LastCarDistance=Hearing.Range;

    // Keep ~93 ms in the UE queue, rather than queuing a second and a half
    // of stale gear, rain and road data. Every fill has a strict upper bound.
    using namespace DrivForest;
    int32 Needed=0;
    if(Mix.Audit){
        Needed=int32((int64(CaptureN)*FU3Mix::Rate)/CaptureHz-(int64(CaptureN-1)*FU3Mix::Rate)/CaptureHz);
    }else{
        Needed=4*FU3Mix::Block-ForestWave->GetAvailableAudioByteCount()/FrameBytes;
    }
    int16 SamplesOut[FU3Mix::Block*2];
    while(Needed>0){
        int32 Frames=FMath::Min(Needed,FU3Mix::Block);
        const int16* Ambient=nullptr;
        if(!ForestPCM.IsEmpty()){
            Frames=FMath::Min(Frames,(ForestPCM.Num()-ForestCursor)/FrameBytes);
            Ambient=reinterpret_cast<const int16*>(ForestPCM.GetData()+ForestCursor);
            ForestCursor=(ForestCursor+Frames*FrameBytes)%ForestPCM.Num();
        }
        Mix.Render(SamplesOut,Frames,Ambient);
        Atmos.Sound(SamplesOut,Frames,FU3Mix::Rate);
        const uint8* Bytes=reinterpret_cast<const uint8*>(SamplesOut);
        if(Mix.Audit){
            const uint32 Flags=Mix.Captured?uint32(FILEWRITE_Append):0u;
            if(!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Bytes,Frames*FrameBytes),
                *AuditFile(),&IFileManager::Get(),Flags)){U3Mix.Reset();return;}
            Mix.Captured=CaptureN;
        }else ForestWave->QueueAudio(Bytes,Frames*FrameBytes);
        Needed-=Frames;
    }
    if(Mix.Audit)return;
    if(!bForestStarted){ForestAudio->FadeIn(.25f,1.f,0.f);bForestStarted=true;}
    else if(bForestPaused){ForestAudio->SetPaused(false);bForestPaused=false;}
}

void FOsloWeather::Sound(int16* Frames,int Count,int Rate)
{
    // Preserve the two existing scripted Oslo horns, respecting both gains.
    if(!Active || !Frames || Rate<=0 || AudioHorn<=0.)return;
    const auto& Settings=U3::Get();
    const double Level=Settings.Volume[0]*Settings.Volume[4];
    const bool Ship=HornType==1;
    for(int I=0;I<Count && AudioHorn>0.;++I){
        const double Age=(Ship?1.42:.48)-AudioHorn;
        const double Fade=FMath::SmoothStep(0.,.06,Age)*FMath::SmoothStep(0.,.135,AudioHorn);
        const double Phase=UE_TWO_PI*Age*(Ship?139.:388.);
        const double Horn=Level*Fade*(Ship?1140.:920.)*(std::sin(Phase)+.47*std::sin(Phase*1.208)+.21*std::sin(Phase*2.));
        AudioHorn-=1./Rate;
        for(int J=0;J<2;++J){
            int16& Sample=Frames[2*I+J];
            Sample=int16(FMath::Clamp(Sample+Horn,-32000.,32000.));
        }
    }
}

void ADrivPawn::StopForest()
{
    if(IsValid(ForestAudio.Get())){
        ForestAudio->Stop();
        ForestAudio->DestroyComponent();
    }
    U3Mix.Reset();
    ForestAudio=nullptr;
    ForestWave=nullptr;
    ForestPCM.Empty();
    ForestCursor=0;
    bForestStarted=false;
    bForestPaused=false;
}
