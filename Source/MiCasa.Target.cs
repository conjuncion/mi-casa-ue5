using UnrealBuildTool;

public class MiCasaTarget : TargetRules
{
	public MiCasaTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MiCasa");
	}
}
