using UnrealBuildTool;
public class SkotosAutoQA : ModuleRules
{
    public SkotosAutoQA(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","GameplayTags"});
        PrivateDependencyModuleNames.Add("Json");
    }
}
