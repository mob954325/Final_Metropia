/*
* [261027] 재료 타입별 주문 재료 아이콘 배경 Brush 색상 적용
* @date 2026-10-27
*/

#include "MetropiaIngredientEntryWidget.h"

#include "Components/Image.h"
#include "Model/IngredientEntryObject.h"

void UMetropiaIngredientEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	auto* EntryData = Cast<UIngredientEntryObject>(ListItemObject);
	
	if (IsValid(Image_IngredientIcon))
	{
		Image_IngredientIcon->SetBrushFromTexture(IsValid(EntryData) ? EntryData->Image_Ingredient.Get() : nullptr);
	}

	if (IsValid(Image_IngredientIcon_BG))
	{
		const EMeropiaCookingIngredientType IngredientType = IsValid(EntryData)
			? EntryData->IngredientType : EMeropiaCookingIngredientType::None;
		const FLinearColor* BackgroundColor = IngredientBackgroundColors.Find(IngredientType);
		Image_IngredientIcon_BG->SetBrushTintColor(FSlateColor(BackgroundColor ? *BackgroundColor : FLinearColor::White));
	}
}
