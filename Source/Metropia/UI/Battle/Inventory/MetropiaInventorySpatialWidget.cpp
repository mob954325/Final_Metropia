/*
* [260727] 업그레이드 가능 아이템 선택/해제 시 업그레이드 위젯 Visibility 토글 처리 추가
*/
/**
* @brief		인벤토리 공간을 정의하는 위젯.
 * @details		플러그인의 UInv_SpatialInventory를 상속받는다
 * @authors		이창진
 * @date		2026-07-27
 */

#include "MetropiaInventorySpatialWidget.h"

#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Battle/BattleMainWidget.h"
#include "Metropia/UI/Battle/Upgrade/MetropiaUpgradeSpatial.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "Widgets/Composite/Inv_CompositeBase.h"
#include "Widgets/Composite/Inv_Leaf_Image.h"
#include "Widgets/Inventory/GridSlots/Inv_EquippedGridSlot.h"
#include "Widgets/Inventory/Spatial/Inv_InventoryGrid.h"
#include "Widgets/ItemDescription/Inv_ItemDescription.h"

void UMetropiaInventorySpatialWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(WBP_MetropiaUpgradeSpatialWidget))
	{
		ItemCatalogDataTable = WBP_MetropiaUpgradeSpatialWidget->GetItemCatalogDataTable();

		// [260727] 평소엔 업그레이드 위젯을 숨기고, 원래 Visibility는 저장해 둔다
		UpgradeWidgetDefaultVisibility = WBP_MetropiaUpgradeSpatialWidget->GetVisibility();
		WBP_MetropiaUpgradeSpatialWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	Grid_Equippables->OnRequestUpgradePreview.AddUniqueDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);
	Grid_Consumables->OnRequestUpgradePreview.AddUniqueDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);
	Grid_Craftables->OnRequestUpgradePreview.AddUniqueDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);
}

void UMetropiaInventorySpatialWidget::NativeDestruct()
{
	Super::NativeDestruct();
	
	Grid_Equippables->OnRequestUpgradePreview.RemoveDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);
	Grid_Consumables->OnRequestUpgradePreview.RemoveDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);
	Grid_Craftables->OnRequestUpgradePreview.RemoveDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);
}

void UMetropiaInventorySpatialWidget::OnItemHovered(UInv_InventoryItem* Item)
{
	if (!IsValid(Item)) return;

	UInv_ItemDescription* DescriptionWidget = GetItemDescription();
	if (!IsValid(DescriptionWidget)) return;

	GetOwningPlayer()->GetWorldTimerManager().ClearTimer(DescriptionTimer);
	GetOwningPlayer()->GetWorldTimerManager().ClearTimer(EquippedDescriptionTimer);

	if (IsValid(EquippedItemDescription))
	{
		EquippedItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	}

	DescriptionWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	Item->GetItemManifest().AssimilateInventoryFragments(DescriptionWidget);
	ApplyCatalogIconToDescription(GetItemIdFromInventoryItem(Item), DescriptionWidget);

	ShowEquippedItemDescription(Item);
	ApplyCatalogIconToEquippedDescription(Item);
}

void UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested(UInv_InventoryItem* Item)
{
	if (!IsValid(WBP_MetropiaUpgradeSpatialWidget))
	{
		return;
	}

	const FName ItemId = GetItemIdFromInventoryItem(Item);
	const bool bUpgradeable = IsValid(Item) && WBP_MetropiaUpgradeSpatialWidget->IsItemUpgradeSource(ItemId);

	// 빈칸 클릭(nullptr) 또는 업그레이드 불가 아이템 → 선택 해제로 간주해 숨긴다
	if (!bUpgradeable)
	{
		WBP_MetropiaUpgradeSpatialWidget->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	WBP_MetropiaUpgradeSpatialWidget->SetVisibility(UpgradeWidgetDefaultVisibility);
	WBP_MetropiaUpgradeSpatialWidget->RefreshByInventoryItem(Item);
}

void UMetropiaInventorySpatialWidget::NotifyInventoryItemClicked(UInv_InventoryItem* ClickedItem)
{
	if (!IsValid(WBP_MetropiaUpgradeSpatialWidget) || !IsValid(ClickedItem))
	{
		return;
	}

	WBP_MetropiaUpgradeSpatialWidget->RefreshByInventoryItem(ClickedItem);
}

void UMetropiaInventorySpatialWidget::NotifyInventoryItemIdClicked(FName ClickedItemId)
{
	if (!IsValid(WBP_MetropiaUpgradeSpatialWidget) || ClickedItemId.IsNone())
	{
		return;
	}

	WBP_MetropiaUpgradeSpatialWidget->RefreshByItemId(ClickedItemId);
}

FName UMetropiaInventorySpatialWidget::GetItemIdFromInventoryItem(const UInv_InventoryItem* InventoryItem) const
{
	if (!IsValid(InventoryItem))
	{
		return NAME_None;
	}

	const FInv_ItemIdentityFragment* IdentityFragment =
		InventoryItem->GetItemManifest().GetFragmentOfType<FInv_ItemIdentityFragment>();

	return IdentityFragment ? IdentityFragment->GetItemId() : NAME_None;
}

const FInv_ItemCatalogRow* UMetropiaInventorySpatialWidget::FindItemCatalogRow(FName ItemId)
{
	if (!IsValid(ItemCatalogDataTable) && IsValid(WBP_MetropiaUpgradeSpatialWidget))
	{
		ItemCatalogDataTable = WBP_MetropiaUpgradeSpatialWidget->GetItemCatalogDataTable();
	}

	if (!IsValid(ItemCatalogDataTable) || ItemId.IsNone())
	{
		return nullptr;
	}

	return ItemCatalogDataTable->FindRow<FInv_ItemCatalogRow>(
		ItemId,
		TEXT("UMetropiaInventorySpatialWidget::FindItemCatalogRow"),
		false
	);
}

UTexture2D* UMetropiaInventorySpatialWidget::LoadCatalogIcon(const FInv_ItemCatalogRow& CatalogRow) const
{
	if (!CatalogRow.IconTexture.IsNull())
	{
		if (UTexture2D* IconTexture = CatalogRow.IconTexture.LoadSynchronous())
		{
			return IconTexture;
		}
	}

	if (UTexture2D* IconTexture = UMetropiaBlueprintFunctionLibrary::LoadCatalogIconFromIconId(CatalogRow.IconId))
	{
		return IconTexture;
	}

	return UMetropiaBlueprintFunctionLibrary::FindCatalogIconFromActorClass(CatalogRow.ItemActorClass);
}

void UMetropiaInventorySpatialWidget::ApplyCatalogIconToDescription(
	FName ItemId,
	UInv_ItemDescription* DescriptionWidget
)
{
	if (ItemId.IsNone() || !IsValid(DescriptionWidget))
	{
		return;
	}

	const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId);
	if (!CatalogRow)
	{
		return;
	}

	UTexture2D* IconTexture = LoadCatalogIcon(*CatalogRow);
	if (!IsValid(IconTexture))
	{
		return;
	}

	DescriptionWidget->ApplyFunction([IconTexture](UInv_CompositeBase* Widget)
	{
		if (!IsValid(Widget) || Widget->GetFragmentTag() != FragmentTags::IconFragment)
		{
			return;
		}

		UInv_Leaf_Image* ImageLeaf = Cast<UInv_Leaf_Image>(Widget);
		if (!IsValid(ImageLeaf))
		{
			return;
		}

		const FVector2D CurrentIconSize = ImageLeaf->GetImageSize();
		const FVector2D IconSize = CurrentIconSize.X <= 1.0f || CurrentIconSize.Y <= 1.0f
			? FVector2D(96.0f, 96.0f)
			: CurrentIconSize;

		ImageLeaf->SetImage(IconTexture);
		ImageLeaf->SetBoxSize(IconSize);
		ImageLeaf->SetImageSize(IconSize);
		ImageLeaf->Expand();
	});
}

void UMetropiaInventorySpatialWidget::ApplyCatalogIconToEquippedDescription(const UInv_InventoryItem* HoveredItem)
{
	if (!IsValid(HoveredItem) || !IsValid(EquippedItemDescription))
	{
		return;
	}

	const FInv_EquipmentFragment* HoveredEquipmentFragment =
		HoveredItem->GetItemManifest().GetFragmentOfType<FInv_EquipmentFragment>();
	if (!HoveredEquipmentFragment)
	{
		return;
	}

	const FGameplayTag HoveredEquipmentType = HoveredEquipmentFragment->GetEquipmentType();
	if (!HoveredEquipmentType.IsValid())
	{
		return;
	}

	for (const UInv_EquippedGridSlot* EquippedGridSlot : EquippedGridSlots)
	{
		if (!IsValid(EquippedGridSlot))
		{
			continue;
		}

		const UInv_InventoryItem* EquippedItem = EquippedGridSlot->GetInventoryItem().Get();
		if (!IsValid(EquippedItem) || EquippedItem == HoveredItem)
		{
			continue;
		}

		const FInv_EquipmentFragment* EquippedEquipmentFragment =
			EquippedItem->GetItemManifest().GetFragmentOfType<FInv_EquipmentFragment>();
		if (EquippedEquipmentFragment &&
			EquippedEquipmentFragment->GetEquipmentType().MatchesTagExact(HoveredEquipmentType))
		{
			ApplyCatalogIconToDescription(GetItemIdFromInventoryItem(EquippedItem), EquippedItemDescription);
			return;
		}
	}
}
