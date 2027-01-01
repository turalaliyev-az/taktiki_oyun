using UnrealBuildTool;
/// Material və modelləri hazırlayan, xəritəni quran alət. Oyuna daxil deyil.
public class TaktikiAlet : ModuleRules
{
	public TaktikiAlet(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UnrealEd", "Taktiki", "MeshDescription", "GeometryCore", "StaticMeshDescription", "SkeletalMeshDescription", "MaterialEditor", "AssetTools", "AssetRegistry", "Json", "ImageCore", "InterchangeCore", "InterchangeEngine", "InterchangePipelines", "InterchangeFactoryNodes", "NavigationSystem", "PhysicsCore", "AnimationCore", "PhysicsUtilities", "RHI", "RenderCore" });
	}
}
