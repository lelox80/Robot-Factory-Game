using UnrealBuildTool;

public class ProductionContinues : ModuleRules
{
    public ProductionContinues(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Json", "UMG", "Slate", "SlateCore", "NavigationSystem" });
    }
}
