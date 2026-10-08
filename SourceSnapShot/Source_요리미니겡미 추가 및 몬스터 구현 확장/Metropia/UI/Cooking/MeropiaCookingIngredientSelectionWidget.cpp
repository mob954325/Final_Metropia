#include "MeropiaCookingIngredientSelectionWidget.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/UI/Cooking/MeropiaCookingIngredientEntryWidget.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

FText UMeropiaCookingIngredientSelectionWidget::ResolveItemName(
	const UInv_InventoryItem* Item) const
{
	if (!IsValid(Item))
	{
		return FText::GetEmpty();
	}

	const FInv_ItemManifest& Manifest = Item->GetItemManifest();
	if (const FInv_TextFragment* NameFragment =
		Manifest.GetFragmentOfTypeWithTag<FInv_TextFragment>(
			FragmentTags::ItemNameFragment))
	{
		return NameFragment->GetText();
	}

	return FText::FromString(Manifest.GetItemType().ToString());
}

void UMeropiaCookingIngredientSelectionWidget::SetupSelection(
	UInv_InventoryComponent* InventoryComponent,
	const FGameplayTag AcceptedIngredientTag,
	const FText& Title)
{
	Inventory = InventoryComponent;
	AcceptedTag = AcceptedIngredientTag;

	if (IsValid(TitleText))
	{
		TitleText->SetText(Title);
	}

	RebuildEntries();
}

void UMeropiaCookingIngredientSelectionWidget::RebuildEntries()
{
	if (!IsValid(IngredientList))
	{
		return;
	}

	IngredientList->ClearChildren();
	int32 AddedEntryCount = 0;

	if (IsValid(Inventory) && AcceptedTag.IsValid() && EntryWidgetClass)
	{
		for (UInv_InventoryItem* Item : Inventory->GetAllItems())
		{
			if (!IsValid(Item))
			{
				continue;
			}

			const FGameplayTag ItemType =
				Item->GetItemManifest().GetItemType();
			if (!ItemType.MatchesTag(AcceptedTag))
			{
				continue;
			}

			const int32 Count =
				Item->IsStackable() ? Item->GetTotalStackCount() : 1;
			if (Count <= 0)
			{
				continue;
			}

			UMeropiaCookingIngredientEntryWidget* Entry =
				CreateWidget<UMeropiaCookingIngredientEntryWidget>(
					GetOwningPlayer(),
					EntryWidgetClass);
			if (!IsValid(Entry))
			{
				continue;
			}

			Entry->SetupEntry(Item, ResolveItemName(Item), Count);
			Entry->OnEntryClicked.AddUniqueDynamic(
				this,
				&ThisClass::HandleEntryClicked);
			IngredientList->AddChildToVerticalBox(Entry);
			++AddedEntryCount;
		}
	}

	if (IsValid(EmptyText))
	{
		EmptyText->SetVisibility(
			AddedEntryCount == 0
				? ESlateVisibility::HitTestInvisible
				: ESlateVisibility::Collapsed);
	}
}

void UMeropiaCookingIngredientSelectionWidget::HandleEntryClicked(
	UInv_InventoryItem* SelectedItem)
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, MetropiaCookingSoundIds::UI_IngredientSelect);

	if (IsValid(SelectedItem))
	{
		OnIngredientSelected.Broadcast(SelectedItem);
	}
}
