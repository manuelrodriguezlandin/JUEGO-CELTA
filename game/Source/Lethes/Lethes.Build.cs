// Game module: the scenes and actors of Lethes. The simulation comes from the
// GalSim plugin (module GalSimRuntime); this module never includes c_api.h.
using UnrealBuildTool;

public class Lethes : ModuleRules
{
	public Lethes(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GalSimRuntime" });
		// The layer of U1-U2: the camera of the gestor (Enhanced Input), the places of the relief and the
		// gesture table (Json), the people's walk (NavigationSystem) and the mannequin found by name (AssetRegistry).
		PrivateDependencyModuleNames.AddRange(new string[] { "InputCore", "EnhancedInput", "Json", "NavigationSystem", "AssetRegistry" });
	}
}
