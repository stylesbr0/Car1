using UnrealBuildTool;

public class StormfrayEditorTarget : TargetRules
{
	public StormfrayEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Stormfray");
	}
}
