/**
 * @struct : 게임플레이 태그를 한 군데 모아놓기 위한 싱글톤 컨테이너
 * @authors : 이창진
 * [260714] 명중 이펙트 GameplayCue 태그 2종 추가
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
		GameplayTags.InputTag_R.IsValid() &&
		GameplayTags.InputTag_UI_ShowSystemMenu.IsValid() &&
		GameplayTags.Montage_Attack_5.IsValid() &&
		GameplayTags.Montage_Reload.IsValid() &&
		GameplayTags.Montage_Interaction.IsValid() &&
		GameplayTags.Montage_Interaction_Start.IsValid() &&
		GameplayTags.Montage_Interaction_Loop.IsValid() &&
		GameplayTags.Montage_Interaction_End.IsValid() &&
		GameplayTags.State_HeavyAttack.IsValid() &&
		GameplayTags.State_Interaction.IsValid() &&
		GameplayTags.State_Reloading.IsValid() &&
		GameplayTags.State_Aiming.IsValid())
	{
		return;
	}

	GameplayTags.Montage_Attack_1 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.1"));
	GameplayTags.Montage_Attack_2 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.2"));
	GameplayTags.Montage_Attack_3 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.3"));
	GameplayTags.Montage_Attack_4 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.4"));
	GameplayTags.Montage_Attack_5 = MetropiaGameplayTags::RequestTag(TEXT("Montage.Attack.5"));
	GameplayTags.Montage_Roll = MetropiaGameplayTags::RequestTag(TEXT("Montage.Roll"));
	GameplayTags.Montage_Reload = MetropiaGameplayTags::RequestTag(TEXT("Montage.Reload"));
	GameplayTags.Montage_HealthPotion = MetropiaGameplayTags::RequestTag(TEXT("Montage.HealthPotion"));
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
	GameplayTags.InputTag_R = MetropiaGameplayTags::RequestTag(TEXT("InputTag.R"));
	GameplayTags.InputTag_F = MetropiaGameplayTags::RequestTag(TEXT("InputTag.F"));
	GameplayTags.InputTag_T = MetropiaGameplayTags::RequestTag(TEXT("InputTag.T"));
	GameplayTags.InputTag_M = MetropiaGameplayTags::RequestTag(TEXT("InputTag.M"));
	GameplayTags.InputTag_I = MetropiaGameplayTags::RequestTag(TEXT("InputTag.I"));
	GameplayTags.InputTag_Q = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Q"));
	GameplayTags.InputTag_2 = MetropiaGameplayTags::RequestTag(TEXT("InputTag.2"));
	GameplayTags.InputTag_3 = MetropiaGameplayTags::RequestTag(TEXT("InputTag.3"));
	GameplayTags.InputTag_4 = MetropiaGameplayTags::RequestTag(TEXT("InputTag.4"));
	GameplayTags.InputTag_Shift = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Shift"));
	GameplayTags.InputTag_Cooking_Interact = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Cooking.Interact"));
	GameplayTags.InputTag_Cooking_Throw = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Cooking.Throw"));

	/**
	 * UI Input
	 */
	GameplayTags.InputTag_UI_ShowSystemMenu = MetropiaGameplayTags::RequestTag(TEXT("InputTag.UI.ShowSystemMenu"));
	
	/**
	 * Inventory Input
	 */
	GameplayTags.InputTag_Inventory_Enter = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Inventory.Enter"));
	GameplayTags.InputTag_Inventory_ESC = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Inventory.ESC"));
	GameplayTags.InputTag_Inventory_I = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Inventory.I"));
	GameplayTags.InputTag_Inventory_LMB = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Inventory.LMB"));
	GameplayTags.InputTag_Inventory_RMB = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Inventory.RMB"));
	GameplayTags.InputTag_Inventory_Shift = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Inventory.Shift"));
	GameplayTags.InputTag_Inventory_Tab = MetropiaGameplayTags::RequestTag(TEXT("InputTag.Inventory.Tab"));
	
	/**
	 * BattleBoard Input
	 */
	GameplayTags.InputTag_BattleBoard_LMB = MetropiaGameplayTags::RequestTag(TEXT("InputTag.BattleBoard.LMB"));
	GameplayTags.InputTag_BattleBoard_M = MetropiaGameplayTags::RequestTag(TEXT("InputTag.BattleBoard.M"));

	/**
	* Player Tags
	*/

	GameplayTags.Player_CursorTrace = MetropiaGameplayTags::RequestTag(TEXT("Player.CursorTrace"));
	GameplayTags.Player_InputHeld = MetropiaGameplayTags::RequestTag(TEXT("Player.InputHeld"));
	GameplayTags.Player_InputPressed = MetropiaGameplayTags::RequestTag(TEXT("Player.InputPressed"));
	GameplayTags.Player_InputReleased = MetropiaGameplayTags::RequestTag(TEXT("Player.InputReleased"));
	GameplayTags.State_Rolling = MetropiaGameplayTags::RequestTag(TEXT("State.Rolling"));
	GameplayTags.State_SkillCasting = MetropiaGameplayTags::RequestTag(TEXT("State.SkillCasting"));
	GameplayTags.State_SkillTargeting = MetropiaGameplayTags::RequestTag(TEXT("State.SkillTargeting"));
	GameplayTags.State_BattleResultOpen = MetropiaGameplayTags::RequestTag(TEXT("State.BattleResultOpen"));
	GameplayTags.State_HeavyAttack = MetropiaGameplayTags::RequestTag(TEXT("State.HeavyAttack"));
	GameplayTags.State_Interaction = MetropiaGameplayTags::RequestTag(TEXT("State.Interaction"));
	GameplayTags.State_Reloading = MetropiaGameplayTags::RequestTag(TEXT("State.Reloading"));
	GameplayTags.State_UsingHealthPotion = MetropiaGameplayTags::RequestTag(TEXT("State.UsingHealthPotion"));
	GameplayTags.State_Aiming = MetropiaGameplayTags::RequestTag(TEXT("State.Aiming"));
	GameplayTags.State_Running = MetropiaGameplayTags::RequestTag(TEXT("State.Running"));
	GameplayTags.GameplayCue_FireBlast = MetropiaGameplayTags::RequestTag(TEXT("GameplayCue.FireBlast"));
	GameplayTags.GameplayCue_HitEffect_Impact = MetropiaGameplayTags::RequestTag(TEXT("GameplayCue.HitEffect.Impact"));
	GameplayTags.GameplayCue_HitEffect_CriticalImpact = MetropiaGameplayTags::RequestTag(TEXT("GameplayCue.HitEffect.CriticalImpact"));
	GameplayTags.GameplayCue_Debuff_Slow = MetropiaGameplayTags::RequestTag(TEXT("GameplayCue.Debuff.Slow"));
	GameplayTags.Damage_CriticalMultiplier = MetropiaGameplayTags::RequestTag(TEXT("Damage.CriticalMultiplier"));
}
