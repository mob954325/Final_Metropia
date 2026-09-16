#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MetropiaAbilityInputComponent.generated.h"

class UInv_InventoryControllerComponent;
class UMetropiaAbilitySystemComponent;
class APlayerController;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaAbilityInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaAbilityInputComponent();

	void OpenInventoryWidget();
	void InteractItem();
	void CursorTrace();
	void InputTagPressed(FGameplayTag InputTag);
	void InputTagReleased(FGameplayTag InputTag);
	void InputTagHeld(FGameplayTag InputTag);

	bool HasMatchingGameplayTag(const FGameplayTag& GameplayTag) const;
	
	UPROPERTY(EditDefaultsOnly, Category = "Inventory|Input", meta=(Categories="InputTag"))
	FGameplayTag PrimaryInteractInputTag;
	
	UPROPERTY(EditDefaultsOnly, Category = "Inventory|Input", meta=(Categories="InputTag"))
	FGameplayTag ToggleInventoryInputTag;

private:
	APlayerController* GetOwningPlayerController() const;
	UMetropiaAbilitySystemComponent* GetMetropiaAbilitySystemComponent() const;
	bool GetCursorWorldLocation(FVector& OutCursorWorldLocation) const;

	bool bAutoRunning = false;
	
	void TryOpenBattleBoard();
};
