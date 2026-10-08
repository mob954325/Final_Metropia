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
			"DeveloperSettings",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"HTTP",
			"Json",
			"JsonUtilities",
			"Sockets",
			"UMG",
			"CommonUI",
			"Inventory",
			"MoviePlayer",
			"RHI",
			"NakamaAuth",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"Niagara",
			"RenderCore",
			"AnimGraphRuntime",
			"NakamaUnreal",
			"Json",
			"JsonUtilities",
			"PlasticCheats"
		});

		// 에디터에서만 추가 될 플러그인 - 이창진
		if (Target.Type == TargetType.Editor)
		{
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"AssetRegistry",
				"AssetTools",
				"ClassViewer",
				"DesktopPlatform",
				"GameplayTagsEditor",
				"LevelDesignEditTool",
				"PropertyEditor",
				"SourceControl",
				"ToolMenus",
				"UnrealEd",
			});
		}

		// PrivateDependencyModuleNames.Add("OnlineSubsystem");
		// @brief : To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
