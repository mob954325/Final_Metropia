#include "MetropiaIngredientEntryWidget.h"

#include "Components/Image.h"
#include "Model/IngredientEntryObject.h"

void UMetropiaIngredientEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	auto* EntryData = Cast<UIngredientEntryObject>(ListItemObject);
	
	if (IsValid(EntryData))
	{
		Image_IngredientIcon->SetBrushFromTexture(EntryData->Image_Ingredient);
	}
}
