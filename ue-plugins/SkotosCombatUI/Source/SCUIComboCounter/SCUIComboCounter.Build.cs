using UnrealBuildTool;

public class SCUIComboCounter : ModuleRules
{
    public SCUIComboCounter(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","UMG","SlateCore","SCUICore"});
        PrivateDependencyModuleNames.Add("Slate");
    }
}
