using UnrealBuildTool;

public class DarkatosEditorTarget : TargetRules
{
	public DarkatosEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Darkatos");
	}
}
