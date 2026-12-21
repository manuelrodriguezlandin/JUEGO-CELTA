// Unreal side of the simulation (ADR 0045): UGalSimSubsystem, its worker thread
// and the Blueprint types. Only this module includes the C interface of the
// core (privately), so game modules depend on GalSimRuntime, never on GalSimCore.
using UnrealBuildTool;

public class GalSimRuntime : ModuleRules
{
	public GalSimRuntime(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] { "GalSimCore", "Json" });
	}
}
