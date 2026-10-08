/**
 * @class : 우클릭 유지 중 원거리 조준 상태를 관리하는 Ability
 */

#pragma once

#include "CoreMinimal.h"
#include "MetropiaGameplayAbility.h"
#include "MetropiaRangedAimAbility.generated.h"

UCLASS()
class METROPIA_API UMetropiaRangedAimAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaRangedAimAbility();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

	virtual void InputReleased(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

private:
	bool CanStartRangedAim() const;
};
