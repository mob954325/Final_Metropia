#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "MeropiaCookingLevelCharacter.generated.h"

class UMetropiaAbilitySystemComponent;
class UMetropiaAbilitySetupComponent;
class UMetropiaRoutingRangeComponent;
class UMeropiaCookingHeldItemComponent;
class UMetropiaFootstepDustComponent;
class UWidgetComponent;

/**
 * @brief 요리 레벨에서 사용할 캐릭터 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMeropiaCookingLevelCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMeropiaCookingLevelCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category="Cooking|Components")
	UMeropiaCookingHeldItemComponent* GetHeldItemComponent() const { return HeldItemComponent; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// HeldItemComponent->OnHeldItemChangedNative에 물려서, 들고 있는 아이템이 바뀔 때마다
	// HeldItemIconWidget에 아이콘을 반영/숨김한다.
	UFUNCTION()
	void RefreshHeldItemIcon();

public:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaAbilitySetupComponent> AbilitySetupComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaRoutingRangeComponent> RoutingRangeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMeropiaCookingHeldItemComponent> HeldItemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaFootstepDustComponent> FootstepDustComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UWidgetComponent> HeldItemIconWidget;
	
private:
	// 상호작용 강조용
	AActor* FindClosestWorldInteractable() const;
	void RefreshFocusedInteractable();
	void SetFocusedInteractable(AActor* NewTarget);

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> FocusedInteractable;

	FTimerHandle InteractionFocusTimerHandle;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Interaction")
	float InteractionFocusUpdateInterval = 0.05f;
};
