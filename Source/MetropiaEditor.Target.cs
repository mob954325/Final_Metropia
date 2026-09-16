/**
 * @class : Metropia
 * @authors : 이창진, 강성근, 이성호
 */

using UnrealBuildTool;
using System.Collections.Generic;

public class MetropiaEditorTarget : TargetRules
{
	public MetropiaEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.AddRange(new string[] { "Metropia", "MetropiaEditor" });
	}
}
