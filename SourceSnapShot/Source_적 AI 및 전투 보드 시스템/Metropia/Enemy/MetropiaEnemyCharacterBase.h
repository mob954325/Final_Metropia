#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySpecHandle.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "GameFramework/Character.h"
#include "MetropiaEnemyDatas.h"
#include "MetropiaEnemyStatsDataAsset.h"
#include "MetropiaEnemyCharacterBase.generated.h"

class UMetropiaVisibilityGatedComponent;
class UInv_InventoryComponent;
class UMetropiaEnemyWidgetComponent;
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
class METROPIA_API AMetropiaEnemyCharacterBase : public ACharacter, public IAbilitySystemInterface, public IMetropiaCombatInterface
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

	/**
	 * @brief FindAttackAbilityHandle로 찾은 SpecHandle을 직접 활성화하는 TryAttack 오버로드.
	 * @details 태그 오버로드는 DynamicAbilityTags(입력 태그)로 스펙을 다시 찾지만,
	 *			이 오버로드는 이미 확정된 핸들을 그대로 활성화하므로
	 *			"찾은 어빌리티 == 실행되는 어빌리티"가 보장된다.
	 *			SpecHandle은 Blueprint 비호환 타입이므로 UFUNCTION으로 노출하지 않는다.
	 * @param targetActor 피격 엑터
	 * @param attackAbilityHandle 활성화할 공격 Ability의 SpecHandle
	 * @return 성공여부
	 */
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
	virtual void Die_Implementation() override;
	virtual void OnHit_Implementation(AActor* SourceActor, AActor* TargetActor) override;
	void SetMeshCollisionOnDead();
	
	// 임시로 추가한 사망 시 인벤토리 내용 제거 함수
	void SetRandomDropOnDead();
	
	// GAS 초기화와 시작 Ability / Attribute 적용
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaAbilitySetupComponent> AbilitySetupComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abilities")
	TObjectPtr<UMetropiaAbilitySystemComponent> AbilitySystemComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abilities")
	TObjectPtr<UMetropiaAttributeSet> AttributeSet;

	// 공격 몽타주, 무기 소켓, 바라보기 같은 전투 기능 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCombatComponent> CombatComponent; // todo 적 공격 시 owner 등록 안된다고 나옴 (0612)

	// 죽음 상태와 래그돌 처리 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaLifeStateComponent> LifeStateComponent;
	
	//외형 갱신, 네임태그, 머리 위 체력바 연결 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCharacterPresentationComponent> PresentationComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaEnemyWidgetComponent> EnemyWidgetComponent;
	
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

	/**
	 * @brief 두 TryAttack 오버로드가 공유하는 공격 가능 조건 검사.
	 * @details 권한, 타깃/ASC 유효성, 상태, 사망, 스탯, 사거리, 쿨다운을 검사한다.
	 *			활성화(TryActivateAbility*)와 lastAttackTime 갱신은 호출부에서 처리한다.
	 * @param targetActor 피격 엑터
	 * @return 공격 가능하면 true
	 */
	bool CanTryAttack(AActor* targetActor);

	// === Debug ===
	void DrawAttackRangeDebug() const;
};
