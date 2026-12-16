// Game module: the scenes and actors of Lethes. The simulation comes from the
// GalSim plugin (module GalSimRuntime); this module never includes c_api.h.
using UnrealBuildTool;

public class Lethes : ModuleRules
{
	public Lethes(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GalSimRuntime" });
	}
}
