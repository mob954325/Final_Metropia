#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MeropiaCookingIngredientEntryWidget.generated.h"

class UButton;
class UInv_InventoryItem;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FMeropiaCookingIngredientEntryClicked,
	UInv_InventoryItem*,
	SelectedItem);

UCLASS()
class METROPIA_API UMeropiaCookingIngredientEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetupEntry(
		UInv_InventoryItem* Item,
		const FText& DisplayName,
		int32 Count);

	UPROPERTY(BlueprintAssignable, Category="Cooking|IngredientSelection")
	FMeropiaCookingIngredientEntryClicked OnEntryClicked;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> IngredientButton;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> CountText;

private:
	UFUNCTION()
	void HandleButtonClicked();

	UPROPERTY(Transient)
	TObjectPtr<UInv_InventoryItem> InventoryItem;
};
