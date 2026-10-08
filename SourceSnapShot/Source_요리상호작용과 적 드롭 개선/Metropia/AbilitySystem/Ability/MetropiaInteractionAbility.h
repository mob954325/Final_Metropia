/**
 * @brief : Ability에서 상호작용 기능을 하는 UMetropiaInteractionAbility 클래스입니다
 * @details :
 *				- 이후에 줍기가 필요하면 UMetropiaInteractionAbility 를 상속받아 UMetropiaPickupAbility 를 만들거나
 *				- 이후에 대화하기가 필요하면 UMetropiaInteractionAbility 를 상속받아 UMetropiaTalkAbility를 만들면 됩니다
 * @authors : 이창진
*/
#pragma once

#include "CoreMinimal.h"
#include "MetropiaGameplayAbility.h"
#include "MetropiaInteractionAbility.generated.h"

class UAbilityTask_PlayMontageAndWait;

enum class EInteractionMontagePhase : uint8
{
	None,
	Start,
	Loop,
	End
};

UCLASS()
class METROPIA_API UMetropiaInteractionAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaInteractionAbility();

	/**
	 * @brief : 상호작용 Ability가 실제로 시작될 때 호출되는 진입점입니다
	 * @details :
	 *				- 태그를 기준으로 몽타주를 찾고
	 *				- 찾은 몽타주를 재생한 뒤
	 *				- 종료 콜백을 받아 Ability를 정리하는 흐름입니다
	*/
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	/**
	 * @brief : 상호작용 Ability 종료 시 공통 정리 흐름을 타기 위해 override 해둔 함수입니다
	 * @details :
	 * 현재는 추가 정리 없이 부모 구현을 그대로 사용하지만 이후 확장 지점을 남겨둔 형태입니다
	 */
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

protected:
	void CancelAimingAbility(AActor* Avatar);
	
	UPROPERTY(EditDefaultsOnly, Category="Interaction")
	FGameplayTag CancelInputAbility; // 취소하기 위한 태그 변수
	
	/**
	 * @brief : 이 Ability가 기본적으로 재생할 상호작용 단계 태그입니다
	 * @details : 비워두면 코드에서 Montage.Interaction.Start 를 기본값으로 사용합니다
	 */
	UPROPERTY(EditDefaultsOnly, Category="Interaction")
	FGameplayTag InteractTag;

	/**
	 * @brief : 상호작용 몽타주가 끝났을 때 Ability를 닫아주는 콜백입니다
	 * @details : Completed / BlendOut / Cancelled / Interrupted 를 한 곳으로 모아 처리합니다
	 */
	UFUNCTION()
	void OnInteractionFinished();

	// F키 입력 시점에 주변에서 IMetropiaWorldInteractableInterface를 구현한 가장 가까운 액터를 찾아 알린다.
	bool TryNotifyNearbyWorldInteractable(AActor* AvatarActor) const;

	void PlayInteractionMontage(const FGameplayTag& MontageTag);

	EInteractionMontagePhase CurrentMontagePhase = EInteractionMontagePhase::None;
	bool bWantsToPlayEndMontage = false;

	UPROPERTY()
	TObjectPtr<UAbilityTask_PlayMontageAndWait> ActiveMontageTask;
};
