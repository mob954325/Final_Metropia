/*
* [261102] 무기별 탄피음 ID(CaseSoundId) 추가
* @date 2026-11-02
*/
/*
* [261102] 무기별 발사음 ID(FireSoundId) 추가
* @date 2026-11-02
*/
/*
* [261030] 모든 사격 경로의 Fragment 반동 상태 공통화
* @date 2026-10-30
*/
/*
* [260702] 파생 클래스가 발사 직전 회전을 보정할 수 있는 훅(AdjustProjectileSpawnRotation) 추가
* [260714] 사격 시점 치명타 존 저장(고정 반지름)과 디버그 구 표시 추가
* [260715] 치명타 반지름/배율을 무기 CritZone Fragment에서 조회해 투사체에 주입 (디버그 표시만 어빌리티가 관리)
* @date 2026-07-15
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
#include "Items/Fragments/Inv_ItemFragment.h"
#include "MetropiaDamageGameplayAbility.h"
#include "Metropia/UI/Battle/Damage/MetropiaDamageNumberSplit.h"
#include "MetropiaRangedAttack.generated.h"

class AMetropiaProjectile;
class UAnimInstance;
class UAnimMontage;
class UAbilityTask_PlayMontageAndWait;
class UInv_InventoryComponent;
class UNiagaraSystem;
struct FMetropiaShotDamageState;

class UInv_InventoryItem;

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

	// 채워두면 그 ItemId의 무기를 들고 있을 때만 활성화된다. 비우면 아무 원거리 무기나 허용.
	// 같은 LMB를 공유하는 무기별 사격 어빌리티를 가르기 위한 것으로, 원래 산탄총 전용이던 것을
	// 라이플에도 쓰려고 베이스로 올렸다. ( 260917 : KAN-477 )
	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	FName RequiredWeaponItemId = NAME_None;

	virtual void DecreaseAmmoCount();

	// 현재 탄 분산 반각(도). 분산이 없는 무기(예: 일반 권총)는 기본 0을 반환한다.
	// [261030] Fragment가 있으면 모든 사격 클래스가 누적/회복된 각도를 반환한다.
	// 크로스헤어 UI가 이 값으로 조준선 벌어짐을 표시하고, 분산 무기는 실제 발사 각도 계산에도 이 값을 쓴다.
	UFUNCTION(BlueprintPure, Category="Ranged")
	virtual float GetCurrentSpreadAngle() const;

	// 액터의 ASC에 부여된 원거리 공격 어빌리티 인스턴스를 찾는다(분산 여부/구체 클래스와 무관). 없으면 nullptr.
	// [261030] 장착 무기에 맞는 현재 사격 또는 마지막 격발 경로를 선택한다.
	static UMetropiaRangedAttack* FindOnActor(const AActor* Actor);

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

	// ---- 무기별 이펙트 ( 261001 ) ------------------------------------------
	// 사격 몽타주와 투사체 BP는 여러 무기가 같이 쓴다. 그래서 거기서 이펙트를 바꾸면 다른 무기까지 바뀐다.
	// 무기마다 사격 어빌리티는 따로 있으므로, 여기에 넣으면 이 무기에만 적용된다.
	// 비워 두면 지금까지처럼 몽타주 노티파이 / 투사체 BP에 들어 있는 이펙트를 쓴다.

	// 쏠 때 총구에서 나오는 이펙트. 몽타주의 PlaySocketEffect 노티파이 대신 이것을 재생한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ranged|Effects")
	TObjectPtr<UNiagaraSystem> MuzzleFlashEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ranged|Effects", meta=(EditCondition="MuzzleFlashEffect != nullptr"))
	FVector MuzzleFlashScale = FVector(1.0f);

	// 쏠 때 재생할 발사음 ID. 몽타주의 PlaySocketEffect 노티파이 SoundName 대신 이것을 재생한다. 비워 두면 노티파이 값을 쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ranged|Effects")
	FName FireSoundId;

	// 탄피가 떨어질 때 재생할 소리 ID. 몽타주의 PlayCaseSound 노티파이가 이 ID로 재생한다. 비워 두면 재생하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ranged|Effects")
	FName CaseSoundId;

	// 날아가는 총알의 꼬리(트레이서). 투사체 BP에 붙은 나이아가라를 이것으로 갈아 끼운다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ranged|Effects")
	TObjectPtr<UNiagaraSystem> TracerEffect;

	// 총알이 맞은 자리에서 나오는 이펙트. 투사체 BP의 Hit Niagara Tag 대신 이것을 재생한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ranged|Effects")
	TObjectPtr<UNiagaraSystem> HitEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ranged|Effects", meta=(EditCondition="HitEffect != nullptr"))
	FVector HitEffectScale = FVector(1.0f);

	// [261021] 맞혔을 때 데미지 숫자를 여러 개로 나눠 보여 주는 설정(UI 연출만, 실제 데미지는 한 번). 기본은 나누지 않는다. ( KAN-1025 )
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ranged|DamageNumber")
	FMetropiaDamageNumberSplit DamageNumberSplit;

	// 지금 사격 중인 원거리 공격 어빌리티를 찾는다. 몽타주 노티파이가 무기별 총구 이펙트를 고를 때 쓴다.
	// 사격 중이 아니거나 어빌리티 인스턴스가 없는 곳(다른 클라이언트, 에디터 미리보기)에서는 nullptr.
	static const UMetropiaRangedAttack* FindActiveOnActor(const AActor* Actor);

	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	FGameplayTag AttackMontageTag;

	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	FGameplayTag ProjectileSocketTag;

	// 조준점을 지표면/캐릭터 기준에서 얼마나 위(가슴 높이)로 올릴지. 카메라 각도/체격에 맞춰 튜닝.
	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	float AimHeightOffset = 100.f;

	// 탄창이 빈 상태에서 사격 입력이 들어오면 공탄음 대신 자동으로 재장전을 걸지 여부. ( 260909 : KAN-612 )
	// 재장전은 R키를 누른 것과 같은 입력 경로로 요청하므로 취소/차단 정책이 수동 재장전과 동일하다.
	// 인벤토리에 채울 탄약이 없으면(CanReloadEquippedWeapon이 false) 기존 공탄 처리로 넘어간다.
	// 베이스에 두었으므로 버스트/샷건/분산 파생 클래스도 그대로 물려받는다.
	UPROPERTY(EditDefaultsOnly, Category="Ranged")
	bool bAutoReloadOnEmptyMagazine = true;

	UPROPERTY(EditDefaultsOnly)
	int16 NumOfSpawnedProjectiles = 5;

	// 장착 무기에 CritZone Fragment가 없을 때 쓰는 폴백 값(반지름/배율)
	UPROPERTY(EditDefaultsOnly, Category="Ranged|CritZone")
	FInv_WeaponCritZoneFragment DefaultCritZone;

	// 사격 때마다 치명타 판정 구를 월드에 디버그 표시할지 여부
	UPROPERTY(EditAnywhere, Category="Ranged|CritZone")
	bool bDebugDrawCritZone = true;

	// 디버그 판정 구 표시 유지 시간(초)
	UPROPERTY(EditAnywhere, Category="Ranged|CritZone", meta=(ClampMin="0", EditCondition="bDebugDrawCritZone"))
	float CritZoneDebugDrawDuration = 1.5f;

protected:
	// 기존 Spread BP의 동일 이름 설정을 상속받아 유지한다.
	UPROPERTY(EditDefaultsOnly, Category="Weapon Spread")
	FInv_WeaponRecoilFragment DefaultRecoil;

	const FInv_WeaponRecoilFragment& GetEffectiveRecoil() const;
	float GetDecayedSpreadAngle() const;
	void AddRecoil(float Magnitude);

	TWeakObjectPtr<UInv_InventoryItem> LastRecoilWeapon;
	float SpreadAngleAtLastRecoil = 0.0f;
	double LastRecoilTime = -1.0;

	// Null for regular weapons. Shotguns share a per-pellet hit registry per shot.
	TSharedPtr<FMetropiaShotDamageState> ShotDamageState;

	UFUNCTION()
	void OnTargetDataReady(const FGameplayAbilityTargetDataHandle& DataHandle);

	// 탄약을 소모하지 않고 투사체 1개를 생성한다. SpawnProjectile()과 산탄총처럼 여러 발을
	// 한 번에 쏘는 파생 클래스가 공통으로 쓴다. 실패 시 nullptr.
	virtual AMetropiaProjectile* SpawnProjectileInternal(const FVector& ProjectileTargetLocation, const FGameplayTag& SocketTag, bool bOverridePitch = false, float PitchOverride = 0.0f);

	UFUNCTION()
	void OnRangedMontageFinished();

	UFUNCTION()
	void OnDryFireInputReleased(float TimeHeld);

	UFUNCTION()
	virtual void HandleProjectileSpawnNotify();

	// 파생 클래스가 발사 직전 최종 회전을 보정할 수 있는 훅. 기본은 무보정. (예: SpreadRangedAttack의 탄 분산)
	virtual FRotator AdjustProjectileSpawnRotation(const FRotator& InRotation);

	// 파생 클래스가 발사 위치(총구)를 보정할 수 있는 훅. 기본은 소켓 위치 그대로. (예: 미니건의 좌/우 총구) ( KAN-782 )
	virtual FVector AdjustProjectileSpawnLocation(const FVector& InSocketLocation, const FRotator& InRotation) { return InSocketLocation; }

	// 장착 무기의 카탈로그 AttackSpeed를 공격 몽타주 재생률로 쓴다. 값이 없으면 DefaultAttackMontagePlayRate로 폴백한다.
	// [260908] KAN-590: Spread 전용이던 구현을 베이스로 올려 샷건/버스트도 무기별 공격속도를 따르게 했다.
	virtual float GetAttackMontagePlayRate() const;

	UPROPERTY(EditDefaultsOnly, Category="Ranged", meta=(ClampMin="0.01"))
	float DefaultAttackMontagePlayRate = 1.0f;

	UFUNCTION()
	void OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	bool TryExtractTargetLocation(const FGameplayAbilityTargetDataHandle& DataHandle, FVector& OutTargetLocation) const;
	bool IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const;
	bool GetEquippedWeaponAmmo(FGameplayTag& OutAmmoItemType, int32& OutAmmoCostPerShot) const;

	// 장착 무기의 CritZone Fragment가 있으면 그 값을, 없으면 DefaultCritZone을 돌려준다.
	const FInv_WeaponCritZoneFragment& GetEffectiveCritZone() const;
	static bool ShouldPlayDryFireSFXForState(bool bHasEquippedRangedWeapon, bool bHasAmmoForShot);
	bool ShouldPlayDryFireSFX() const;

	// 탄창이 비었을 때 자동 재장전을 시도한다. 재장전 어빌리티가 실제로 활성화되면 true.
	// 채울 탄약이 있는지는 재장전 어빌리티가 쓰는 것과 같은 조건(CanReloadEquippedWeapon)으로 본다.
	bool TryStartAutoReloadOnEmptyMagazine();
	void PlayDryFireSFX() const;
	bool HasEquippedRangedWeapon(const FGameplayAbilityActorInfo* ActorInfo) const;
	virtual bool HasEquippedRangedWeapon() const;
	virtual bool HasAmmoForShot() const;
	bool MatchesRequiredWeaponItemId(const FGameplayAbilityActorInfo* ActorInfo) const;
	// 이미 찾아 둔 장착 무기로 판정한다. 발동 검사에서 장착 무기를 두 번 찾지 않으려고 둔다. ( 261020 )
	bool MatchesRequiredWeaponItemId(const UInv_InventoryItem* EquippedWeapon) const;
	virtual bool ShouldFireOnlyOncePerActivation() const;
	void BindMontageDelegates(UAnimInstance* AnimInstance);
	void UnbindMontageDelegates();

	FVector CachedTargetLocation = FVector::ZeroVector;
	TWeakObjectPtr<UAnimInstance> CurrentAnimInstance;
	TWeakObjectPtr<UAnimMontage> CurrentMontage;
	int32 CurrentMontageInstanceID = INDEX_NONE;
	bool bProjectileSpawnedForCurrentActivation = false;
};
