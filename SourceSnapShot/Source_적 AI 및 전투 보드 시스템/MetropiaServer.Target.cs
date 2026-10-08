/**
 * @class : Metropia
 * @authors : 이창진, 강성근, 이성호
 */

using UnrealBuildTool;
using System.Collections.Generic;

public class MetropiaServerTarget : TargetRules
{
	public MetropiaServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.Add("Metropia");
	}
}
