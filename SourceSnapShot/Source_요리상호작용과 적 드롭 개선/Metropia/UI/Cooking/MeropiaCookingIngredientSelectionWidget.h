#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "MeropiaCookingIngredientSelectionWidget.generated.h"

class UInv_InventoryComponent;
class UInv_InventoryItem;
class UMeropiaCookingIngredientEntryWidget;
class UTextBlock;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeropiaCookingIngredientSelected ,UInv_InventoryItem*, SelectedItem);

UCLASS()
class METROPIA_API UMeropiaCookingIngredientSelectionWidget : public UUserWidget 
{
	GENERATED_BODY()

public:
	void SetupSelection(
		UInv_InventoryComponent* InventoryComponent,
		FGameplayTag AcceptedIngredientTag,
		const FText& Title);

	void RebuildEntries();

	UPROPERTY(BlueprintAssignable, Category="Cooking|IngredientSelection")
	FMeropiaCookingIngredientSelected OnIngredientSelected;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Cooking|IngredientSelection")
	TSubclassOf<UMeropiaCookingIngredientEntryWidget> EntryWidgetClass;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UVerticalBox> IngredientList;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> EmptyText;

private:
	UFUNCTION()
	void HandleEntryClicked(UInv_InventoryItem* SelectedItem);

	FText ResolveItemName(const UInv_InventoryItem* Item) const;

	UPROPERTY(Transient)
	TObjectPtr<UInv_InventoryComponent> Inventory;

	FGameplayTag AcceptedTag;
};
