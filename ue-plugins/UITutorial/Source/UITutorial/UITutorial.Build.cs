using UnrealBuildTool;

public class UITutorial : ModuleRules
{
    public UITutorial(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","UMG"});
        PrivateDependencyModuleNames.AddRange(new[] {"Slate","SlateCore","InputCore"});
    }
}
