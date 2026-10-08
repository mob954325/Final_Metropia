/**
 * @struct : 게임플레이 태그를 한 군데 모아놓기 위한 싱글톤 컨테이너
 * @authors : 이창진
*/

#include "FMetropiaGameplayTags.h"

FMetropiaGameplayTags FMetropiaGameplayTags::GameplayTags;

namespace MetropiaGameplayTags
{
	static FGameplayTag RequestTag(const TCHAR* TagName)
	{
		return FGameplayTag::RequestGameplayTag(FName(TagName), false);
	}
}

const FMetropiaGameplayTags& FMetropiaGameplayTags::Get()
{
	InitializeGameplyTags();
	return GameplayTags;
}

void FMetropiaGameplayTags::InitializeGameplyTags()
{
	if (GameplayTags.InputTag_LMB.IsValid() &&
		GameplayTags.Montage_Attack_5.IsValid() &&
		GameplayTags.Montage_Interaction.IsValid() &&
		GameplayTags.Montage_Interaction_Start.IsValid() &&
		GameplayTags.Montage_Interaction_Loop.IsValid() &&
		GameplayTags.Montage_Interaction_End.IsValid() &&
		GameplayTags.State_HeavyAttack.IsValid() &&
		GameplayTags.State_Interaction.IsValid())
	{
		return;
	}

	GameplayTags.Montage_Attack_1 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.1"));
	GameplayTags.Montage_Attack_2 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.2"));
	GameplayTags.Montage_Attack_3 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.3"));
	GameplayTags.Montage_Attack_4 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.4"));
	GameplayTags.Montage_Attack_5 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.5"));
	GameplayTags.Montage_Roll = MetropiaGameplayTags::RequestTag(TEXT("Montage.Roll"));
	GameplayTags.Montage_Interaction = MetropiaGameplayTags::RequestTag(TEXT("Montage.Interaction"));
	/**
	 * @brief : 상호작용 몽타주를 Start / Loop / End 단계로 나눠 초기화합니다
	 * @details :
	 * 상호작용 컴포넌트의 InteractionMontages 배열과 Ability의 기본 조회 태그가 이 구분을 기준으로 동작합니다
	 */
	GameplayTags.Montage_Interaction_Start = MetropiaGameplayTags::RequestTag(TEXT("Montage.Interaction.Start"));
	GameplayTags.Montage_Interaction_Loop = MetropiaGameplayTags::RequestTag(TEXT("Montage.Interaction.Loop"));
	GameplayTags.Montage_Interaction_End = MetropiaGameplayTags::RequestTag(TEXT("Montage.Interaction.End"));

	GameplayTags.CombatSocket_Weapon = MetropiaGameplayTags::RequestTag(TEXT("CombatSocket.Weapon"));
	GameplayTags.CombatSocket_RightHand = MetropiaGameplayTags::RequestTag(TEXT("CombatSocket.RightHand"));
	GameplayTags.CombatSocket_LeftHand = MetropiaGameplayTags::RequestTag(TEXT("CombatSocket.LeftHand"));

	/**
	 * Input Tags
	 */

	GameplayTags.InputTag_LMB = MetropiaGameplayTags::RequestTag(TEXT("InputTag.LMB"));
	GameplayTags.InputTag_RMB = MetropiaGameplayTags::RequestTag(TEXT("InputTag.RMB"));
	GameplayTags.InputTag_F = MetropiaGameplayTags::RequestTag(TEXT("InputTag.F"));
	GameplayTags.InputTag_T = MetropiaGameplayTags::RequestTag(TEXT("InputTag.T"));
	GameplayTags.InputTag_M = MetropiaGameplayTags::RequestTag(TEXT("InputTag.M"));

	/**
	* Player Tags
	*/

	GameplayTags.Player_CursorTrace = MetropiaGameplayTags::RequestTag(TEXT("Player.CursorTrace"));
	GameplayTags.Player_InputHeld = MetropiaGameplayTags::RequestTag(TEXT("Player.InputHeld"));
	GameplayTags.Player_InputPressed = MetropiaGameplayTags::RequestTag(TEXT("Player.InputPressed"));
	GameplayTags.Player_InputReleased = MetropiaGameplayTags::RequestTag(TEXT("Player.InputReleased"));
	GameplayTags.State_Rolling = MetropiaGameplayTags::RequestTag(TEXT("State.Rolling"));
	GameplayTags.State_HeavyAttack = MetropiaGameplayTags::RequestTag(TEXT("State.HeavyAttack"));
	GameplayTags.State_Interaction = MetropiaGameplayTags::RequestTag(TEXT("State.Interaction"));
	GameplayTags.GameplayCue_FireBlast = MetropiaGameplayTags::RequestTag(TEXT("GameplayCue.FireBlast"));
}
