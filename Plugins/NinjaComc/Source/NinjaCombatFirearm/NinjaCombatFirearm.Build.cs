// Ninja Bear Studio Inc., all rights reserved.
using UnrealBuildTool;

public class NinjaCombatFirearm : ModuleRules
{
    public NinjaCombatFirearm(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new [] 
        {
	        "Core",
	        "GameplayAbilities",
	        "GameplayTags",
	        "GameplayTasks",
	        "Niagara",
	        "NinjaCombat",
	        "TargetingSystem"
        });
        
        PrivateDependencyModuleNames.AddRange(new[] 
        {
	        "CoreUObject",
	        "Engine",
	        "GameplayAbilities",
	        "GameplayTasks",
	        "NetCore",
	        "NinjaCombatActorPool",
	        "NinjaCombatCore",
	        "PhysicsCore",
        });
    }
}