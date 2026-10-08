/*
* [260702] 파생 클래스가 발사 직전 회전을 보정할 수 있는 훅(AdjustProjectileSpawnRotation) 추가
* [260714] 사격 시점 치명타 존 저장(고정 반지름)과 디버그 구 표시 추가
* @date 2026-07-02
*/

/**
 * @class : Ability에서 원거리 전투의 데미지를 관리하는 UMetropiaRangedAttack 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "MetropiaDamageGameplayAbility.h"
#include "MetropiaRangedAttack.generated.h"

class AMetropiaProjectile;
class UAnimInstance;
class UAnimMontage;
class UAbilityTask_PlayMontageAndWait;
class UInv_InventoryComponent;

UCLASS()
class METROPIA_API UMetropiaRangedAttack : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaRangedAttack();

	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

	void DecreaseAmmoCount();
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
	virtual void SpawnProjectile(const FVector& ProjectileTargetLocation, const FGameplayTag& SocketTag, bool bOverridePitch = false, float PitchOverride = 0.0f);

	UFUNCTION(BlueprintCallable, Category="Projectile")
	virtual void SpawnProjectileAtCachedTarget(bool bOverridePitch = false, float PitchOverride = 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSubclassOf<AMetropiaProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	FGameplayTag AttackMontageTag;

	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	FGameplayTag ProjectileSocketTag;

	// 조준점을 지표면/캐릭터 기준에서 얼마나 위(가슴 높이)로 올릴지. 카메라 각도/체격에 맞춰 튜닝.
	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	float AimHeightOffset = 100.f;

	UPROPERTY(EditDefaultsOnly)
	int16 NumOfSpawnedProjectiles = 5;

	// 사격 시점에 저장할 치명타 판정 구(크로스헤어 사격범위) 반지름(cm). 분산각과 무관한 고정값. 0 이하면 치명타 판정 없음.
	UPROPERTY(EditAnywhere, Category="Ranged|CritZone", meta=(ClampMin="0"))
	float CritZoneRadius = 100.f;

	// 사격 때마다 치명타 판정 구를 월드에 디버그 표시할지 여부
	UPROPERTY(EditAnywhere, Category="Ranged|CritZone")
	bool bDebugDrawCritZone = true;

	// 디버그 판정 구 표시 유지 시간(초)
	UPROPERTY(EditAnywhere, Category="Ranged|CritZone", meta=(ClampMin="0", EditCondition="bDebugDrawCritZone"))
	float CritZoneDebugDrawDuration = 1.5f;

protected:
	UFUNCTION()
	void OnTargetDataReady(const FGameplayAbilityTargetDataHandle& DataHandle);

	UFUNCTION()
	void OnRangedMontageFinished();

	UFUNCTION()
	void OnDryFireInputReleased(float TimeHeld);

	UFUNCTION()
	virtual void HandleProjectileSpawnNotify();

	// 파생 클래스가 발사 직전 최종 회전을 보정할 수 있는 훅. 기본은 무보정. (예: SpreadRangedAttack의 탄 분산)
	virtual FRotator AdjustProjectileSpawnRotation(const FRotator& InRotation);

	UFUNCTION()
	void OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	bool TryExtractTargetLocation(const FGameplayAbilityTargetDataHandle& DataHandle, FVector& OutTargetLocation) const;
	bool IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const;
	bool GetEquippedWeaponAmmo(FGameplayTag& OutAmmoItemType, int32& OutAmmoCostPerShot) const;
	static bool ShouldPlayDryFireSFXForState(bool bHasEquippedRangedWeapon, bool bHasAmmoForShot);
	bool ShouldPlayDryFireSFX() const;
	void PlayDryFireSFX() const;
	bool HasEquippedRangedWeapon(const FGameplayAbilityActorInfo* ActorInfo) const;
	virtual bool HasEquippedRangedWeapon() const;
	virtual bool HasAmmoForShot() const;
	virtual bool ShouldFireOnlyOncePerActivation() const;
	void BindMontageDelegates(UAnimInstance* AnimInstance);
	void UnbindMontageDelegates();

	FVector CachedTargetLocation = FVector::ZeroVector;
	TWeakObjectPtr<UAnimInstance> CurrentAnimInstance;
	TWeakObjectPtr<UAnimMontage> CurrentMontage;
	int32 CurrentMontageInstanceID = INDEX_NONE;
	bool bProjectileSpawnedForCurrentActivation = false;
};
