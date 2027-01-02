using UnrealBuildTool;

public class MiCasa : ModuleRules
{
	public MiCasa(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Archivos sueltos: al tocar uno se recompila sólo ese, no los 25 juntos.
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AIModule", "NavigationSystem", "GameplayTags", "GameplayTasks", "PhysicsCore", "UMG", "Slate", "SlateCore", "NetCore", "StateTreeModule", "GameplayStateTreeModule" });
		PublicIncludePaths.Add(ModuleDirectory);
	}
}
