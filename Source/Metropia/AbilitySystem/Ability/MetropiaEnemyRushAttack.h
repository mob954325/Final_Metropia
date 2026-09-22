#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaDamageGameplayAbility.h"
#include "BehaviorTree/BehaviorTreeTypes.h"
#include "MetropiaEnemyRushAttack.generated.h"

class UAnimInstance;
class UAnimMontage;

/**
 * @brief 적 돌진 GA, 이동 후 공격을 실행한다
 * @author 이성호
 * @details MetropiaDashToTarget AbilityTask를 통해 이동한다.
 */
UCLASS()
class METROPIA_API UMetropiaEnemyRushAttack : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()
	
public:
	UMetropiaEnemyRushAttack();
	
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
	void OnRushMontageFinished();

	UFUNCTION()
	void OnRushMontageCancelled();

	UFUNCTION()
	void OnDashFinished();

	UFUNCTION()
	void OnDashFailed();

	UFUNCTION()
	void OnMontageNotifyBeginReceived(
		FName NotifyName,
		const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	void TryFinishRushAttack();
	void BindMontageDelegates(UAnimInstance* AnimInstance);
	void UnbindMontageDelegates();
	bool IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const;
	
	void ApplyRushDamage(AActor* OtherActor);
	
	// CombatComponent에서 공격 몽타주를 검색할 Gameplay Tag.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack")
	FGameplayTag AttackMontageTag;
	
	// 돌진 목표 위치를 읽을 Blackboard Vector 키.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Blackboard")
	FBlackboardKeySelector TargetPositionKey;

	// 초당 돌진 이동 속도.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Dash", meta=(ClampMin="0.0"))
	float DashSpeed = 600.f;

	// 한 번의 돌진에서 이동할 최대 거리.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Dash", meta=(ClampMin="0.0"))
	float DashDistance = 600.f;

	// 돌진을 강제로 완료 처리할 최대 지속 시간.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Dash", meta=(ClampMin="0.0"))
	float MaxDashTime = 1.f;

	// 돌진 종료 지점에 도달했다고 판단할 허용 거리.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Dash", meta=(ClampMin="0.0"))
	float ReachDistance = 100.f;

	// 이동 정체가 지속되면 돌진 실패로 처리할 시간.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Dash", meta=(ClampMin="0.0"))
	float StuckTimeLimit = 0.3f;

	// 요청 이동 거리 대비 실제 이동 거리로 정체를 판단할 비율.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Dash", meta=(ClampMin="0.0", ClampMax="1.0"))
	float StuckMoveRatio = 0.5f;

	// 피해 판정에 사용할 캡슐 반지름.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Hit Check", meta=(ClampMin="0.0"))
	float AttackRadius = 120.f;

	// 피해 판정에 사용할 캡슐 절반 높이.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Hit Check", meta=(ClampMin="0.0"))
	float AttackHalfHeight = 80.f;

	// 피해 판정 캡슐을 배치할 Avatar 전방 거리.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Hit Check", meta=(ClampMin="0.0"))
	float AttackRange = 150.f;

	// 실제 피해 판정을 실행할 몽타주 Notify 이름.
	UPROPERTY(EditDefaultsOnly, Category="Rush Attack|Hit Check")
	FName HitCheckNotifyName = TEXT("HitCheck");

	// 현재 공격 몽타주를 재생하는 AnimInstance.
	TWeakObjectPtr<UAnimInstance> CurrentAnimInstance;
	// 현재 재생 중인 공격 몽타주.
	TWeakObjectPtr<UAnimMontage> CurrentMontage;
	// 현재 공격 몽타주의 인스턴스 식별자.
	int32 CurrentMontageInstanceID = INDEX_NONE;

	// 현재 활성화에서 몽타주 재생이 정상 완료되었는지 여부.
	bool bMontageFinished = false;
	// 현재 활성화에서 돌진 이동이 정상 완료되었는지 여부.
	bool bDashFinished = false;
	// 현재 활성화에서 피해 판정을 이미 실행했는지 여부.
	bool bHitCheckPerformed = false;
};
