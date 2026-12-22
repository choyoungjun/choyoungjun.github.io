using UnrealBuildTool;

public class SCUIBuffDebuff : ModuleRules
{
    public SCUIBuffDebuff(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","UMG","SlateCore","SCUICore"});
        PrivateDependencyModuleNames.Add("Slate");
    }
}
