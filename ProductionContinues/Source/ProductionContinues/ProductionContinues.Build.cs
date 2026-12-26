using UnrealBuildTool;

public class ProductionContinues : ModuleRules
{
    public ProductionContinues(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        if (Target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "PythonScriptPlugin", "UnrealEd" });
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Json", "UMG", "Slate", "SlateCore", "NavigationSystem", "ProceduralMeshComponent" });
    }
}
