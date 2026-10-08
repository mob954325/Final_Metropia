/**
 * @class : 캐릭터 시스템을 구현하기 위한 클래스
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GenericTeamAgentInterface.h" // 적이 ai perception을 사용해서 추가함 ( 260519 : 이성호 )
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Interface/MetropiaInteractableInterface.h"
#include "GameFramework/Character.h"
#include "Metropia/Interface/MetropiaNoiseReceiverInterface.h"
#include "MetropiaCharacter.generated.h"

struct FMetropiaCameraProfile;
class UMetropiaNoiseComponent;
class UMetropiaMouseBeam;
class UMetropiaWorldMinimapComponent;
class UMetropiaBattleBoardMapComponent;
class UAbilitySystemComponent;
class UMetropiaAbilitySetupComponent;
class UMetropiaAbilitySystemComponent;
class UMetropiaAttributeSet;
class UMetropiaCharacterPresentationComponent;
class UMetropiaCombatMouseChasing;
class UMetropiaCombatComponent;
class UMetropiaInteractionComponent;
class UMetropiaLifeStateComponent;
class UMetropiaRoutingRangeComponent;
class UMetropiaVisionVignetteComponent;
class UMetropiaHitVignetteComponent;
class UMetropiaHitBlurComponent;
class UAnimMontage;
class UCameraComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class USceneComponent;
class USpringArmComponent;

USTRUCT(BlueprintType)
struct FMetropiaEquippedWeaponVisualState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMesh> WeaponMesh = nullptr;

	UPROPERTY()
	FName AttachSocketName{TEXT("WeaponHandSocket")};

	UPROPERTY()
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY()
	bool bHasWeaponMesh = false;
};

UCLASS()
class METROPIA_API AMetropiaCharacter : public ACharacter, public IAbilitySystemInterface,
                                        public IMetropiaCombatInterface, public IMetropiaInteractableInterface,
                                        public IGenericTeamAgentInterface, public IMetropiaNoiseReceiverInterface
{
	GENERATED_BODY()

public:
	AMetropiaCharacter();

	virtual void PostInitProperties() override;

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	void RequestNameTagRefresh();

	void FaceTargetLocation(const FVector& TargetLocation);
	bool CanServerStartComboAttack(const FGameplayTag& MontageTag) const;
	void BroadcastComboAttackMontage(UAnimMontage* Montage, const FGameplayTag& MontageTag);

	UFUNCTION(BlueprintCallable, Category="Combat|Weapon")
	void SetEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName, FTransform RelativeTransform);
	
	UFUNCTION(BlueprintCallable, Category="Combat|Weapon")
	USkeletalMeshComponent* GetWeaponMeshComponent(); // note : muzzle notify에서 무기 메쉬를 찾기 위한 함수가 필요해서 추가 ( 260616 : 이성호 )

	UFUNCTION(BlueprintPure, Category="Character|Outline")
	USkeletalMeshComponent* GetCharacterOutlineMeshComponent() const;

	UFUNCTION(BlueprintPure, Category="Vision")
	UMetropiaVisionVignetteComponent* GetVisionVignetteComponent() const;

	UFUNCTION(BlueprintPure, Category="Vision")
	UMetropiaHitVignetteComponent* GetHitVignetteComponent() const;

	UFUNCTION(BlueprintPure, Category="Combat")
	UMetropiaHitBlurComponent* GetHitBlurComponent() const;

	UFUNCTION(BlueprintCallable, Category="Combat|Weapon")
	void ClearEquippedWeaponMesh();

	UFUNCTION(BlueprintCallable, Category="Combat|Aim")
	void SetRangedAiming(bool bInRangedAiming);

	UFUNCTION(BlueprintPure, Category="Combat|Aim")
	bool IsRangedAiming() const { return bIsRangedAiming; }

	// 사격 순간 호출. 조준 포즈 홀드를 처음부터 다시 시작한다.
	void BeginFireAimPose();

	// ABP가 조준 포즈를 켜야 하는지. 우클릭 조준 중이거나 사격 홀드 중이면 true.
	bool ShouldUseAimPose() const;

	UFUNCTION(BlueprintCallable, Category="Combat|Movement")
	void SetCombatReloading(bool bInCombatReloading);

	UFUNCTION(BlueprintPure, Category="Combat|Movement")
	bool IsCombatReloading() const { return bIsCombatReloading; }

	UFUNCTION(BlueprintCallable, Category="Combat|Movement")
	void SetRunning(bool bInRunning);

	UFUNCTION(BlueprintPure, Category="Combat|Movement")
	bool IsRunning() const { return bIsRunning; }

	UFUNCTION(BlueprintPure, Category="Combat|Stamina")
	bool CanStartRunning() const;

	UFUNCTION(BlueprintPure, Category="Combat|Stamina")
	float GetStamina() const;

	UFUNCTION(BlueprintPure, Category="Combat|Stamina")
	float GetMaxStamina() const;

	UFUNCTION(BlueprintPure, Category="Combat|Stamina")
	bool CanAffordStaminaCost(float Cost) const;

	bool TryConsumeStamina(float Amount);

	UFUNCTION(BlueprintPure, Category="Combat|Movement")
	float GetCombatMoveAnimationPlayRate() const;

	UFUNCTION()
	void TryCreateBattleBoardMap(); // note : GameMode에서 호출하려고 public으로 수정함 ( 260604 : 이성호 )
	
	// 복도 카메라 적용 함수
	UFUNCTION(BlueprintCallable, Category="Combat|Camera")
	void ApplyCameraProfile(const FMetropiaCameraProfile& Profile);

	// 기본 카메라로 복귀 함수
	UFUNCTION(BlueprintCallable, Category="Combat|Camera")
	void RestoreDefaultCameraProfile();

	void UpdateCameraProfile(float DeltaTime); // 카메라 목표 프로파일로 업데이트

	UPROPERTY(EditAnywhere, Category="Character|Outline")
	bool bEnableOccludedSilhouette = true;

	UPROPERTY(EditAnywhere, Category="Character|Outline", meta=(ClampMin="0", ClampMax="255", EditCondition="bEnableOccludedSilhouette"))
	int32 OccludedSilhouetteStencilValue = 2;

	/**
	 * @brief 피격 시 어빌리티를 일괄 취소할 때 살려둘 어빌리티를 식별하는 태그 목록.
	 * @details KAN-364: UAbilitySystemComponent::CancelAbilities()는 ActivationOwnedTags가 아니라
	 *          어빌리티의 AssetTags로 제외 여부를 판정한다. 따라서 여기에 태그를 넣는 것만으로는 부족하고,
	 *          보호할 어빌리티 쪽에서도 같은 태그를 SetAssetTags()로 달아줘야 실제로 살아남는다.
	 */
	UFUNCTION(BlueprintPure, Category="Combat")
	static FGameplayTagContainer GetHitAbilityCancelExclusionTags();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void OnRep_Controller() override;
	virtual void PawnClientRestart() override;

	// IMetropiaCombatInterface 선언부
	virtual TArray<FMontageTagContainer> GetAttackMontages_Implementation() override;
	virtual FMontageTagContainer GetMontageTagContainersByTag_Implementation(const FGameplayTag& MontageTag) override;
	virtual FVector GetCombatSocketLocation_Implementation(const FGameplayTag& MontageTag) override;
	virtual bool IsDead_Implementation() const override;
	virtual void Die_Implementation() override;
	virtual void OnHit_Implementation(AActor* SourceActor, AActor* TargetActor) override;
	virtual bool IsInvulnerable_Implementation() const override;


	// IMetropiaInteractableInterface 선언부
	virtual TArray<FInteractionMontageContainer> GetInteractionMontages_Implementation() override;
	virtual FInteractionMontageContainer GetInteractionMontageByTag_Implementation(const FGameplayTag& InteractionTag) override;
	virtual FVector GetInteractionSocketLocation_Implementation(const FGameplayTag& InteractionTag) override;
	
	// IMetropiaNoiseReceiverInterface 선언부
	virtual void OnNoiseDetected_Implementation(ENoiseType noiseType, const FSubwayLocationData& emitLocation) override;
	
	// Ai Perception에 사용할 id getter/setter
	virtual void SetGenericTeamId(const FGenericTeamId& TeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;

	static bool HasEnoughStamina(float CurrentStamina, float Cost);
	static bool ShouldRegenerateStamina(float TimeSinceLastConsumption, float RegenDelaySeconds);
	static float ApplyStaminaRegen(float CurrentStamina, float MaxStamina, float DeltaTime, float RegenRatePerSecond);
	static bool ShouldUnlockRunReentry(float CurrentStamina, float MaxStamina, float ReentryThresholdPercent);
	static bool ComputeCanStartRunning(float CurrentStamina, bool bIsAiming, bool bIsReentryLocked);
	static float ComputeCombatMoveSpeedMultiplier(
		bool bIsReloading,
		bool bIsAiming,
		bool bIsRunning,
		float ReloadMult,
		float AimMult,
		float RunMult,
		float WalkMult);

	// 사격 조준 포즈 홀드를 DeltaTime만큼 차감한다. 0 아래로 내려가지 않는다.
	static float AdvanceFireAimPoseHold(float RemainingSeconds, float DeltaTime);

	// ABP가 조준 포즈를 켜야 하는지. 우클릭 조준 중이거나 사격 홀드 중이면 true.
	static bool ComputeShouldUseAimPose(bool bIsRangedAiming, bool bIsFireAimPose);

	// GAS 초기화와 시작 Ability / Attribute 적용
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaAbilitySetupComponent> AbilitySetupComponent;

	// 공격 몽타주, 무기 소켓, 바라보기 같은 전투 기능 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCombatComponent> CombatComponent;

	// 상호작용 몽타주와 상호작용 소켓 조회 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaInteractionComponent> InteractionComponent;

	// 죽음 상태와 래그돌 처리 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaLifeStateComponent> LifeStateComponent;

	//외형 갱신, 네임태그, 머리 위 체력바 연결 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCharacterPresentationComponent> PresentationComponent;

	// 로컬별로 가지는 월드미니맵용 리소스 모음 컴포넌트입니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaWorldMinimapComponent> WorldMinimapComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abilities")
	TObjectPtr<UMetropiaAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abilities")
	TObjectPtr<UMetropiaAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	TObjectPtr<USkeletalMeshComponent> Weapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USkeletalMeshComponent> CharacterOutline;

	// Dungeon 레벨의 맵 기능 관련 컴포넌트 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaBattleBoardMapComponent> BattleBoardMap;
	
	// 소음 시스템 기능 컴포넌트 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaNoiseComponent> NoiseComponent;

	// 마우스 커서 방향으로 무기 MuzzleSocket에서 나가는 나이아가라 빔
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaMouseBeam> MouseBeamComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCombatMouseChasing> CombatMouseChasingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaRoutingRangeComponent> RoutingRangeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaVisionVignetteComponent> VisionVignetteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaHitVignetteComponent> HitVignetteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaHitBlurComponent> HitBlurComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim")
	bool bEnableRangedAimCameraOffset = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim", meta=(ClampMin="0.0", UIMin="0.0"))
	float RangedAimCameraOffsetDistance = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim", meta=(ClampMin="0.0", UIMin="0.0"))
	float RangedAimCameraInterpolationSpeed = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim")
	TEnumAsByte<ECollisionChannel> RangedAimCameraTraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float CombatBaseRunSpeed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float RangedAimMoveSpeedMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float ReloadingMoveSpeedMultiplier = 0.166667f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float RangedAimMoveAnimationPlayRateMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float ReloadingMoveAnimationPlayRateMultiplier = 0.166667f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float WalkMoveSpeedMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float RunMoveSpeedMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float WalkMoveAnimationPlayRateMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float RunMoveAnimationPlayRateMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Stamina", meta=(ClampMin="0.0", UIMin="0.0"))
	float RunStaminaDrainPerSecond = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Stamina", meta=(ClampMin="0.0", UIMin="0.0"))
	float StaminaRegenDelaySeconds = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Stamina", meta=(ClampMin="0.0", UIMin="0.0"))
	float StaminaRegenPerSecond = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Stamina", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float RunReentryStaminaPercentThreshold = 0.3f;

	// 적 aiperction 탐지를 위한 team id
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data")
	FGenericTeamId MyTeamID;
	
	// 카메라 변수 ( 20260707 : 이성호 )
	float TargetArmLength = 0.f;				// 현재 스프링암 거리
	float TargetFOV = 0.f;						// 현재 fov
	FRotator TargetCameraRotation = FRotator::ZeroRotator;		// 현재 회전

	float DefaultArmLength = 0.f;				// 기본 스프링암 거리
	float DefaultFOV = 0.f;						// 기본 fov
	FRotator DefaultCameraRotation = FRotator::ZeroRotator;		// 기본 카메라 회전
	float DefaultCameraBlendSpeed = 5.f;		// 기본 블렌드 속도

	float CameraBlendSpeed = 5.f;				// 카메라 블렌드 속도
	bool bHasCapturedCameraDefaults = false;	// 기본 카메라 값 캐싱 여부

private:
	void RefreshPresentation();
	void ApplyEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName, const FTransform& RelativeTransform);
	void UpdateMouseBeamEnabled();
	void UpdateRangedAimCameraOffset(float DeltaTime);
	bool GetRangedAimCameraWorldOffset(FVector& OutWorldOffset) const;
	USpringArmComponent* GetRangedAimCameraSpringArmComponent();
	USceneComponent* GetRangedAimCameraOffsetComponent();
	void RefreshCombatMoveSpeed();
	void UpdateFireAimPose(float DeltaTime);
	void UpdateStamina(float DeltaTime);
	void InitializeThrottleBarStamina(); // 머리 위 스로틀(스태미나) 바 소유자 연결 ( 260720 : 강성근 )

	// 복도/기본 카메라 프로파일 보간용 헬퍼 ( 조준 카메라 헬퍼와 동일한 동적 탐색 방식 )
	void CaptureCameraDefaults();
	UCameraComponent* GetFollowCameraComponent();

	UPROPERTY(ReplicatedUsing=OnRep_EquippedWeaponVisualState)
	FMetropiaEquippedWeaponVisualState EquippedWeaponVisualState;

	UFUNCTION()
	void OnRep_EquippedWeaponVisualState();

	UPROPERTY(ReplicatedUsing=OnRep_RangedAiming)
	bool bIsRangedAiming = false;

	UFUNCTION()
	void OnRep_RangedAiming();

	// 사격으로 진입한 조준 포즈. bIsRangedAiming과 달리 ABP 외의 어떤 부수효과에도 연결하지 않는다.
	// OnRep_은 두지 않는다 — 반응해야 할 부수효과가 없고 애님 인스턴스가 매 프레임 폴링한다.
	UPROPERTY(Replicated)
	bool bIsFireAimPose = false;

	// 남은 홀드 시간(초). 복제하지 않는다 — 권위와 예측 양쪽에서 각자 굴린다.
	float FireAimPoseRemainingSeconds = 0.f;

	// 사격 시점부터 조준 자세를 유지할 시간(초). 몽타주 길이(약 0.53초)를 포함한 총 유지 시간이며,
	// 기본값 1초는 몽타주가 끝난 뒤 약 0.47초를 더 유지한다. 0이면 사격 조준 포즈가 사실상 꺼진다.
	UPROPERTY(EditAnywhere, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0"))
	float FireAimPoseHoldSeconds = 1.f;

	UPROPERTY(ReplicatedUsing=OnRep_CombatReloading)
	bool bIsCombatReloading = false;

	UFUNCTION()
	void OnRep_CombatReloading();

	UPROPERTY(ReplicatedUsing=OnRep_Running)
	bool bIsRunning = false;

	UFUNCTION()
	void OnRep_Running();

	bool bRunReentryLocked = false;
	float TimeSinceLastStaminaConsumption = 0.f;

	float CachedCombatBaseRunSpeed = 0.f;

	TWeakObjectPtr<USceneComponent> RangedAimCameraOffsetComponent;
	FVector RangedAimCameraOriginalRelativeLocation = FVector::ZeroVector;
	bool bHasRangedAimCameraOriginalRelativeLocation = false;

	TWeakObjectPtr<USpringArmComponent> RangedAimCameraSpringArmComponent;
	FVector RangedAimCameraOriginalSpringArmTargetOffset = FVector::ZeroVector;
	bool bHasRangedAimCameraOriginalSpringArmTargetOffset = false;

	TWeakObjectPtr<UCameraComponent> FollowCameraComponent; // 현재 캐릭터를 따라다니는 카메라 
	
	void RefreshMapText();

	void SetPhysicsDelyTimer();

	// SetPhysicsDelyTimer가 대기하는 시간(초). BeginPlay에서 GravityScale을 0으로 낮춰두고,
	// 이 시간이 지나면 1.0으로 되돌린다(스폰 직후 위치가 확정되기 전에 중력으로 낙하가
	// 시작되는 것을 막기 위함).
	UPROPERTY(EditAnywhere, Category="Physics")
	float PhysicsDelaySeconds = 0.2f;

	UPROPERTY()
	FTimerHandle PhysicsDeleyTimer;
};
