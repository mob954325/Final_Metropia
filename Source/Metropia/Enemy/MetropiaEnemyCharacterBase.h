#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySpecHandle.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "GameFramework/Character.h"
#include "MetropiaEnemyDatas.h"
#include "MetropiaEnemyStatsDataAsset.h"
#include "MetropiaEnemyCharacterBase.generated.h"

class USphereComponent;
class AMetropiaLootableActor;
class UMetropiaVisibilityGatedComponent;
class UInv_InventoryComponent;
class UMetropiaEnemyWidgetComponent;
class UMetropiaInteractionIconComponent;
class UMetropiaCharacterPresentationComponent;
class UMetropiaLifeStateComponent;
class UBehaviorTree;
class UMetropiaAttributeSet;
class UMetropiaAbilitySystemComponent;
class UMetropiaCombatComponent;
class UMetropiaAbilitySetupComponent;
class UMetropiaHitStopComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyDead);

/**
 * @brief 적 기본 클래스
 * @authors 이성호
 * @details 적 기본 클래스
 *			TryAttack에서 공격관련 GameAbility를 사용하여 공격한다.
 *          모든 클라이언트의 적의 상태, 이동, 공격이 리플리케이션 되어야한다.
 *		    위 내용이 반영되면 해당 줄을 제거한다 ( 260515 : 이성호 )
 *
 */
UCLASS()
class METROPIA_API AMetropiaEnemyCharacterBase : public ACharacter, public IAbilitySystemInterface, public IMetropiaCombatInterface
{
	GENERATED_BODY()

public:
	AMetropiaEnemyCharacterBase();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

public:
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(blueprintCallable)
	void SetMaxSpeed(float maxSpeed);

	UFUNCTION(BlueprintCallable)
	EEnemyState GetState() const;

	UFUNCTION(BlueprintCallable)
	void SetState(EEnemyState newState);

	UFUNCTION(BlueprintCallable)
	bool TryAttack(AActor* targetActor, const FGameplayTag& attackTag);
	bool TryAttack(const FVector& targetLocation, const FGameplayTag& attackTag);
	bool TryAttack(AActor* targetActor, const FGameplayAbilitySpecHandle& attackAbilityHandle);

	void BroadcastMontage(UAnimMontage* Montage);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI")
	TObjectPtr<UMetropiaEnemyStatsDataAsset> AIData;

	UFUNCTION(BlueprintCallable)
	UMetropiaEnemyStatsDataAsset* GetStatsData() const;

	UFUNCTION(BlueprintPure, Category="Vision")
	UMetropiaVisibilityGatedComponent* GetVisibilityGatedComponent() const;

	bool FindAttackAbilityHandle(const FGameplayTag& attackAbilityTag, FGameplayAbilitySpecHandle& outAbilityHandle) const;

	// 위장/연출 및 테스트 더미의 임시 무적 상태를 변경한다.
	UFUNCTION(BlueprintCallable)
	void SetInvulnerable(bool bNewInvulnerable);

	FOnEnemyDead OnDead; // 사망 시 호출되는 델리게이트
	
protected:
	// 서버를 제외한 모든 클라이언트한테 몽타주 실행 요청
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayAnimMontage(UAnimMontage* montage);

	// IMetropiaCombatInterface 선언부
	virtual TArray<FMontageTagContainer> GetAttackMontages_Implementation() override;
	virtual FMontageTagContainer GetMontageTagContainersByTag_Implementation(const FGameplayTag& MontageTag) override;
	virtual FVector GetCombatSocketLocation_Implementation(const FGameplayTag& MontageTag) override;
	virtual bool IsDead_Implementation() const override;
	virtual void Die_Implementation(AActor* SourceActor) override;
	virtual void OnHit_Implementation(AActor* SourceActor, AActor* TargetActor) override;
	virtual bool IsInvulnerable_Implementation() const override;
	virtual bool CanBleed_Implementation() const override;
	
	void SetMeshCollisionOnDead();

	// 원거리 명중 시 혈흔을 남길지 여부. 고스트/미믹상자 등 하위 클래스가 생성자에서 false로 뒤집어 제외할 수 있다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
	bool bCanBleed = true;

	// 임시로 추가한 사망 시 인벤토리 내용 제거 함수
	void SetRandomDropOnDead();

	// 공격 시 추가 실행할 함수
	virtual void OnTryAttack();
	
	// 엑터 반대 방향으로 밀려나는 함수
	// 주의: 스켈레탈 메시에 임펄스를 주므로 물리 시뮬레이션이 켜진 뒤(= 사망 후 래그돌)에만 의미가 있다.
	void KnockBackToAttacker(AActor* Actor);

	// 사망 래그돌이 이동한 위치에 맞춰 액터 루트(캡슐)의 XY 위치를 보정한다.
	void SyncCapsuleLocationToMesh();

