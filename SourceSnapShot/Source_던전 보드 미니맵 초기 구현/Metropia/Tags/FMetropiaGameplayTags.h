#pragma once

/**
 * @struct : 게임플레이 태그를 한 군데 모아놓기 위한 싱글톤 컨테이너
 * @authors : 이창진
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
	FGameplayTag InputTag_F;
	FGameplayTag InputTag_T;
	FGameplayTag InputTag_M;

	FGameplayTag Player_InputPressed;
	FGameplayTag Player_InputHeld;
	FGameplayTag Player_InputReleased;
	FGameplayTag Player_CursorTrace;
	FGameplayTag State_Rolling;
	FGameplayTag State_HeavyAttack;
	FGameplayTag State_Interaction;

	FGameplayTag GameplayCue_FireBlast;

private:
	static FMetropiaGameplayTags GameplayTags;
};
