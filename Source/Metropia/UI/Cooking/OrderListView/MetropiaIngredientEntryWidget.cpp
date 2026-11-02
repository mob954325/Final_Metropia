/*
* [261028] 아이템 GameplayTag와 공통 DataAsset으로 주문·소지 슬롯 배경색 통일
* @date 2026-10-28
*/

/*
* [261027] 재료 타입별 주문 재료 아이콘 배경 Brush 색상 적용
* @date 2026-10-27
*/

#include "MetropiaIngredientEntryWidget.h"

#include "Components/Image.h"
#include "Model/IngredientEntryObject.h"
#include "Metropia/UI/Cooking/MetropiaItemBackgroundColorDataAsset.h"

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
		const FGameplayTag ItemType = IsValid(EntryData) ? EntryData->ItemType : FGameplayTag();
		const FLinearColor BackgroundColor = IsValid(ItemBackgroundColors)
			? ItemBackgroundColors->GetBackgroundColor(ItemType) : FLinearColor::White;
		Image_IngredientIcon_BG->SetBrushTintColor(FSlateColor(BackgroundColor));
	}
}
