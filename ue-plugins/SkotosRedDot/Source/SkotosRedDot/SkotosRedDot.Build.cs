using UnrealBuildTool;

public class SkotosRedDot : ModuleRules
{
    public SkotosRedDot(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "UMG", "SlateCore" });
        PrivateDependencyModuleNames.Add("Slate");
    }
}
