using UnrealBuildTool;
public class JinaloxIslandTarget : TargetRules
{
    public JinaloxIslandTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("JinaloxIsland");
    }
}
