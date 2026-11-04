/*
* [260727] 업그레이드 가능 아이템 선택/해제 시 업그레이드 위젯 Visibility 토글 처리 추가
* [260927] 장비비교기능 제거
* [261001] 인벤토리 닫힘/열림 시 남아 있는 아이템 설명창을 숨기는 방어 처리 추가
* [261026] 아이템을 얻을 때마다 item_id 내림차순으로 정렬(KAN-1054)
*/

/**
* @brief		인벤토리 공간을 정의하는 위젯.
 * @details		플러그인의 UInv_SpatialInventory를 상속받는다
 * @authors		이창진
 * @date		2026-07-27
 * @date		2026-10-01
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
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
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

	// [261026] 같은 아이템끼리 모이도록 얻을 때마다 item_id 내림차순으로 다시 놓는다(KAN-1054)
	Grid_Equippables->SetSortByItemId(true);
	Grid_Consumables->SetSortByItemId(true);
	Grid_Craftables->SetSortByItemId(true);

	// [261001] 인벤토리는 Collapsed/Visible로 여닫아 NativeDestruct가 불리지 않는다. Visibility 변경마다 설명창을 정리한다
	OnNativeVisibilityChanged.AddUObject(this, &UMetropiaInventorySpatialWidget::HandleInventoryVisibilityChanged);
}

void UMetropiaInventorySpatialWidget::NativeDestruct()
{
	UInv_SlottedItem::ClearHoveredSlot(GetOwningPlayer());
	Super::NativeDestruct();
	
	Grid_Equippables->OnRequestUpgradePreview.RemoveDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);
	Grid_Consumables->OnRequestUpgradePreview.RemoveDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);
	Grid_Craftables->OnRequestUpgradePreview.RemoveDynamic(this, &UMetropiaInventorySpatialWidget::HandleUpgradePreviewRequested);

	OnNativeVisibilityChanged.RemoveAll(this);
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
	ApplyCatalogDescription(Item, DescriptionWidget);
	DescriptionWidget->ForceLayoutPrepass();
	SetItemDescriptionSizeAndPosition(DescriptionWidget, CanvasPanel);

	// 장비비교기능 비활성화 (260927)
	// ShowEquippedItemDescription(Item);
	// ApplyCatalogIconToEquippedDescription(Item);
}

/*
* @Briefs	인벤토리 Visibility가 바뀔 때 아이템 설명창을 숨긴다
* @Details	호버 중 인벤토리를 닫으면 슬롯의 NativeOnMouseLeave가 오지 않아 OnItemUnHovered가 호출되지 않는다.
*			설명창이 HitTestInvisible로 남은 채 NativeTick이 마우스를 따라가므로, 여닫는 시점에 강제로 정리한다. ( 261001 )
*/
void UMetropiaInventorySpatialWidget::HandleInventoryVisibilityChanged(ESlateVisibility InVisibility)
{
	HideItemDescriptions();
}

void UMetropiaInventorySpatialWidget::HideItemDescriptions()
{
	UInv_SlottedItem::ClearHoveredSlot(GetOwningPlayer());
	// GetItemDescription()은 없으면 새로 만들기 때문에, 이미 만들어진 위젯만 멤버로 직접 접근한다
	if (IsValid(ItemDescription))
	{
		ItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (IsValid(EquippedItemDescription))
	{
		EquippedItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (const APlayerController* PlayerController = GetOwningPlayer())
	{
		FTimerManager& TimerManager = PlayerController->GetWorldTimerManager();
		TimerManager.ClearTimer(DescriptionTimer);
		TimerManager.ClearTimer(EquippedDescriptionTimer);
	}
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

const FInv_ItemCatalogRow* UMetropiaInventorySpatialWidget::FindItemCatalogRowForItem(const UInv_InventoryItem* InventoryItem)
{
	if (!IsValid(InventoryItem))
	{
		return nullptr;
	}

	if (const FInv_ItemCatalogRow* Row = FindItemCatalogRow(GetItemIdFromInventoryItem(InventoryItem)))
	{
		return Row;
	}

	// 주사기처럼 ItemIdentityFragment가 없는 아이템도 있다. 카탈로그의 ItemActorClass로 찾는다. ( 260930 )
	const UClass* PickupClass = InventoryItem->GetItemManifest().GetPickupActorClass();
	if (!IsValid(PickupClass) || !IsValid(ItemCatalogDataTable))
	{
		return nullptr;
	}

	const FInv_ItemCatalogRow* Found = nullptr;
	ItemCatalogDataTable->ForeachRow<FInv_ItemCatalogRow>(TEXT("FindItemCatalogRowForItem"),
		[&Found, PickupClass](const FName&, const FInv_ItemCatalogRow& Row)
		{
			if (!Found && Row.ItemActorClass.Get() == PickupClass)
			{
				Found = &Row;
			}
		});
	return Found;
}

void UMetropiaInventorySpatialWidget::ApplyCatalogDescription(const UInv_InventoryItem* InventoryItem, UInv_ItemDescription* DescriptionWidget)
{
	if (!IsValid(DescriptionWidget))
	{
		return;
	}

	// 아이템 BP에 설명(FlavorText 태그 TextFragment)을 넣었으면 그게 먼저 채워져 있다. 그대로 둔다.
	if (DescriptionWidget->IsFlavorTextShown())
	{
		return;
	}

	// BP에 설명이 없으면 기획 카탈로그(DT_ItemCatalog)의 Description을 보여 준다. ( 260930 )
	const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRowForItem(InventoryItem);
	DescriptionWidget->SetFlavorText(CatalogRow ? CatalogRow->Description : FText::GetEmpty());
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
