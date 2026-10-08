/**
*	@brief		상위 아이템 목록에 뜰 슬롯 위젯
 *	@details	UMetropiaUpgradeSpatial 클래스에 정의된 CommonListView_UpwardItemsListView에서
 *				리스트 엔트리의 엔트리 위젯 클래스에 들어갈 클래스 입니다. 
 */

#include "UpgradeUpperTierItemSlotWidget.h"

#include "MetropiaUpgradeSpatial.h"
#include "UpgradeUpperTierItemObjectData.h"
#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"

void UUpgradeUpperTierItemSlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	bHovered = false;
	bSelected = false;	
	RefreshSelectedImage();
}

void UUpgradeUpperTierItemSlotWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	CachedItemData = Cast<UUpgradeUpperTierItemObjectData>(ListItemObject);
	if (!IsValid(CachedItemData))
	{
		return;
	}

	if (IsValid(Image_ItemIcon) && IsValid(CachedItemData->ItemIcon))
	{
		Image_ItemIcon->SetBrushFromTexture(CachedItemData->ItemIcon);
	}

	RefreshSelectedImage();
}

void UUpgradeUpperTierItemSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	bHovered = true;
	if (IsValid(CachedItemData) && CachedItemData->OwnerUpgradeSpatial.IsValid())
	{
		CachedItemData->OwnerUpgradeSpatial->ShowHoveredItemDescription(CachedItemData->ResultItemId);
	}

	RefreshSelectedImage();
}

void UUpgradeUpperTierItemSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	bHovered = false;
	if (IsValid(CachedItemData) && CachedItemData->OwnerUpgradeSpatial.IsValid())
	{
		CachedItemData->OwnerUpgradeSpatial->HideHoveredItemDescription(CachedItemData->ResultItemId);
	}

	RefreshSelectedImage();
}

void UUpgradeUpperTierItemSlotWidget::NativeOnItemSelectionChanged(bool bIsSelected)
{
	IUserObjectListEntry::NativeOnItemSelectionChanged(bIsSelected);

	bSelected = bIsSelected;
	RefreshSelectedImage();
}

void UUpgradeUpperTierItemSlotWidget::PlayCannotCraftAnimation()
{
	if (IsValid(Animation_SlotVibration))
	{
		PlayAnimation(Animation_SlotVibration);
	}
}

void UUpgradeUpperTierItemSlotWidget::RefreshSelectedImage() const
{
	if (!IsValid(Image_SelectedImage))
	{
		return;
	}

	Image_SelectedImage->SetVisibility(
		bHovered || bSelected
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed
	);
}
