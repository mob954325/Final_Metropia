/*
* [260812] 장전 위젯 컨트롤러가 읽어갈 진행 정보 getter 추가
*/

/**
 * @class : 장착한 원거리 무기에 인벤토리 탄약을 장전하는 Ability
 * @date 2026-08-12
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

	// 현재 장전 진행의 몬타주 길이(초). 장전 중이 아니거나 아직 ActivateAbility 전이면 0.
	float GetReloadProcessDuration() const;

	// 장전 진행 시작 시각(UWorld::GetTimeSeconds 기준). 장전 중이 아니면 0.
	float GetReloadProcessStartTime() const;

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
