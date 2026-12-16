// Game target of the Unreal project (ADR 0045). Format of UE 5.x; "Latest" keeps
// the build settings and include order of the engine installed (UE 5.8 checked
// against dev.epicgames.com on 2026-12-16; to be confirmed by the first build).
using UnrealBuildTool;
using System.Collections.Generic;

public class LethesTarget : TargetRules
{
	public LethesTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Lethes");
	}
}
