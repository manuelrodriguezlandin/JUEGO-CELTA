// Editor target of the Unreal project (ADR 0045). See Lethes.Target.cs.
using UnrealBuildTool;
using System.Collections.Generic;

public class LethesEditorTarget : TargetRules
{
	public LethesEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Lethes");
	}
}
