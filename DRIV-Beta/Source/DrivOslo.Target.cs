using UnrealBuildTool;
public class DrivOsloTarget : TargetRules
{
    public DrivOsloTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        // Share the installed engine's build environment in both 5.9 and 5.6.
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("DrivOslo");
    }
}
