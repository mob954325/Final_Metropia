#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MetropiaAbilityInputComponent.generated.h"

class UMetropiaAbilitySystemComponent;
class APlayerController;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaAbilityInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaAbilityInputComponent();

	void InputTagPressed(FGameplayTag InputTag);
	void InputTagReleased(FGameplayTag InputTag);
	void InputTagHeld(FGameplayTag InputTag);

	bool HasMatchingGameplayTag(const FGameplayTag& GameplayTag) const;

private:
	APlayerController* GetOwningPlayerController() const;
	UMetropiaAbilitySystemComponent* GetMetropiaAbilitySystemComponent() const;
	bool GetCursorWorldLocation(FVector& OutCursorWorldLocation) const;

	bool bAutoRunning = false;
	
	void TryOpenBattleBoard();
};
