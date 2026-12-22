using UnrealBuildTool;

public class SCUIInteractionPrompt : ModuleRules
{
    public SCUIInteractionPrompt(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","UMG","SlateCore","SCUICore"});
        PrivateDependencyModuleNames.Add("Slate");
    }
}
