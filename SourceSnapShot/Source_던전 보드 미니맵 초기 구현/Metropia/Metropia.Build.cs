/**
 * @brief : 게임 모듈
 * @authors : 이창진, 강성근, 이성호
*/

using UnrealBuildTool;

public class Metropia : ModuleRules
{
	public Metropia(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"HTTP",
			"Json",
			"JsonUtilities",
			"Sockets",
			"UMG",
			"CommonUI",
			"Inventory"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// PrivateDependencyModuleNames.Add("OnlineSubsystem");
		// @brief : To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
