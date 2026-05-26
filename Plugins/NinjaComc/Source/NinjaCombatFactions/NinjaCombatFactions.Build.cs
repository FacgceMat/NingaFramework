// Ninja Bear Studio Inc., all rights reserved.
using UnrealBuildTool;

public class NinjaCombatFactions : ModuleRules
{
    public NinjaCombatFactions(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new [] 
        {
	        "AIModule",
	        "Core",
	        "GameplayTags",
	        "NetCore",
	        "NinjaCombat"
        });
        
        PrivateDependencyModuleNames.AddRange(new[] 
        {
	        "CoreUObject",
	        "Engine",
	        "GameplayAbilities",
	        "GameplayTasks",
	        "NinjaCombatCore"
        });
    }
}