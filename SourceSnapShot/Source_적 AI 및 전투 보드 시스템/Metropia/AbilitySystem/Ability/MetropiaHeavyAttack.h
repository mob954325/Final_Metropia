/**
 * @class : Ability에서 근접 강한 공격을 관리하는 UMetropiaHeavyAttack 클래스
 * @details :
 *		GA를 사용하는 좋은 예제입니다. 단발성 딱 한번의 GA를 실행시킬때 강공격을 참고하세요
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "MetropiaDamageGameplayAbility.h"
#include "MetropiaHeavyAttack.generated.h"

class UAbilityTask_PlayMontageAndWait;

UCLASS()
class METROPIA_API UMetropiaHeavyAttack : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaHeavyAttack();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

	bool IsEquippedWeapon();
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Heavy")
	FGameplayTag AttackMontageTag;

	UFUNCTION()
	void OnHeavyAttackFinished();
};
