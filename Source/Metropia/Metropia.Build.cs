/*
* [261105] 모니터 정보 조회용 ApplicationCore 의존성 추가
* @date 2026-11-05
*/
/*
* [260915] 발소리 Anim Modifier용 에디터 모듈 추가
* [260915] 런타임 모듈의 Animation Modifier 의존성 분리
* [261002] 결과창 영상 재생용 MediaAssets 의존성 추가
* [261027] 배경 손님 Detour Crowd용 AIModule 의존성 명시
* [261030] 손님 리타게팅 테스트용 IKRig 의존성 추가
* @date 2026-10-02
*/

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
			"EngineCameras", // KAN-603 카메라 쉐이크 합성/파형 오실레이터 패턴 ( 260909 )
			"MovieScene",
			"LevelSequence",
			"NavigationSystem",
			"AIModule", // 배경 손님 Detour Crowd 에이전트 ( 261027 )
			"CableComponent"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"ApplicationCore",
			"Niagara",
			"RenderCore",
			"AnimGraphRuntime",
			"IKRig", // 손님 리타게팅 테스트 액터가 IK Retargeter를 런타임에 실행 ( 261030 )
			"NakamaUnreal",
			"Json",
			"JsonUtilities",
			"PlasticCheats",
			"MovieSceneTracks",
			"MediaAssets", // 결과창 경로 영상 재생 ( 261002 )
			"ProceduralMeshComponent" // 열차 창문 파괴 연출 ( 261026 )
		});

		// 에디터에서만 추가 될 플러그인 - 이창진
		if (Target.Type == TargetType.Editor)
		{
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"AssetRegistry",
				"AssetTools",
				"NiagaraEditor",
				"ClassViewer",
				"DesktopPlatform",
				"GameplayTagsEditor",
				"LevelDesignEditTool",
				"PropertyEditor",
				"SourceControl",
				"ToolMenus",
				"UnrealEd",
				// 애님 블루프린트 그래프 노드 편집(로컬 도구 MetropiaAnimGraphSetupLibrary) ( 261022 : KAN-1031 )
				"AnimGraph",
				"BlueprintGraph"
			});
		}

		// PrivateDependencyModuleNames.Add("OnlineSubsystem");
		// @brief : To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
