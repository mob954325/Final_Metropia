#pragma once

#include "CoreMinimal.h"
#include "Metropia/AbilitySystem/Ability/MetropiaGameplayAbility.h"
#include "MeropiaCookingThrowAbility.generated.h"

/**
 * @brief 요리 레벨 전용 던지기 Ability. 손에 든 아이템을 캐릭터가 바라보는 방향으로 던진다.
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

protected:
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Throw")
	float ThrowSpeed = 800.f;
};
