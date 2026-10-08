#include "BusinessItemDetailWidget.h"

#include "Metropia/UI/Business/Item/Wrapper/BusinessIngredientWrapper.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessItemWrapperBase.h"
#include "Metropia/UI/Business/Recipe/Result/MetropiaFoodDetailWidget.h"

void UBusinessItemDetailWidget::SetItemWrapper(UBusinessItemWrapperBase* ItemWrapper)
{
	if (!IsValid(ItemDetailContainer) || !IsValid(ItemWrapper))
	{
		return;
	}

	ItemDetailContainer->SetNameText(FText::FromName(ItemWrapper->GetItemDisplayName()));
	ItemDetailContainer->SetDescriptionText(ItemWrapper->GetItemDescription());
	ItemDetailContainer->SetImage(ItemWrapper->GetItemIconTexture());
}
