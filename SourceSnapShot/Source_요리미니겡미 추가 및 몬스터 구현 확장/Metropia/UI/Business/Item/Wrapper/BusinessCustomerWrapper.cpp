#include "BusinessCustomerWrapper.h"

UBusinessCustomerWrapper::UBusinessCustomerWrapper()
{
	SetItemCategory(BusinessItemType_Food);
}

FName UBusinessCustomerWrapper::GetItemDisplayName() const
{
	return RowData.Name;
}

FText UBusinessCustomerWrapper::GetItemDescription() const
{
	return RowData.Description;
}

FString UBusinessCustomerWrapper::GetItemImageName() const
{
	return RowData.ImageName;
}

UBusinessItemWrapperBase* UBusinessCustomerWrapper::CreateCopy(UObject* Outer) const
{
	UBusinessCustomerWrapper* NewWrapper = NewObject<UBusinessCustomerWrapper>(Outer);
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
