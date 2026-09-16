#include "Metropia/UI/Business/Service/FoodContainer/BusinessFoodDragVisualWidget.h"
#include "Components/Image.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessFoodWrapper.h"


void UBusinessFoodDragVisualWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	if (UBusinessFoodWrapper* FoodItem = Cast<UBusinessFoodWrapper>(ListItemObject))
	{
		// 아이콘 이미지 바꾸기
		if (UTexture2D* IconImage = FoodItem->GetItemIconTexture())
		{
			if (IsValid(FoodIconImage))
			{
				FoodIconImage->SetBrushFromTexture(IconImage);
			}
		}
	}
}
