/**
 * @class : Ability에서 원거리 전투의 데미지를 관리하는 UMetropiaRangedAttack 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaDamageGameplayAbility.h"
#include "MetropiaRangedAttack.generated.h"

class AMetropiaProjectile;
class UAnimInstance;
class UAnimMontage;
class UAbilityTask_PlayMontageAndWait;

UCLASS()
class METROPIA_API UMetropiaRangedAttack : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaRangedAttack();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

	/**
	 *	@brief : 시전자의 특정 소켓 위치에서, 목표 지점을 향해, 데미지 정보가 세팅된 투사체를 서버에서 생성한다.
	 *	@details :
	 *					1. 누가 쏘는지 확인
	 *					2. 어디서 발사할지 결정
	 *					3. 어느 방향으로 날아갈지 계산
	 *					4. 프로젝트 액터를 생성
	 *					5. 데미지 관련 설정 주입
	 *					6. 생성 완료
	 */
	UFUNCTION(BlueprintCallable, Category="Projectile")
	void SpawnProjectile(const FVector& ProjectileTargetLocation, const FGameplayTag& SocketTag, bool bOverridePitch = false, float PitchOverride = 0.0f);

	UFUNCTION(BlueprintCallable, Category="Projectile")
	void SpawnProjectileAtCachedTarget(bool bOverridePitch = false, float PitchOverride = 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSubclassOf<AMetropiaProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	FGameplayTag AttackMontageTag;

	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	FGameplayTag ProjectileSocketTag;

	UPROPERTY(EditDefaultsOnly)
	int16 NumOfSpawnedProjectiles = 5;

protected:
	UFUNCTION()
	void OnTargetDataReady(const FGameplayAbilityTargetDataHandle& DataHandle);

	UFUNCTION()
	void OnRangedMontageFinished();

	UFUNCTION()
	void HandleProjectileSpawnNotify();

	UFUNCTION()
	void OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	bool TryExtractTargetLocation(const FGameplayAbilityTargetDataHandle& DataHandle, FVector& OutTargetLocation) const;
	bool IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const;
	void BindMontageDelegates(UAnimInstance* AnimInstance);
	void UnbindMontageDelegates();

	FVector CachedTargetLocation = FVector::ZeroVector;
	TWeakObjectPtr<UAnimInstance> CurrentAnimInstance;
	TWeakObjectPtr<UAnimMontage> CurrentMontage;
	int32 CurrentMontageInstanceID = INDEX_NONE;
	bool bProjectileSpawnedForCurrentActivation = false;
};
