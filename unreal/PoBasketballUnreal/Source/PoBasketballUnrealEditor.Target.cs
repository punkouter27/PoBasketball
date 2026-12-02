using UnrealBuildTool;
using System.Collections.Generic;

public class PoBasketballUnrealEditorTarget : TargetRules
{
	public PoBasketballUnrealEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("PoBasketballUnreal");
		ExtraModuleNames.Add("PoBasketballUnrealEditor");
	}
}
