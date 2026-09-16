#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaDamageGameplayAbility.h"
#include "MetropiaEnemyRangedAttack.generated.h"

class AMetropiaProjectile;
class UAnimInstance;
class UAnimMontage;
/**
 * @brief 적 원거리 공격 게임 어빌리티
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaEnemyRangedAttack : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()
	
public:
	UMetropiaEnemyRangedAttack();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

	void DecreaseAmmoCount();
	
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
	bool GetEquippedWeaponAmmo(FGameplayTag& OutAmmoItemType, int32& OutAmmoCostPerShot) const;
	bool HasAmmoForShot() const;
	void BindMontageDelegates(UAnimInstance* AnimInstance);
	void UnbindMontageDelegates();

	FVector CachedTargetLocation = FVector::ZeroVector;
	TWeakObjectPtr<UAnimInstance> CurrentAnimInstance;
	TWeakObjectPtr<UAnimMontage> CurrentMontage;
	int32 CurrentMontageInstanceID = INDEX_NONE;
	bool bProjectileSpawnedForCurrentActivation = false;
	
	FName FireNotifyName = "AN_MontageEvent"; // 공격 노티파이 이름
};
