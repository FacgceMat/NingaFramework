// Ninja Bear Studio Inc., all rights reserved.
using UnrealBuildTool;

public class NinjaCombatInventory : ModuleRules
{
    public NinjaCombatInventory(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new [] 
        {
	        "Core",
	        "GameplayTags",	
	        "NinjaCombat",
	        "NinjaCombatFirearm"
        });
        
        PrivateDependencyModuleNames.AddRange(new[] 
        {
	        "CoreUObject",
	        "Engine",
	        "GameplayAbilities",
	        "GameplayTasks",
	        "NetCore",
	        "NinjaCombatCore"
        });
        
        AddVersionBasedDependencies(target);
    }
    
    /** Adds dependencies that require certain engine versions. */
    public void AddVersionBasedDependencies(ReadOnlyTargetRules target)
    {
	    if (target.Version is { MajorVersion: 5, MinorVersion: < 5 })
	    {
		    PublicDependencyModuleNames.Add("StructUtils");
		    PublicDependencyModuleNames.Add("StructUtilsEngine");
	    }
    }
}