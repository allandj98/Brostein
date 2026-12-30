#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "DrivMacBridge.h"

namespace DrivMacInput
{
inline Bridge* Current()
{
    static const FString Directory = []() -> FString
    {
        const char* Environment = std::getenv("DRIV_MAC_BRIDGE");
        if (Environment && *Environment) return FString(UTF8_TO_TCHAR(Environment));
        FString Path;
        FParse::Value(FCommandLine::Get(), TEXT("DrivMacBridge="), Path);
        return Path;
    }();
    if (Directory.IsEmpty()) return nullptr;
    // Invalid paths fail closed. No connection to the Windows UDP bridge,
    // synthetic watts or auto-restart after a trainer interruption.
    static Bridge Stream(TCHAR_TO_UTF8(*Directory));
    return &Stream;
}
}
