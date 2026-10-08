#include "BusinessFoodWrapper.h"

UBusinessFoodWrapper::UBusinessFoodWrapper()
{
	SetItemCategory(BusinessItemType_Food);
}

FName UBusinessFoodWrapper::GetItemDisplayName() const
{
	return RowData.Name;
}

FText UBusinessFoodWrapper::GetItemDescription() const
{
	return RowData.Description;
}

FString UBusinessFoodWrapper::GetItemImageName() const
{
	return RowData.ImageName;
}

UBusinessItemWrapperBase* UBusinessFoodWrapper::CreateCopy(UObject* Outer) const
{
	UBusinessFoodWrapper* NewWrapper = NewObject<UBusinessFoodWrapper>(Outer);
	if (!IsValid(NewWrapper))
	{
		return nullptr;
	}

	NewWrapper->RowName = RowName;
	NewWrapper->ItemCategory = ItemCategory;
	NewWrapper->ItemIconTextureDirectoryPath = ItemIconTextureDirectoryPath;
	NewWrapper->SetItemCount(GetItemCount());
	NewWrapper->SetOwningListView(GetOwningListView());
	NewWrapper->RowData = RowData;

	return NewWrapper;
}
