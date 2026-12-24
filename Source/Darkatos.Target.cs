using UnrealBuildTool;

public class DarkatosTarget : TargetRules
{
	public DarkatosTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Darkatos");
	}
}
