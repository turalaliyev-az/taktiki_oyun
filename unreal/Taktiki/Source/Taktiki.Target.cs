using UnrealBuildTool;
public class TaktikiTarget : TargetRules
{
	public TaktikiTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("Taktiki");
	}
}
