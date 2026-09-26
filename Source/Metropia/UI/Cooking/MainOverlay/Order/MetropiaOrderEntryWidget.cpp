/*
* [260923] 주문 엔트리의 음식 이미지, 스트레스 게이지, 재료 목록 설정
* [260923] 주문 목록 재생성 없이 스트레스 게이지만 갱신
* @date 2026-09-23
*/

#include "MetropiaOrderEntryWidget.h"

#include "CommonListView.h"
#include "Components/Image.h"
#include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"
#include "Metropia/UI/Cooking/OrderListView/Model/IngredientEntryObject.h"
#include "Model/OrderEntryObject.h"

void UMetropiaOrderEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	UOrderEntryObject* ModelObject = Cast<UOrderEntryObject>(ListItemObject);

	if (IsValid(Image_FoodIcon))
	{
		Image_FoodIcon->SetBrushFromTexture(IsValid(ModelObject) ? ModelObject->Image_Food.Get() : nullptr);
	}

	UpdateStressValue(IsValid(ModelObject) ? ModelObject->StressValue : 0.0f);

	if (IsValid(CommonListView_Ingredients))
	{
		CommonListView_Ingredients->ClearListItems();

		if (IsValid(ModelObject))
		{
			for (const TObjectPtr<UIngredientEntryObject>& Ingredient : ModelObject->Model_Ingredients)
			{
				if (IsValid(Ingredient.Get()))
				{
					CommonListView_Ingredients->AddItem(Ingredient.Get());
				}
			}
		}
	}
}

void UMetropiaOrderEntryWidget::UpdateStressValue(float StressValue)
{
	if (IsValid(GuageBar_Stress))
	{
		GuageBar_Stress->SetValue(FMath::Clamp(StressValue, 0.0f, 1.0f));
	}
}
