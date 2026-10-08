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
class METROPIA_API AMetropiaEnemyCharacterBase : public ACharacter, public IAbilitySystemInterface, public IMetropiaCombatInterface, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	AMetropiaEnemyCharacterBase();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

public:
	virtual void Tick(float DeltaTime) override;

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

	// IMetropiaWorldInteractableInterface 선언부
	// F키 범위 상호작용을 받았을 때, 사망한 적이면 이 적의 루팅 인벤토리를 상호작용한 플레이어의 루팅 창으로 연다.
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;

	// 위장/연출 등으로 임시 무적 상태를 켜고 끄기 위한 setter.
	UFUNCTION(BlueprintCallable)
	void SetInvulnerable(bool bNewInvulnerable);
	void SetMeshCollisionOnDead();

	// 원거리 명중 시 혈흔을 남길지 여부. 고스트/미믹상자 등 하위 클래스가 생성자에서 false로 뒤집어 제외할 수 있다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
	bool bCanBleed = true;

	// 임시로 추가한 사망 시 인벤토리 내용 제거 함수
	void SetRandomDropOnDead();

	// 공격 시 추가 실행할 함수
	virtual void OnTryAttack();
	
	// 엑터 반대 방향으로 밀려나는 함수
	void KnockBackToAttacker(AActor* Actor);	
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat")
	float KnockBackPower = 6000.f;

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
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaInteractionIconComponent> InteractionIconComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UInv_InventoryComponent> InventoryComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaVisibilityGatedComponent> VisibilityGatedComponent;

private:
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

	// === Debug ===
	void DrawAttackRangeDebug() const;
};
