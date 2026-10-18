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

	/**
	 * 이동 입력이 몸 기준 8방향 중 어디인지 돌려준다. ( KAN-967 )
	 * 0=앞, 1=앞오른쪽, 2=오른쪽, 3=뒤오른쪽, 4=뒤, 5=뒤왼쪽, 6=왼쪽, 7=앞왼쪽 -- DirectionalRollMontages 순서와 같다.
	 * 수평 입력이 없으면 INDEX_NONE. Facing은 Yaw만 본다.
	 */
	static int32 ComputeRollDirectionIndex(const FVector& WorldMoveInput, const FRotator& Facing);

protected:
	UPROPERTY(EditDefaultsOnly, Category="Roll")
	FGameplayTag RollMontageTag;

	/**
	 * 8방향 구르기 몽타주. ComputeRollDirectionIndex 순서(앞부터 시계 방향)로 넣는다. ( KAN-967 )
	 * 비어 있거나, 입력이 없거나, 고른 칸이 비어 있으면 RollMontageTag의 몽타주를 쓴다.
	 * 그래서 이 배열을 안 채운 GA_JustDashBack은 지금 동작 그대로다.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Roll")
	TArray<TObjectPtr<UAnimMontage>> DirectionalRollMontages;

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
