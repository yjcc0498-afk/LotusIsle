using UnrealBuildTool;
public class LotusIsleTarget : TargetRules
{
    public LotusIsleTarget(TargetInfo Target):base(Target) {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("LotusIsle");
    }
}
