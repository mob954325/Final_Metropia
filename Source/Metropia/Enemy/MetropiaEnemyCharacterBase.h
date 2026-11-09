/*
* [261015] 퀘스트 처치 집계용 몬스터 식별 GameplayTag 추가
* [261019] 플레이어 처치 시 DungeonGameMode 처치 수 집계(NotifyKillCountByPlayer) 추가
*/
// @date 2026-10-15
// @date 2026-10-19
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySpecHandle.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "GameFramework/Character.h"
#include "Curves/CurveFloat.h" // FRuntimeFloatCurve (DissolveCurve)
#include "MetropiaEnemyDatas.h"
#include "MetropiaEnemyStatsDataAsset.h"
#include "Metropia/MetropiaAbilityTypes.h"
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
class UMaterialInterface;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyDead);

// 풀링 이벤트용 네이티브 델리게이트. 적이 풀로 돌아갈 때(스포너 집계), 풀에서 다시 나올 때(미니맵 아이콘) 쓴다. ( 261022 )
class AMetropiaEnemyCharacterBase;
DECLARE_MULTICAST_DELEGATE_OneParam(FMetropiaEnemyPoolEvent, AMetropiaEnemyCharacterBase*);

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
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

public:
	// ===== 풀링 ( 261022 ) =====
	// 설계: Content/Developers/user/EnemyPooling/Design.md
	// 풀을 쓸 수 있는 클래스인지. 상태가 복잡한 클래스(미믹, 천장 거미, 라이벌)는 false로 덮어쓴다.
	virtual bool CanBePooled() const { return bAllowPooling; }

	// 풀 서브시스템이 만든 적인지. 아니면 예전처럼 Destroy된다.
	bool IsPooledInstance() const { return bPooledInstance; }
	void MarkPooledInstance() { bPooledInstance = true; }

	// 풀에서 쉬는 중인지. 숨김, 충돌 끔, AI 정지 상태다.
	bool IsPooledIdle() const { return bPooledIdle; }

	// 서버 전용. 쓰던 적을 쉬는 상태로 만든다. 스포너 집계용 OnReleasedToPool을 한 번 알린다.
	void EnterPool();

	// 서버 전용. 쉬던 적을 새 생명으로 되돌려 지정한 자리에 놓는다. 자리를 못 찾으면 다시 쉬는 상태로 돌아가고 false를 돌려준다.
	bool ResetForReuse(const FTransform& SpawnTransform);

	// 적이 풀로 돌아갈 때 한 번 알린다. 알린 뒤 비운다.
	FMetropiaEnemyPoolEvent OnReleasedToPool;

	// 풀에서 다시 나온 적. 서버와 클라이언트 모두에서 불린다. 새로 스폰된 적은 월드 스폰 이벤트로 알려지므로 여기에 오지 않는다.
	static FMetropiaEnemyPoolEvent& OnEnemyActivated();

	// 사망 후 수명(디졸브 길이 + DissolveRemoveMargin, 커브가 없으면 5초)이 만료되면 풀 적은 파괴하지 않고 풀로 돌려보낸다.
	virtual void LifeSpanExpired() override;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(blueprintCallable)
	void SetMaxSpeed(float maxSpeed);

	UFUNCTION(BlueprintCallable)
	EEnemyState GetState() const;

	UFUNCTION(BlueprintCallable)
	virtual void SetState(EEnemyState newState);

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

	// 아이템 드랍(주머니 생성) 없이 사망시킨다. 그 외 사망 연출과 OnDead 브로드캐스트는 일반 사망(Die)과 같다.
	// 열차 출발 트리거 박스 처치처럼 보상이 없어야 하는 사망에 사용한다. (서버 전용)
	void DieWithoutDrop(AActor* SourceActor);

	// true인 동안 Chase 상태로 들어가지 못한다. (SetState와 AI 컨트롤러의 플레이어 재탐색이 모두 막힌다.)
	// 필드에 배치된 미믹/거미처럼 깨어나기 전에는 Idle로 대기해야 하는 개체에 켜 둔다.
	// 깨어나는 시점(Wake, 거미 활성화)이나 스포너 소환 시점에 SetChaseBlocked(false)로 풀어 준다.
	UFUNCTION(BlueprintCallable, Category="AI")
	void SetChaseBlocked(bool bBlocked);

	UFUNCTION(BlueprintPure, Category="AI")
	bool IsChaseBlocked() const { return bBlockChase; }

	// 몬스터 식별 태그. 시작 후 DT로 덮어쓴 CDO 값을 반환하므로 인스턴스 생성 시점과 무관하다.
	UFUNCTION(BlueprintPure, Category="Quest")
	FGameplayTag GetMonsterTag() const;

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

	// 풀로 돌아갈 때 서브클래스가 자기 타이머/연출을 정리하는 훅. 서버에서만 불린다.
	virtual void OnEnterPool() {}

	// 풀에서 다시 나올 때 서브클래스가 자기 상태를 되돌리는 훅. 베이스 초기화가 끝난 뒤 서버에서만 불린다.
	virtual void OnResetForReuse() {}

	// false로 두면 이 BP 클래스는 풀을 쓰지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Pooling")
	bool bAllowPooling = true;

	// 원거리 명중 시 혈흔을 남길지 여부. 고스트/미믹상자 등 하위 클래스가 생성자에서 false로 뒤집어 제외할 수 있다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
	bool bCanBleed = true;

	// 임시로 추가한 사망 시 인벤토리 내용 제거 함수
	void SetRandomDropOnDead();

	// 활성화되어 있으면 바로 추격(Chase)하지 못하게 막는다. 기본값은 false(기존 동작 유지).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI")
	bool bBlockChase = false;

	// true인 동안 Die_Implementation에서 SetRandomDropOnDead를 건너뛴다.
	// DieWithoutDrop이 사망 호출 동안만 켰다가 되돌리므로, 일반 사망에는 영향을 주지 않는다.
	bool bSkipDropOnDead = false;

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

	// 사망 래그돌 넉백 세기. 처치한 무기에 KnockBackPower가 없을 때(0)만 쓰는 기본값이다. ( 260929 : KAN-799 )
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat")
	float KnockBackPower = 3850.f;

	// 방금 맞은 공격의 넉백 설정. OnHit/Die 직전에 AttributeSet이 넣어준다.
	// 무기 넉백이 0이면 KnockBackPower를 쓴다. 공중 넉백은 RPG/수류탄만 켜져 있다.
	float IncomingWeaponKnockBackPower = 0.f;
	FMetropiaAirKnockBack IncomingAirKnockBack;

	// 공중 넉백으로 떠 있는 중인지. 떠 있는 동안 AI를 멈추고, 착지하면 원래 상태로 돌린다. ( 260929 : KAN-799 )
	bool bInAirKnockBack = false;
	EEnemyState StateBeforeAirKnockBack = EEnemyState::Idle;
	FTimerHandle AirKnockBackTimeoutHandle;

	// 착지 판정이 안 오는 경우(낭떠러지 등)를 대비한 공중 넉백 최대 유지 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat", meta=(ClampMin="0.1"))
	float AirKnockBackTimeout = 2.f;

	// 살아있는 적을 공중으로 띄운다. 땅 위에 있지 않은 적(비행형 등)은 띄우지 않고 false를 돌려준다.
	bool TryLaunchAirKnockBack(AActor* Attacker);
	void EndAirKnockBack();

	virtual void Landed(const FHitResult& Hit) override;

