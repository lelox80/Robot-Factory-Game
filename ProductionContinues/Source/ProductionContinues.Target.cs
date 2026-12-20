using UnrealBuildTool;

public class ProductionContinuesTarget : TargetRules
{
    public ProductionContinuesTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("ProductionContinues");
    }
}
