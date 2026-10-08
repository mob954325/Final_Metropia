#include "BusinessIngredientWrapper.h"

#include "Metropia/UI/Business/Recipe/Kettle/MetropiaKettleWidget.h"
#include "Metropia/UI/Business/Data/BusinessItemType.h"

UBusinessIngredientWrapper::UBusinessIngredientWrapper()
{
	SetItemCategory(BusinessItemType_Ingredient);
}

FName UBusinessIngredientWrapper::GetItemDisplayName() const
{
	return RowData.Name;
}

FText UBusinessIngredientWrapper::GetItemDescription() const
{
	return RowData.Description;
}

FString UBusinessIngredientWrapper::GetItemImageName() const
{
	return RowData.ImageName;
}

void UBusinessIngredientWrapper::SetTargetKettle(UMetropiaKettleWidget* InTargetKettle)
{
	TargetKettle = InTargetKettle;
}

UMetropiaKettleWidget* UBusinessIngredientWrapper::GetTargetKettle() const
{
	return TargetKettle.Get();
}
