using UnrealBuildTool;

public class ProductionContinues : ModuleRules
{
    public ProductionContinues(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Keep file-local helpers isolated as the number of scenario translation units grows.
        bUseUnity = false;
        if (Target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "PythonScriptPlugin", "UnrealEd" });
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Json", "UMG", "Slate", "SlateCore", "NavigationSystem" });
    }
}
