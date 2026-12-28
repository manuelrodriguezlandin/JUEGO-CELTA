// Game module: the scenes and actors of Lethes. The simulation comes from the
// GalSim plugin (module GalSimRuntime); this module never includes c_api.h.
using UnrealBuildTool;

public class Lethes : ModuleRules
{
	public Lethes(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Each file on its own: together, the layout constants of one panel hide those of another, and which files go
		// together changes with every commit (the files not yet committed are always compiled apart).
		bUseUnity = false;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GalSimRuntime" });
		// The layer of U1-U2: the camera of the gestor (Enhanced Input), the places of the relief and the
		// gesture table (Json), the people's walk (NavigationSystem) and the mannequin found by name (AssetRegistry).
		// The interface of U2-U3 (ALethesHud): UMG widgets built in C++, with Slate for the brushes and the fonts.
		PrivateDependencyModuleNames.AddRange(new string[] { "InputCore", "EnhancedInput", "Json", "NavigationSystem", "AssetRegistry",
			"UMG", "Slate", "SlateCore", "ImageCore" });
	}
}
