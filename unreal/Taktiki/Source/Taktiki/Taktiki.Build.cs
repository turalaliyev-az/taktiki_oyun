using UnrealBuildTool;
public class Taktiki : ModuleRules
{
	public Taktiki(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AIModule", "NavigationSystem", "PhysicsCore", "RenderCore", "RHI", "Slate", "SlateCore", "ApplicationCore", "NetCore", "Sockets", "Networking", "Voice", "AssetRegistry", "OnlineSubsystemUtils", "SSL", "GeometryCore" });
		AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenSSL"); // internet otağı: kanalın TLS-i
	}
}
