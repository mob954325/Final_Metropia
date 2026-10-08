/**
 * @class : 캐릭터 시스템을 구현하기 위한 클래스
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "Metropia/Interaction/MetropiaCombatInterface.h"
#include "Metropia/Interaction/MetropiaInteractableInterface.h"
#include "GameFramework/Character.h"
#include "MetropiaCharacter.generated.h"

class UMetropiaWorldMinimapComponent;
class UMetropiaBattleBoardMapComponent;
class UAbilitySystemComponent;
class UMetropiaAbilitySetupComponent;
class UMetropiaAbilitySystemComponent;
class UMetropiaAttributeSet;
class UMetropiaCharacterPresentationComponent;
class UMetropiaCombatComponent;
class UMetropiaInteractionComponent;
class UMetropiaLifeStateComponent;
class UAnimMontage;
class USkeletalMeshComponent;

UCLASS()
class METROPIA_API AMetropiaCharacter : public ACharacter, public IAbilitySystemInterface, public IMetropiaCombatInterface, public IMetropiaInteractableInterface
{
	GENERATED_BODY()

public:
	AMetropiaCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	void RequestNameTagRefresh();

	void FaceTargetLocation(const FVector& TargetLocation);
	bool CanServerStartComboAttack(const FGameplayTag& MontageTag) const;
	void BroadcastComboAttackMontage(UAnimMontage* Montage, const FGameplayTag& MontageTag);

protected:
	virtual void BeginPlay() override;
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

	// IMetropiaInteractableInterface 선언부
	virtual TArray<FInteractionMontageContainer> GetInteractionMontages_Implementation() override;
	virtual FInteractionMontageContainer GetInteractionMontageByTag_Implementation(const FGameplayTag& InteractionTag) override;
	virtual FVector GetInteractionSocketLocation_Implementation(const FGameplayTag& InteractionTag) override;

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

	// Dungeon 레벨의 맵 기능 관련 컴포넌트 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaBattleBoardMapComponent> BattleBoardMap;

private:
	void RefreshPresentation();
	void TryCreateBattleBoardMap();
};
