using UnrealBuildTool;
using System.Collections.Generic;

public class MillenniumEditorTarget : TargetRules
{
	public MillenniumEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Millennium");
	}
}
