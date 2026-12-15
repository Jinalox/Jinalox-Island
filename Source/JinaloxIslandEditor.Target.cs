using UnrealBuildTool;
public class JinaloxIslandEditorTarget : TargetRules
{
    public JinaloxIslandEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("JinaloxIsland");
    }
}
