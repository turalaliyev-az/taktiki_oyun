using UnrealBuildTool;
public class TaktikiEditorTarget : TargetRules
{
	public TaktikiEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "Taktiki", "TaktikiAlet" });
	}
}
