using UnrealBuildTool;

public class CrashReality : ModuleRules
{
    public CrashReality(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore",
            "EnhancedInput", "ChaosVehicles", "ChaosVehiclesCore",
            "PhysicsCore", "ProceduralMeshComponent", "Niagara",
            "GeometryCollectionEngine"
        });
    }
}
