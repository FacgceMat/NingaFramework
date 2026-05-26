// Ninja Bear Studio Inc., all rights reserved.
using UnrealBuildTool;

public class NinjaCombat : ModuleRules
{
	public NinjaCombat(ReadOnlyTargetRules target) : base(target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new []
		{
			"AIModule",
			"Chooser",
			"ContextualAnimation",
			"Core", 
			"DeveloperSettings",
			"EnhancedInput",
			"GameplayAbilities",
			"GameplayStateTreeModule",
			"GameplayTags",
			"GameplayTasks",
			"MotionWarping",
			"NetCore",
			"Niagara",
			"NinjaCombatActorPool",
			"StateTreeModule",
			"TargetingSystem",
			"UMG"
		});
		
		PrivateDependencyModuleNames.AddRange(new []
		{
			"AnimGraphRuntime",
			"CoreUObject",
			"Engine", 
			"NetCore",
			"Niagara",
			"NinjaCombatCamera",
			"NinjaCombatCore",
			"PhysicsCore",
			"TemplateSequence"
		});

		if (target.Version.MinorVersion < 5)
		{
			PublicDependencyModuleNames.Add("StructUtils");
		}
	}
}
