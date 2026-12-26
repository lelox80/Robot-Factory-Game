using UnrealBuildTool;

public class FactoryStudio : ModuleRules
{
    public FactoryStudio(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "..", "ProductionContinues"));
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "ProductionContinues", "Slate", "SlateCore",
            "InputCore", "UnrealEd", "LevelEditor", "ToolMenus", "Json", "JsonUtilities",
            "ApplicationCore", "Projects", "EditorFramework"
        });
    }
}
