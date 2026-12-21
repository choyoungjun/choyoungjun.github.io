using UnrealBuildTool;

public class WorldDirectionDecalEditor : ModuleRules
{
    public WorldDirectionDecalEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "UnrealEd", "AssetRegistry", "MaterialEditor"
        });
    }
}
