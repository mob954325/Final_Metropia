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

	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags,
		const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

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

	/**
	 * 켜면 저스트 회피 판정 창이 열려 있을 때만 이 어빌리티를 켤 수 있다. ( KAN-747 )
	 * 기본 구르기(GA_Roll)는 false로 두어 언제든 구를 수 있는 지금 동작을 유지하고,
	 * 뒤로가는 저스트 회피(GA_JustDashBack)만 true로 켜서 "저스트 회피가 가능한 순간에만 나간다"를 만든다.
	 * Q가 수류탄으로 바뀐 뒤로 저스트 회피는 4번 키에 둔다. 스페이스바는 기본 구르기 전용이다. ( 261006 )
	 */
	UPROPERTY(EditDefaultsOnly, Category="Roll")
	bool bRequireOpenJustDodgeWindow = false;

	UFUNCTION()
	void OnRollFinished();
};