public:
	void SetIncomingKnockBack(float InWeaponKnockBackPower, const FMetropiaAirKnockBack& InAirKnockBack, float InDamage);

	// 무기 넉백이 있으면 무기 값, 없으면 몬스터 기본값. 월드 없이 테스트하기 위해 분리했다.
	static float ResolveDeathKnockBackPower(float WeaponKnockBackPower, float DefaultKnockBackPower);

	// 공중 넉백 발사 속도. 공격자 반대(= 발사 방향) 수평 속도 + 위쪽 속도. 위치가 겹치면 위로만 뜬다.
	static FVector CalculateAirLaunchVelocity(const FVector& SelfLocation, const FVector& AttackerLocation, const FMetropiaAirKnockBack& AirKnockBack);

	// 사망 래그돌 임펄스. 공중 넉백이 켜져 있으면 위쪽 성분이 더해진다.
	static FVector CalculateDeathImpulse(const FVector& SelfLocation, const FVector& AttackerLocation, float Power, const FMetropiaAirKnockBack& AirKnockBack);

protected:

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

	// true면 피격당해도 Hurt 상태로 전환하지 않는다. 멧돼지처럼 공격 준비 중 끊기면 안 되는 적에 켠다.
	// 기본값은 false(기존 동작 유지). 사망 처리에는 영향이 없다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Hit Reaction")
	bool bBlockHurtState = false;

	// 누적 대미지가 이 값에 도달하면 넉백을 한 번 적용한다. 0이면 매 피격마다 적용한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat|Hit Reaction", meta=(ClampMin="0.0"))
	float HitKnockBackDamageThreshold = 100.f;

	// 마지막 피격 후 이 시간 동안 추가 대미지가 없으면 누적값을 초기화한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat|Hit Reaction", meta=(ClampMin="0.01", Units="s"))
	float HitKnockBackDamageResetDelay = 3.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Combat|Hit Reaction")
	float AccumulatedHitKnockBackDamage = 0.f;

	float IncomingHitDamage = 0.f;
	FTimerHandle HitKnockBackDamageResetTimerHandle;
	bool AccumulateHitKnockBackDamage(float Damage);
	void ResetHitKnockBackDamage();

	// Skeletal mesh overlay used for a brief hit flash. Assign in enemy Blueprint defaults.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Hit Reaction")
	TObjectPtr<UMaterialInterface> HitOverlayMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Hit Reaction", meta=(ClampMin="0.01"))
	float HitOverlayDuration = 0.15f;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayHitOverlay();

	void RestoreHitOverlay();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> PreviousHitOverlayMaterial;

	FTimerHandle HitOverlayTimerHandle;
	bool bHitOverlayActive = false;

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

	// ===== 풀링 내부 ( 261022 ) =====
	// 쉬는 중이면 모든 클라이언트도 숨기고 충돌을 끈다. false로 돌아오면 시각 상태도 되돌린다.
	UPROPERTY(ReplicatedUsing = OnRep_PooledIdle)
	bool bPooledIdle = false;

	UFUNCTION()
	void OnRep_PooledIdle();

	// 숨김/충돌/틱/애님/시야 게이팅을 쉬는 상태 또는 활동 상태로 맞춘다. 서버와 클라이언트 공통.
	void ApplyPooledIdleState(bool bIdle);

	// 래그돌 해제, 메시 재부착, 충돌 프로필, 디졸브 값, 히트 오버레이를 되돌린다. 서버와 클라이언트 공통.
	void RestoreVisualsForReuse();

	// 사망/전투에서 걸린 타이머를 모두 정지한다.
	void ClearPoolTimers();

	// 풀을 쓰기 전의 값을 기억해 둔다. 되돌릴 기준이다.
	void CacheInitialPoolState();

	// GAS 초기화가 끝난 직후의 속성 값(체력/마나/스태미나/이동속도 배율)을 기억해 두고, 재사용 때 그 값으로 직접 되돌린다.
	// 시작 GE(GE_InitVitals)를 다시 적용하면 Mana/MaxStamina/Stamina의 ADD_BASE가 재사용마다 쌓이기 때문이다. ( 261022 )
	void CacheInitialAttributes();
	void RestoreInitialAttributes();
	TArray<float> InitialAttributeValues;

	bool bPooledInstance = false;
	bool bInitialStateCached = false;
	float InitialMaxWalkSpeed = 0.f;
	bool bInitialBlockChase = false;
	bool bInitialInvulnerable = false;
	bool bInitialManageWidgetVisibility = true;
	ECollisionEnabled::Type InitialCapsuleCollisionEnabled = ECollisionEnabled::QueryAndPhysics;
	ECollisionEnabled::Type InitialMeshCollisionEnabled = ECollisionEnabled::NoCollision;
	FName InitialMeshCollisionProfile = NAME_None;
	FTransform InitialMeshRelativeTransform = FTransform::Identity;

	// DeathMaterialInstances와 같은 순서. BeginPlay에서 MID를 만들 때 처음 DissolveAmount를 기억한다.
	TArray<float> InitialDissolveAmounts;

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

	// 디졸브가 끝난 뒤 액터를 제거(풀 반환)하기까지 더 기다리는 시간(초).
	// 사망 후 제거 시점 = 디졸브 길이(커브 시작~끝 키 간격) + 이 값. 커브가 비어 있으면 기존 5초를 쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta = (AllowPrivateAccess = true, ClampMin = "0.0", Units = "s"))
	float DissolveRemoveMargin = 0.5f;

	// UpdateDissolve가 실제로 도는 시간(초). 커브가 없거나 키가 없으면 음수.
	float GetDissolveDuration() const;

	// 사망으로 걸린 5초 고정 수명을 디졸브 길이 + 여유로 다시 잡는다. 서버에서만 의미 있다.
	void ApplyDissolveLifeSpan();
	
	// === Debug ===
	void DrawAttackRangeDebug() const;

	friend class UMetropiaMonsterInfoSubsystem;

	// 몬스터 식별 태그. DT_MonsterInfo에 행이 있으면 시작 시 이 BP의 CDO 값이 DT 값으로 바뀐다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Quest", meta = (AllowPrivateAccess = true, Categories = "Monster"))
	FGameplayTag MonsterTag;

	// 플레이어가 처치했을 때만 퀘스트 처치 수를 알린다. 열차·자폭 등 SourceActor가 플레이어 폰이 아니면 제외한다.
	void NotifyQuestKilledByPlayer(const AActor* SourceActor) const;

	// 플레이어가 처치했을 때만 DungeonGameMode의 처치 수를 올린다. 서버에서만 GameMode가 있어 클라이언트에서는 무시된다.
	void NotifyKillCountByPlayer(const AActor* SourceActor) const;
};
