using UnrealBuildTool;

public class ProductionContinuesEditorTarget : TargetRules
{
    public ProductionContinuesEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("ProductionContinues");
        ExtraModuleNames.Add("FactoryStudio");
    }
}
