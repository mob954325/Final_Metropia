/**
 * @class : 캐릭터 머리 위에 있는 체력 바입니다.
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "MetropiaCharacterHealthBar.generated.h"

class ACharacter;
class UAbilitySystemComponent;
struct FOnAttributeChangeData;

UCLASS()
class METROPIA_API UMetropiaCharacterHealthBar : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> Health_ProgressBar;

	// 이 체력바가 바라볼 캐릭터를 지정합니다
	UFUNCTION(BlueprintCallable, Category="Metropia|Health")
	void SetOwnerCharacter(ACharacter* InCharacter);

	UFUNCTION(BlueprintPure, Category="Metropia|Health")
	ACharacter* GetOwnerCharacter() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Health")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Health")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Health")
	float GetHealthPercent() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;

	FDelegateHandle HealthChangedDelegateHandle;
	FDelegateHandle MaxHealthChangedDelegateHandle;

	UAbilitySystemComponent* GetOwnerAbilitySystemComponent() const;
	void BindAttributeDelegates();
	void UnbindAttributeDelegates();
	void RefreshHealthBar();
	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void HandleMaxHealthChanged(const FOnAttributeChangeData& Data);
};
