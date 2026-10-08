#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "Metropia/AbilitySystem/Ability/MetropiaEnemySkillAttack.h"
#include "MetropiaGrenadeAbility.generated.h"

// 수류탄 아이템(BP_Granade)의 아이템 타입. Q 수류탄은 이 아이템이 있어야 쓸 수 있다. ( KAN-876 )
METROPIA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_GameItems_Consumables_Grenade);

/**
 * @brief Q 키로 쓰는 Byori 수류탄 GA. ( KAN-785, KAN-865에서 4번 → Q )
 * @authors : 이창진
 *
 * @details GA_ByoriCommonSkill(3번)과 분리된 별도 어빌리티다. 몽타주를 재생하고 노티파이 시점에
 *          구 판정으로 데미지를 주는 골격은 UMetropiaEnemySkillAttack을 그대로 쓴다. 다른 것은
 *          입력(InputTag.Q), 몽타주 태그(Montage.Skill.Grenade), 판정 위치(전방 폭발)뿐이다.
 *
 *          AM_Byori_Granade는 공용 스킬 몽타주 앞부분(P_Explosion_01 + HitCheck_Explosion01)을 떼어 낸 것이라,
 *          기본 판정도 그 폭발(전방 180cm, 반경 120)에 맞춰 둔다. 애니메이션을 바꾸면
 *          GA_ByoriGrenade의 AdditionalHitChecks에서 노티파이 이름/위치/반경만 맞추면 된다.
 *
 *          [261002] KAN-876 : 인벤토리의 수류탄 아이템을 하나씩 쓴다. 없으면 켜지지 않는다.
 */
UCLASS()
class METROPIA_API UMetropiaGrenadeAbility : public UMetropiaEnemySkillAttack
{
	GENERATED_BODY()

public:
	UMetropiaGrenadeAbility();

	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	// 한 번 던질 때 쓰는 아이템 타입. 비우면 아이템 없이도 던질 수 있다(예전 동작).
	UPROPERTY(EditDefaultsOnly, Category="Grenade", meta=(Categories="GameItems"))
	FGameplayTag GrenadeItemType;

	// 한 번 던질 때 줄어드는 개수.
	UPROPERTY(EditDefaultsOnly, Category="Grenade", meta=(ClampMin="1"))
	int32 GrenadeItemCost = 1;
};
