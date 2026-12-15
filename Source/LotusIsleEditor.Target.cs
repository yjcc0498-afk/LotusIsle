using UnrealBuildTool;
public class LotusIsleEditorTarget : TargetRules
{
    public LotusIsleEditorTarget(TargetInfo Target):base(Target) {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("LotusIsle");
    }
}
