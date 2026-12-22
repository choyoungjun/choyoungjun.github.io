using UnrealBuildTool;

public class SCUICore : ModuleRules
{
    public SCUICore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","UMG","SlateCore"});
        PrivateDependencyModuleNames.Add("Slate");
    }
}
