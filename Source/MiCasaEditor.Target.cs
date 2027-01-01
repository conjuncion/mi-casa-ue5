using UnrealBuildTool;

public class MiCasaEditorTarget : TargetRules
{
	public MiCasaEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MiCasa");
	}
}
