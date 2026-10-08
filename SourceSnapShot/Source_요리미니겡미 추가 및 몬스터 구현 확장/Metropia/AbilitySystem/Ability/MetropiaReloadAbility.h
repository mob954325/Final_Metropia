/**
 * @class : 장착한 원거리 무기에 인벤토리 탄약을 장전하는 Ability
 */

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "TimerManager.h"
#include "MetropiaGameplayAbility.h"
#include "MetropiaReloadAbility.generated.h"

UCLASS()
class METROPIA_API UMetropiaReloadAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaReloadAbility();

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
	void OnReloadMontageFinished();

	UFUNCTION()
	void OnReloadMontageCancelled();

	bool TryApplyReloadToEquippedWeapon();
	static bool ShouldApplyReloadWhenMontageFinishes(bool bReloadApplied);
	static float CalculateReloadProcessPercent(float Duration, float ElapsedTime);
	static int32 CalculateReloadRemainingSeconds(float Duration, float ElapsedTime);

	UPROPERTY(EditDefaultsOnly, Category="Reload")
	FGameplayTag ReloadMontageTag;

private:
	UObject* GetReloadProcessHUDContextObject() const;
	void StartReloadProcessHUD(float Duration);
	void UpdateReloadProcessHUD();
	void StopReloadProcessHUD(bool bHideWidget);

	bool bReloadAppliedForCurrentActivation = false;
	FTimerHandle ReloadProcessTimerHandle;
	float ReloadProcessDuration = 0.0f;
	float ReloadProcessStartTime = 0.0f;
};
