using UnrealBuildTool;
using System.Collections.Generic;

public class CrashRealityTarget : TargetRules
{
    public CrashRealityTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("CrashReality");
    }
}