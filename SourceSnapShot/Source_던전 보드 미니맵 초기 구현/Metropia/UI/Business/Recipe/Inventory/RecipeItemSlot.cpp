#include "RecipeItemSlot.h"
#include "../../Data/IngredientData.h"
#include "IngredientWrapper.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void URecipeItemSlot::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	// Cast 시도
	if (UIngredientWrapper* wrapper = Cast<UIngredientWrapper>(ListItemObject))
	{
		ItemIcon->SetBrushFromSoftTexture(TSoftObjectPtr<UTexture2D>(wrapper->ItemData.ImageName));
	}
}
