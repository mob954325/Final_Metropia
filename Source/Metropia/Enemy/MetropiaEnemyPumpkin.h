#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "MetropiaEnemyPumpkin.generated.h"

class UGameplayEffect;
class UCameraShakeBase;
class UMaterialInterface;
class UNiagaraSystem;
class UPrimitiveComponent;

/**
 * @brief 호박 몬스터가 사용하는 캐릭터 클래스
 * @author 이성호
 * @details 플레이어를 감지하면 경고 후 자폭한다.
 */
UCLASS()
class METROPIA_API AMetropiaEnemyPumpkin : public AMetropiaEnemyCharacterBase
{
	GENERATED_BODY()

public:
	AMetropiaEnemyPumpkin();
	virtual void SetState(EEnemyState NewState) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Die_Implementation(AActor* SourceActor) override;
	virtual void OnHit_Implementation(AActor* SourceActor, AActor* TargetActor) override;

	// 풀로 돌아갈 때 도화선/경고 연출을 끄고, 다시 나올 때 자폭 상태 플래그를 처음으로 되돌린다. ( 261022 )
	virtual void OnEnterPool() override;
	virtual void OnResetForReuse() override;

private:
	UFUNCTION()
	void OnDetectionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDetectionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex);

	UFUNCTION()
	void OnRep_FuseStartServerTime();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayExplosionEffects(const FVector& Origin);

	void TryStartSelfDestruct(AActor* Candidate);
	void TryStartSelfDestructForOverlappingPlayers();
	ACharacter* GetBlackboardPlayer() const;
	void TryCancelSelfDestructOnExit(AActor* LeavingActor);
	void StartSelfDestruct();
	void StartWarningEffects();
	void UpdateWarningEffects();
	void SetWarningVisible(bool bVisible);
	void StopWarningEffects();
	void CancelSelfDestruct();
	void BeginExplosionAttack();
	void Explode();
	void ApplyExplosionDamage(const FVector& Origin);
	float GetServerTimeSeconds() const;
	float GetTotalFuseDuration() const;
	void EvaluateWarningPace(float Elapsed, float& OutFlashHalfPeriod, float& OutSoundInterval);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pumpkin|Detection", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> DetectionSphere;

	// When enabled, the fuse resets after the last player leaves the detection sphere.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Detection", meta = (AllowPrivateAccess = "true"))
	bool bCancelSelfDestructOnExit = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Fuse", meta = (AllowPrivateAccess = "true", ClampMin = "0.05"))
	float WarningDuration = 2.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Fuse", meta = (AllowPrivateAccess = "true", ClampMin = "0.05"))
	float AcceleratingDuration = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Fuse", meta = (AllowPrivateAccess = "true", ClampMin = "0.05"))
	float ImminentDuration = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Fuse", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ExplosionAttackDelay = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Warning", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> WarningMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Warning", meta = (AllowPrivateAccess = "true"))
	FName FirstWarningSoundId = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Warning", meta = (AllowPrivateAccess = "true"))
	FName SecondWarningSoundId = NAME_None;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Warning", meta = (AllowPrivateAccess = "true"))
	FName ThirdWarningSoundId = NAME_None;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Warning", meta = (AllowPrivateAccess = "true", ClampMin = "0.05"))
	float WarningSoundInterval = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraSystem> ExplosionNiagaraSystem;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion", meta = (AllowPrivateAccess = "true"))
	FName ExplosionSoundId = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion|Camera Shake", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UCameraShakeBase> ExplosionCameraShakeClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion|Camera Shake", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ExplosionCameraShakeInnerRadius = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion|Camera Shake", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ExplosionCameraShakeOuterRadius = 1000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion|Camera Shake", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ExplosionCameraShakeFalloff = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ExplosionRadius = 350.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ExplosionDamage = 80.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pumpkin|Explosion", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UGameplayEffect> ExplosionDamageEffectClass;

	UPROPERTY(ReplicatedUsing = OnRep_FuseStartServerTime)
	float FuseStartServerTime = -1.f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> OriginalOverlayMaterial;

	FTimerHandle ExplosionTimerHandle;
	FTimerHandle WarningTimerHandle;
	float NextFlashToggleServerTime = 0.f;
	float NextWarningSoundServerTime = 0.f;
	bool bWarningEffectsActive = false;
	bool bWarningVisible = false;
	bool bExplosionCommitted = false;
	bool bExplosionAttackPending = false;
	
	// 폭발 인터벌 조절 프로퍼티 =======
protected:
	// 1단계: 경고 시작
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Warning|Stage1", meta = (ClampMin = "0.03"))
	float FirstFlashStartHalfPeriod = 0.55f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Warning|Stage1", meta = (ClampMin = "0.03"))
	float FirstFlashEndHalfPeriod = 0.35f;

	// 2단계: 가속
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Warning|Stage2", meta = (ClampMin = "0.03"))
	float SecondFlashStartHalfPeriod = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Warning|Stage2", meta = (ClampMin = "0.03"))
	float SecondFlashEndHalfPeriod = 0.14f;

	// 3단계: 폭발 임박
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Warning|Stage3", meta = (ClampMin = "0.03"))
	float ThirdFlashStartHalfPeriod = 0.14f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Warning|Stage3", meta = (ClampMin = "0.03"))
	float ThirdFlashEndHalfPeriod = 0.03f;
	
	FName CurrentSoundID; // 현재 사용하는 소리 ID
};
