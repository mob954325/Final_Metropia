#include "MeropiaCookingIngredientEntryWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Items/Inv_InventoryItem.h"

void UMeropiaCookingIngredientEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (IsValid(IngredientButton))
	{
		IngredientButton->OnClicked.AddUniqueDynamic(
			this,
			&ThisClass::HandleButtonClicked);
	}
}

void UMeropiaCookingIngredientEntryWidget::SetupEntry(
	UInv_InventoryItem* Item,
	const FText& DisplayName,
	const int32 Count)
{
	InventoryItem = Item;

	if (IsValid(NameText))
	{
		NameText->SetText(DisplayName);
	}

	if (IsValid(CountText))
	{
		CountText->SetText(FText::Format(
			NSLOCTEXT(
				"MeropiaCooking",
				"IngredientSelectionCountFormat",
				"×{0}"),
			FText::AsNumber(FMath::Max(0, Count))));
	}
}

void UMeropiaCookingIngredientEntryWidget::HandleButtonClicked()
{
	if (IsValid(InventoryItem))
	{
		OnEntryClicked.Broadcast(InventoryItem);
	}
}
