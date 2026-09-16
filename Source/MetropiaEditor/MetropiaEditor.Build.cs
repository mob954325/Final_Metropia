/*
 * [260915] 발소리 Animation Modifier용 에디터 모듈 추가
 * [260915] DT2Frag의 FGameplayTag 링크 의존성 추가
*/
// @date 2026-09-15

using UnrealBuildTool;

public class MetropiaEditor : ModuleRules
{
	public MetropiaEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Metropia",
			"Inventory",
			"GameplayTags",
			"AssetRegistry",
			"AssetTools",
			"PropertyEditor",
			"SourceControl",
			"Slate",
			"SlateCore",
			"ToolMenus",
			"UnrealEd",
			"AnimationBlueprintLibrary",
			"AnimationModifiers",
		});
	}
}
