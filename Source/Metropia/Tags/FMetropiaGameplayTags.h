#pragma once

/**
 * @struct : 게임플레이 태그를 한 군데 모아놓기 위한 싱글톤 컨테이너
 * @authors : 이창진
 * [260714] 명중 이펙트 GameplayCue 태그 2종 추가
*/

#include "GameplayTagContainer.h"

struct FMetropiaGameplayTags
{
public:
	static const FMetropiaGameplayTags& Get();
	static void InitializeGameplyTags();

	// 바이탈 수치 태그
	FGameplayTag Attributes_MaxHealth;
	FGameplayTag Attributes_MaxMana;

	// Combat 태그
	FGameplayTag Montage_Attack_1;
	FGameplayTag Montage_Attack_2;
	FGameplayTag Montage_Attack_3;
	FGameplayTag Montage_Attack_4;
	FGameplayTag Montage_Attack_5;
	FGameplayTag Montage_Roll;
	FGameplayTag Montage_Reload;
	FGameplayTag Montage_HealthPotion;
	FGameplayTag Montage_Interaction;

	// 상호작용 몽타주를 단계별로 구분하기 위한 태그
	// 하나의 Montage.Interaction 아래에 Start / Loop / End 를 세분화해서 같은 Ability 흐름에서 구분해 사용
	FGameplayTag Montage_Interaction_Start;
	FGameplayTag Montage_Interaction_Loop;
	FGameplayTag Montage_Interaction_End;

	FGameplayTag CombatSocket_Weapon;
	FGameplayTag CombatSocket_RightHand;
	FGameplayTag CombatSocket_LeftHand;

	// Input 태그
	FGameplayTag InputTag_LMB;
	FGameplayTag InputTag_RMB;
	FGameplayTag InputTag_R;
	FGameplayTag InputTag_F;
	FGameplayTag InputTag_T;
	FGameplayTag InputTag_M;
	FGameplayTag InputTag_I;
	FGameplayTag InputTag_Q;
	FGameplayTag InputTag_2;
	FGameplayTag InputTag_3;
	FGameplayTag InputTag_4;
	FGameplayTag InputTag_Shift;
	FGameplayTag InputTag_Cooking_Interact;
	FGameplayTag InputTag_Cooking_Throw;

	// UI 태그
	FGameplayTag InputTag_UI_ShowSystemMenu;
	
	// Inventory 태그
	FGameplayTag InputTag_Inventory_Enter;
	FGameplayTag InputTag_Inventory_ESC;
	FGameplayTag InputTag_Inventory_I;
	FGameplayTag InputTag_Inventory_LMB;
	FGameplayTag InputTag_Inventory_RMB;
	FGameplayTag InputTag_Inventory_Shift;
	FGameplayTag InputTag_Inventory_Tab;
	
	// BattleBoard 태그
	FGameplayTag InputTag_BattleBoard_LMB;
	FGameplayTag InputTag_BattleBoard_M;
	
	FGameplayTag Player_InputPressed;
	FGameplayTag Player_InputHeld;
	FGameplayTag Player_InputReleased;
	FGameplayTag Player_CursorTrace;
	FGameplayTag State_Rolling;
	FGameplayTag State_SkillCasting;
	FGameplayTag State_SkillTargeting;
	FGameplayTag State_HeavyAttack;
	FGameplayTag State_Interaction;
	FGameplayTag State_Reloading;
	FGameplayTag State_UsingHealthPotion;
	FGameplayTag State_Aiming;
	FGameplayTag State_Running;

	// 전투 결과창이 떠 있는 동안 켜진다. 이 태그가 있으면 어빌리티 입력을 전부 삼킨다.
	// ( 261016 : KAN-992 )
	FGameplayTag State_BattleResultOpen;

	FGameplayTag GameplayCue_FireBlast;

	// 명중(탄착) 피격 이펙트 큐 태그. 치명타는 형제 태그로 두어 부모-자식 매칭 모호성을 피한다.
	FGameplayTag GameplayCue_HitEffect_Impact;
	FGameplayTag GameplayCue_HitEffect_CriticalImpact;
	FGameplayTag GameplayCue_Debuff_Slow;

	// GE_Damage의 ExecutionCalculation이 읽는 크리티컬 배율 SetByCaller 태그. 값이 없으면 1.0(비치명타)로 취급한다.
	FGameplayTag Damage_CriticalMultiplier;

private:
	static FMetropiaGameplayTags GameplayTags;
};
