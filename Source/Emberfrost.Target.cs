using UnrealBuildTool;

public class EmberfrostTarget : TargetRules
{
	public EmberfrostTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Emberfrost");
	}
}
