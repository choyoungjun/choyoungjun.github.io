using UnrealBuildTool;

public class SCUIEnemyHealth : ModuleRules
{
    public SCUIEnemyHealth(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","UMG","SlateCore","SCUICore"});
        PrivateDependencyModuleNames.Add("Slate");
    }
}
