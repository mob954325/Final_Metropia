#pragma once

#include "CoreMinimal.h"
#include "Metropia/AbilitySystem/Ability/MetropiaDamageGameplayAbility.h"
#include "MetropiaEnemyMeleeAttack.generated.h"

/**
 * @brief 적이 사용하는 DamageAbility클래스
 * @authors 이성호
 * @details Attack의 내용을 정의해서 태그를 지정합니다.
 *			AttackMontageTag가 지정되지 않았으면 StartupInput를 확인하고,
 *			CombatComponent에 설정한 몽타주의 태그와 일치한 몽타주를 실행합니다. 
 */
UCLASS()
class METROPIA_API UMetropiaEnemyMeleeAttack : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()
	
public:
	UMetropiaEnemyMeleeAttack();
	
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
	
	UAnimMontage* GetMontage();
	FGameplayTag GetMontageTag();

protected:
	UFUNCTION(BlueprintCallable)
	void PerformHitCheck();
	
	UFUNCTION()
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	
	// 몽타주 노티파이 받기 시작할 때 실행하는 함수
	UFUNCTION()
	void OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	// 몽타주 노티파이 받기 종료될 때 실행하는 함수
	UFUNCTION()
	void OnMontageNotifyEndReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);
	
	// AnimInstance의 Montage Notify delegate를 연결 / 해제합니다
	void BindMontageDelegates(UAnimInstance* AnimInstance);
	void UnbindMontageDelegates();
	
	// 현재 들어온 Notify가 지금 재생 중인 몽타주 인스턴스에서 온 것인지 검사합니다
	bool IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const;
	
	// 추가 공격 내용 실행할 함수
	virtual void OnAttackToActor(AActor* targetActors);
	
	//	현재 재생 중인 애님 몽타주와 인스턴스를 추적합니다
	//	몽타주가 중간에 교체될 때 이전 delegate / notify를 안전하게 정리하기 위해 사용합니다
	TWeakObjectPtr<UAnimInstance> CurrentAnimInstance;
	TWeakObjectPtr<UAnimMontage> CurrentMontage;
	int32 CurrentMontageInstanceID = INDEX_NONE;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Enemy|Attack")
	FGameplayTag AttackMontageTag;

	UPROPERTY(EditDefaultsOnly, Category="Enemy|Attack")
	float AttackRadius = 120.f;
	
	UPROPERTY(EditDefaultsOnly, Category="Enemy|Attack")
	float AttackHalfHeight = 80.0f;

	UPROPERTY(EditDefaultsOnly, Category="Enemy|Attack")
	float AttackRange = 150.f;
};