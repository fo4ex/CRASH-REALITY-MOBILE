using UnrealBuildTool;
using System.Collections.Generic;

public class CrashRealityEditorTarget : TargetRules
{
    public CrashRealityEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("CrashReality");
    }
}