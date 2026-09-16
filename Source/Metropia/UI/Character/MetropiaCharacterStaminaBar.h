/**
 * @class : HUD에 표시되는 스태미나 바입니다.
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "MetropiaCharacterStaminaBar.generated.h"

class UTextBlock;
class ACharacter;
class UAbilitySystemComponent;
struct FOnAttributeChangeData;

UCLASS()
class METROPIA_API UMetropiaCharacterStaminaBar : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> Stamina_ProgressBar;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Stamina;

	// 이 스태미나 바가 바라볼 캐릭터를 지정합니다
	UFUNCTION(BlueprintCallable, Category="Metropia|Stamina")
	void SetOwnerCharacter(ACharacter* InCharacter);

	UFUNCTION(BlueprintPure, Category="Metropia|Stamina")
	ACharacter* GetOwnerCharacter() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Stamina")
	float GetStamina() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Stamina")
	float GetMaxStamina() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Stamina")
	float GetStaminaPercent() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;

	FDelegateHandle StaminaChangedDelegateHandle;
	FDelegateHandle MaxStaminaChangedDelegateHandle;

	UAbilitySystemComponent* GetOwnerAbilitySystemComponent() const;
	void BindAttributeDelegates();
	void UnbindAttributeDelegates();
	void RefreshStaminaBar();
	void HandleStaminaChanged(const FOnAttributeChangeData& Data);
	void HandleMaxStaminaChanged(const FOnAttributeChangeData& Data);
};
