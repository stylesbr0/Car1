using UnrealBuildTool;

public class EmberfrostEditorTarget : TargetRules
{
	public EmberfrostEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Emberfrost");
	}
}
