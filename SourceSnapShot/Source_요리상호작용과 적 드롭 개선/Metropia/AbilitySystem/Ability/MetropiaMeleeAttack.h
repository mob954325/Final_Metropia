/**
 * @class : Ability에서 근접 전투의 데미지를 관리하는 UMetropiaMeleeAttack 클래스
 * @details :
 * 		3타를 만드는데 있어서 Ability를 3개로 안쪼개고 1개에서 하는 이유는?
 * 		- 입력 태그 하나로 빠르게 만들기 위함. 멀티에서 montage sync 관리가 쉬워짐.
 * 		구현은 다음의 흐름입니다
 * 			1. ActivateAbility 진입
 * 			2. 현재 ComboIndex에 따라 몽타주 선택
 * 			3. PlayMontageAndWait
 * 			4. 몽타주 중 특정 Notify에서 히트 판정 실행
 * 			5. 몽타주 중 특정 Notify에서 다음 입력 허용
 * 			6. 입력이 체인 윈도우 안에 들어왔으면 다음 타로 진행하고 아니면 ability 종료 후 combo reset
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "TimerManager.h"
#include "MetropiaDamageGameplayAbility.h"
#include "MetropiaMeleeAttack.generated.h"

class UAnimMontage;
class UAnimInstance;

UCLASS()
class METROPIA_API UMetropiaMeleeAttack : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()
public:
	UMetropiaMeleeAttack();

	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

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

	virtual void InputPressed(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

	bool CanBufferComboInput() const;
	void HandleComboInput();
	bool IsEquippedWeapon();

protected:
	UPROPERTY(EditDefaultsOnly, Category="Melee")
	float AttackRadius = 120.0f;

	UPROPERTY(EditDefaultsOnly, Category="Melee")
	float AttackHalfHeight = 80.0f;

	UPROPERTY(EditDefaultsOnly, Category="Melee")
	float AttackRange = 150.0f;

	UPROPERTY(EditDefaultsOnly, Category="Melee")
	TArray<FGameplayTag> ComboMontageTags;

	UPROPERTY(BlueprintReadOnly, Category="Melee")
	int32 CurrentComboIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category="Melee")
	bool bComboInputBuffered = false;

	UPROPERTY(BlueprintReadOnly, Category="Melee")
	bool bCanQueueNextCombo = false;

	UPROPERTY(BlueprintReadOnly, Category="Melee")
	bool bComboWindowExpired = false;

	/**
	 * @brief : 현재 ComboIndex에 해당하는 애님 몽타주를 재생합니다
	 * @details :
	 * 1. AttackMontages에서 Montage.Attack.N 태그로 몽타주를 찾습니다
	 * 2. AnimInstance에서 몽타주를 재생합니다
	 * 3. 몽타주 종료 / Notify delegate를 연결해 다음 타 입력과 종료를 처리합니다
	 */

	UFUNCTION()
	void PlayComboMontage();

	/**
	 * @brief : 현재 재생 중인 몽타주가 끝났을 때 호출됩니다
	 * @details :
	 * 자연 종료면 ability를 끝내고, 인터럽트면 취소 처리합니다
	 */
	UFUNCTION()
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	//Montage Notify Begin을 받아 ComboBegin 시점에 콤보 윈도우를 엽니다
	UFUNCTION()
	void OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	// Montage Notify End를 받아 ComboEnd 시점에 콤보 윈도우를 닫습니다
	UFUNCTION()
	void OnMontageNotifyEndReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	UFUNCTION(BlueprintCallable)
	void PerformHitCheck();

	UFUNCTION(BlueprintCallable)
	void OpenComboWindow();

	UFUNCTION(BlueprintCallable)
	void CloseComboWindow();

	UFUNCTION(BlueprintCallable)
	void AdvanceComboOrEnd();

	// 현재 들어온 Notify가 지금 재생 중인 몽타주 인스턴스에서 온 것인지 검사합니다
	bool IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const;

	// AnimInstance의 Montage Notify delegate를 연결 / 해제합니다
	void BindMontageDelegates(UAnimInstance* AnimInstance);
	void UnbindMontageDelegates();

	// ComboBegin / ComboEnd Notify 시점을 읽어 타이머로 콤보 윈도우를 제어합니다
	void ScheduleComboWindow(UAnimMontage* Montage);
	void ClearComboWindowTimers();

	// 콤보 상태를 1타 시작 상태로 초기화합니다
	void ResetCombo();
	bool HasEquippedMeleeWeapon(const FGameplayAbilityActorInfo* ActorInfo) const;

	//	현재 재생 중인 애님 몽타주와 인스턴스를 추적합니다
	//	몽타주가 중간에 교체될 때 이전 delegate / notify를 안전하게 정리하기 위해 사용합니다
	TWeakObjectPtr<UAnimInstance> CurrentAnimInstance;
	TWeakObjectPtr<UAnimMontage> CurrentMontage;
	int32 CurrentMontageInstanceID = INDEX_NONE;

	FTimerHandle ComboWindowOpenTimerHandle;
	FTimerHandle ComboWindowCloseTimerHandle;
};
