using UnrealBuildTool;

public class DrivOslo : ModuleRules
{
    public DrivOslo(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Sockets", "Networking" });
    }
}