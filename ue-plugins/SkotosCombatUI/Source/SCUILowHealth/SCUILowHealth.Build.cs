using UnrealBuildTool;

public class SCUILowHealth : ModuleRules
{
    public SCUILowHealth(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","UMG","SlateCore","SCUICore"});
        PrivateDependencyModuleNames.Add("Slate");
    }
}
