#include "BrosteinView.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "RHIGPUReadback.h"
#include "RHICommandList.h"
#include <chrono>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <unistd.h>

// The parent owns a private, per-ride mapping. The render thread never waits
// for AppKit. Drop a frame if Swift is still reading the last one.
namespace DrivHub { void MacRideAudio(); }

namespace BrosteinView
{
    constexpr int Width=1440,Height=810,Bytes=4096+Width*Height*4;
    static int File=-1;
    static uint32* Memory=nullptr;
    static int MouseX=-1,MouseY=-1;
    static FKey Current;
    // The render thread and the game thread use one file description. Keep
    // their nonblocking flock sections disjoint even on platforms where a
    // second successful flock on the same fd does not nest the lock.
    static FCriticalSection Local;
    struct Access
    {
        bool Held=false;
        Access()
        {
            if(!Memory || !Local.TryLock()) return;
            Held=flock(File,LOCK_EX|LOCK_NB)==0;
            if(!Held) Local.Unlock();
        }
        ~Access(){if(Held){flock(File,LOCK_UN);Local.Unlock();}}
    };
    static uint32 Stamp()
    {
        return uint32(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    }

    // The game stays sandboxed without network entitlements. Only validated
    // D2/D3 and G2 frames cross the unused part of the existing 4 KiB header.
    // A slot is consumed once, and stale data cannot open the start gate.
    void SendRide(const FString& Sample)
    {
        const FTCHARToUTF8 SampleBytes(*Sample);
        if(SampleBytes.Length()<1 || SampleBytes.Length()>256) return;
        Access Guard;
        if(!Guard.Held) return;
        Memory[16]=uint32(SampleBytes.Length());
        Memory[18]=Stamp();
        FMemory::Memcpy(Memory+32,SampleBytes.Get(),SampleBytes.Length());
    }

    bool ReadRide(FString& Snapshot)
    {
        Access Guard;
        if(!Guard.Held) return false;
        const uint32 Size=Memory[17];
        Memory[17]=0;
        if(Size<6 || Size>=2048 || Stamp()-Memory[19]>1200) return false;
        const FUTF8ToTCHAR In(reinterpret_cast<const ANSICHAR*>(Memory+128),int32(Size));
        Snapshot=FString(In.Length(),In.Get());
        return true;
    }
    static void Copy(FRHICommandListImmediate& RHICmdList,FViewport* Viewport)
    {
        static TUniquePtr<FRHIGPUTextureReadback> Reader;
        if(!Reader) Reader=MakeUnique<FRHIGPUTextureReadback>(TEXT("Brostein"));
        static bool Pending=false,TenBit=false;
        if(Pending)
        {
            if(!Reader->IsReady()) return;
            int32 Pitch=0;
            void* Bits=Reader->Lock(Pitch);
            Access Guard;
            if(Bits && Pitch>=Width && Guard.Held)
            {
                for(int Y=0;Y<Height;++Y)
                {
                    uint32* Out=Memory+1024+Y*Width;
                    const uint32* In=static_cast<uint32*>(Bits)+Y*Pitch;
                    if(!TenBit) FMemory::Memcpy(Out,In,Width*4);
                    else for(int X=0;X<Width;++X)
                    {
                        const uint32 V=In[X];
                        Out[X]=((V>>2 & 255)<<16) | ((V>>12 & 255)<<8) | (V>>22 & 255);
                    }
                }
                ++Memory[0];
            }
            Reader->Unlock();
            Pending=false;
        }
        FRHITexture* Texture=Viewport->GetRenderTargetTexture().GetReference();
        static int Checks=0;
        if(Checks++==10) UE_LOG(LogTemp,Display,TEXT("Brostein View %dx%d format %d"),Texture?Texture->GetSizeX():0,Texture?Texture->GetSizeY():0,Texture?int(Texture->GetFormat()):-1);
        if(!Texture || Texture->GetSizeX()!=Width || Texture->GetSizeY()!=Height) return;
        TenBit=Texture->GetFormat()==PF_A2B10G10R10;
        if(!TenBit && Texture->GetFormat()!=PF_B8G8R8A8) return;
        Reader->EnqueueCopy(RHICmdList,Texture);
        Pending=true;
    }

    static void Connect()
    {
        const char* Path=std::getenv("BROSTEIN_VIEW");
        if(!Path || !*Path || !GEngine || !GEngine->GameViewport) return;
        File=open(Path,O_RDWR|O_NOFOLLOW|O_CLOEXEC);
        struct stat Info{};
        if(File<0 || fstat(File,&Info) || !S_ISREG(Info.st_mode) || Info.st_size!=Bytes ||
            Info.st_uid!=getuid() || (Info.st_mode&077) || Info.st_nlink!=1) return;
        void* Map=mmap(nullptr,Bytes,PROT_READ|PROT_WRITE,MAP_SHARED,File,0);
        if(Map==MAP_FAILED) return;
        Memory=static_cast<uint32*>(Map);
        GEngine->GameViewport->OnEndDraw().AddLambda([]{
            FViewport* Viewport=GEngine->GameViewport->Viewport;
            if(!Viewport) return;
            ENQUEUE_RENDER_COMMAND(BrosteinFrame)(
                [Viewport](FRHICommandListImmediate& Cmd){Copy(Cmd,Viewport);});
        });
    }

    void Tick(double Seconds,double Distance,double Work,double Climb)
    {
        static bool Started=false;
        if(!Started){Started=true;Connect();}
        if(Memory) DrivHub::MacRideAudio();
        Current=FKey();
        Access Guard;
        if(!Guard.Held) return;
        // Words 20..24 are between the room header and the payload at 32.
        // The final complete frame is consumed only after the child has exited.
        Memory[20]=0;
        if (Seconds>=1. && Seconds<=604800. && Distance>=0. && Distance<=10000000. &&
            Work>=0. && Work<=Seconds*3500. && Climb>=0. && Climb<=1000000.)
        {
            Memory[21]=uint32(Seconds);
            Memory[22]=uint32(Distance+.5);
            Memory[23]=uint32(Work/Seconds+.5);
            Memory[24]=uint32(Climb+.5);
            Memory[20]=1;
        }
        MouseX=int(Memory[1]); MouseY=int(Memory[2]);
        if(Memory[3])
        {
            ANSICHAR Text[32]={};
            FMemory::Memcpy(Text,Memory+4,31);
            Current=FKey(FName(ANSI_TO_TCHAR(Text)));
            Memory[3]=0;
        }
    }

    bool Mouse(APlayerController* PC,float& X,float& Y)
    {
        if(!Memory) return PC->GetMousePosition(X,Y);
        X=float(MouseX); Y=float(MouseY);
        return X>=0 && Y>=0;
    }

    bool Pressed(APlayerController* PC,const FKey& Key)
    {
        return Memory ? Current==Key : PC->WasInputKeyJustPressed(Key);
    }

    bool Fullscreen()
    {
        if(!Memory) return false;
        Access Guard;
        if(Guard.Held) Memory[12]=1;
        return true;
    }
}
