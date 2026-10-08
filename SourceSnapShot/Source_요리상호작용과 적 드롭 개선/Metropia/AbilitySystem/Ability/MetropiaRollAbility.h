/**
 * @class : Ability에서 구르기를 관리하는 UMetropiaRollAbility 클래스입니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "MetropiaGameplayAbility.h"
#include "MetropiaRollAbility.generated.h"

class UAbilityTask_PlayMontageAndWait;

UCLASS()
class METROPIA_API UMetropiaRollAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaRollAbility();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Roll")
	FGameplayTag RollMontageTag;

	UPROPERTY(EditDefaultsOnly, Category="Roll", meta=(ClampMin="0.0", UIMin="0.0"))
	float RollStaminaCost = 50.f;

	UFUNCTION()
	void OnRollFinished();
};