	// 사망 후 래그돌 위치를 캡슐에 반영하기까지 기다리는 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat", meta=(ClampMin="0.0"))
	float CapsuleLocationSyncDelay = 1.f;

	FTimerHandle CapsuleLocationSyncTimerHandle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat")
	float KnockBackPower = 3850.f;

	// 살아있는 상태로 피격당했을 때 공격자 반대 방향으로 밀려나는 함수.
	// 살아있는 적은 래그돌이 아니라 CharacterMovement로 움직이므로 임펄스가 아니라 LaunchCharacter를 쓴다. ( 260908 : KAN-590 )
	void LaunchKnockBackFromAttacker(AActor* Actor);

public:
	// 넉백 속도를 위치 두 개와 세기만으로 구하는 순수 함수. 월드 없이 테스트하기 위해 분리했다.
	// 수직 성분을 제거해 맞을 때마다 적이 뜨는 것을 막고, 두 위치가 겹치면 영벡터를 돌려준다.
	static FVector CalculateKnockBackVelocity(const FVector& SelfLocation, const FVector& AttackerLocation, float Power);

protected:

	// 생존 피격 넉백 세기. 사망 래그돌용 KnockBackPower와 단위도 목적도 달라서 따로 둔다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat", meta=(ClampMin="0.0"))
	float HitKnockBackPower = 260.f;

	// GAS 초기화와 시작 Ability / Attribute 적용
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaAbilitySetupComponent> AbilitySetupComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abilities")
	TObjectPtr<UMetropiaAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abilities")
	TObjectPtr<UMetropiaAttributeSet> AttributeSet;

	// 공격 몽타주, 무기 소켓, 바라보기 같은 전투 기능 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCombatComponent> CombatComponent;

	// 죽음 상태와 래그돌 처리 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaLifeStateComponent> LifeStateComponent;

	//외형 갱신, 네임태그, 머리 위 체력바 연결 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCharacterPresentationComponent> PresentationComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaEnemyWidgetComponent> EnemyWidgetComponent;

	// 상호작용 아이콘용 트리거 스피어와 위젯컴포넌트 생성/표시 담당 ( 260727 : 강성근 )
	// 적은 상호작용 할 필요가 없어서 제거 ( 260907 : 이성호 )
	// UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	// TObjectPtr<UMetropiaInteractionIconComponent> InteractionIconComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UInv_InventoryComponent> InventoryComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaVisibilityGatedComponent> VisibilityGatedComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Components|Loot")
	TSubclassOf<AMetropiaLootableActor> LootableActorClass; // 사망 시 생성할 시체 주머니

	// 피격 순간 짧게 시간을 늦춰 타격의 무게를 만드는 컴포넌트 ( 260908 : KAN-590 )
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaHitStopComponent> HitStopComponent;
	
	// Eye 
	void UpdateEyeGlowDirection();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category="Components")
	TObjectPtr<UStaticMeshComponent> LeftEyeSphereComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category="Components")
	TObjectPtr<UStaticMeshComponent> RightEyeSphereComponent;
	
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LeftEyeMaterialInstance;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RightEyeMaterialInstance;
	
	UFUNCTION()
	void SetDeactiveEyeGlow(bool bIsVisible);

private:
	AMetropiaLootableActor* CreateLootableActor();
	
	// 적 현재 상태
	// note : 리플리케이션 해서 모든 클라이언트가 적의 상태를 알고 수정해야함.
	UPROPERTY(ReplicatedUsing = OnRep_CurrentState, EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	EEnemyState currentState = EEnemyState::Idle;

	UFUNCTION()
	void OnRep_CurrentState();

	// OnRep_CurrnetState의 내용을 서버에서 실행하는 함수
	void OnCurrentStateChange();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float lastAttackTime = -100000.f;

	// 미믹상자처럼 위장 중에는 데미지를 받지 않는 몬스터를 위한 무적 플래그.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta = (AllowPrivateAccess = true))
	bool bIsInvulnerable = false;

	bool CanTryAttack(AActor* targetActor);

	// TryAttack(FVector, FGameplayTag)가 공유하는 위치 기반 공격 가능 조건 검사.
	bool CanTryAttackLocation(const FVector& targetLocation);

	// 디졸브에 사용할 머터리얼 모음
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DeathMaterialInstances;	

	void StartDissolve();
	void UpdateDissolve();
	FTimerHandle DissolveTimerHandle;
	float DissolveStartTime = 0.0f;
	bool bHasStartedDissolve = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta = (AllowPrivateAccess = true))
	FRuntimeFloatCurve DissolveCurve;
	
	// === Debug ===
	void DrawAttackRangeDebug() const;
};
