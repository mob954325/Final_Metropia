#include "Metropia/UI/Business/Service/FoodContainer/BusinessFoodEntryWidget.h"

#include "BusinessFoodListViewBase.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/Image.h"
#include "Components/ListViewBase.h"
#include "Components/TextBlock.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessFoodWrapper.h"

void UBusinessFoodEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	if (UBusinessFoodWrapper* FoodItem = Cast<UBusinessFoodWrapper>(ListItemObject))
	{
		FoodItemObject = FoodItem;
		UpdateEntry();
	}
}

void UBusinessFoodEntryWidget::UpdateEntry()
{
	if (!IsValid(FoodItemObject))
	{
		return;
	}

	// 아이콘 이미지 바꾸기
	if (UTexture2D* IconImage = FoodItemObject->GetItemIconTexture())
	{
		if (IsValid(FoodIconImage))
		{
			FoodIconImage->SetBrushFromTexture(IconImage);
		}
	}

	// 아이템갯수 표시하기
	const int32 ItemCount = FoodItemObject->GetItemCount();
	if (IsValid(AmountText))
	{
		AmountText->SetText(FText::AsNumber(ItemCount));
	}
	
	// Count가 0 이하이면 잠시 숨김
	// 기존 Visibility를 런타임에서 저장하기위해 bool 플래그를 사용함
	if (ItemCount <= 0)
	{
		if (!bCollapsedByItemCount)
		{
			CachedVisibility = GetVisibility();
			bCollapsedByItemCount = true;
		}

		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	
	// Count가 다시 살아났으면 이전 Visibility로 복구
	if (bCollapsedByItemCount)
	{
		SetVisibility(CachedVisibility);
		bCollapsedByItemCount = false;
	}
}

bool UBusinessFoodEntryWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
	UDragDropOperation* InOperation)
{
	// ListView 소유클래스에 접근
	if (UBusinessFoodListViewBase* OwnerFoodListViewBase = GetOwnerFoodListViewBase())
	{
		if (OwnerFoodListViewBase->HandleDropOperation(InOperation))
		{
			return true;
		}
	}

	return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
}

UBusinessFoodListViewBase* UBusinessFoodEntryWidget::GetOwnerFoodListViewBase() const
{
	// Slate
	if (UBusinessFoodListViewBase* OwnerFoodListViewBase = GetTypedOuter<UBusinessFoodListViewBase>())
	{
		return OwnerFoodListViewBase;
	}

	return nullptr;
}
