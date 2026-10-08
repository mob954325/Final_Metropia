#pragma once

#include "CoreMinimal.h"
#include "Metropia/AbilitySystem/Ability/MetropiaGameplayAbility.h"
#include "MeropiaCookingThrowAbility.generated.h"

/**
 * @brief 요리 레벨 전용 버리기(G키) Ability. 손에 든 아이템을 캐릭터가 참조한 쓰레기통의
 *        DropPointBillboard 위치에 드랍하고 제거한다. (기존 전방 던지기 동작 대체)
 */
UCLASS()
class METROPIA_API UMeropiaCookingThrowAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()

public:
	UMeropiaCookingThrowAbility();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;
};
