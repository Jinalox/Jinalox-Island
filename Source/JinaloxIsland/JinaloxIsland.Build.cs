using UnrealBuildTool;
public class JinaloxIsland : ModuleRules
{
    public JinaloxIsland(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent" });
    }
}
