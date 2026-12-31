#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Manual is explicit. Ordinary demos and photo tours retain their presets.
inline int32 DrivManualWatts()
{
    static const int32 Initial=[]() -> int32 {
        int32 Watts = -1;
        const TCHAR* Args = FCommandLine::Get();
        if (!FParse::Param(Args,TEXT("DrivSensorOnly")) &&
            !FParse::Param(Args,TEXT("DrivTestInput")) &&
            FParse::Value(Args,TEXT("DrivManualWatts="),Watts) &&
            Watts >= 0 && Watts <= 1800) return Watts;
        return -1;
    }();
#if defined(BROSTEIN_TRY50_QA)
    if(Initial>=0 && DrivHub::CoastTest())return 0;
#endif
    return Initial;
}
