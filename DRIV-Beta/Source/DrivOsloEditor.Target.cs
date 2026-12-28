using UnrealBuildTool;
public class DrivOsloEditorTarget : TargetRules
{
    public DrivOsloEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        // Share the installed engine's build environment in both 5.9 and 5.6.
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("DrivOslo");
    }
}
