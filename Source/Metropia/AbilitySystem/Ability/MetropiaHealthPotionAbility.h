/**
 * @class : 주사기(체력 포션) 사용 시 재장전과 동일하게 캐스팅 시간을 두는 Ability
 */

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "TimerManager.h"
#include "MetropiaGameplayAbility.h"
#include "MetropiaHealthPotionAbility.generated.h"

class UInv_InventoryItem;
class USkeletalMeshComponent;

UCLASS()
class METROPIA_API UMetropiaHealthPotionAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaHealthPotionAbility();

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

protected:
	UFUNCTION()
	void OnHealthPotionMontageFinished();

	UFUNCTION()
	void OnHealthPotionMontageCancelled();

	bool TryApplyHealthPotion();
	static bool ShouldApplyHealthPotionWhenMontageFinishes(bool bApplied);

	UPROPERTY(EditDefaultsOnly, Category="HealthPotion")
	FGameplayTag HealthPotionMontageTag;

private:
	UObject* GetHealthPotionProcessHUDContextObject() const;
	void StartHealthPotionProcessHUD(float Duration);
	void UpdateHealthPotionProcessHUD();
	void StopHealthPotionProcessHUD(bool bHideWidget);

	// 마시는 동안 손에 든 무기(권총 등)를 안 보이게 했다가, 어빌리티가 끝나면(완료·취소 모두) 다시 보이게 한다. ( 261104 : 음료 마시기 )
	void HideWeaponWhileDrinking();
	void RestoreWeaponAfterDrinking();

	TWeakObjectPtr<USkeletalMeshComponent> HiddenWeaponMeshComponent;
	TWeakObjectPtr<UInv_InventoryItem> PendingHealthPotionItem;
	bool bHealthPotionAppliedForCurrentActivation = false;
	FTimerHandle HealthPotionProcessTimerHandle;
	float HealthPotionProcessDuration = 0.0f;
	float HealthPotionProcessStartTime = 0.0f;
};
