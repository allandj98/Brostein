using UnrealBuildTool;

public class DrivOslo : ModuleRules
{
    public DrivOslo(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // One translation unit avoids reloading the large editor PCH per file.
        MinSourceFilesForUnityBuildOverride = 1;
        NumIncludedBytesPerUnityCPPOverride = 768 * 1024;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Sockets", "Networking" });
    }
}