using UnrealBuildTool;

public class MiCasa : ModuleRules
{
	public MiCasa(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AIModule", "NavigationSystem", "GameplayTags", "GameplayTasks", "PhysicsCore", "UMG", "Slate", "SlateCore", "NetCore", "StateTreeModule", "GameplayStateTreeModule" });
		PublicIncludePaths.Add(ModuleDirectory);
	}
}
