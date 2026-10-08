#include "BusinessItemWrapperBase.h"

#include "Components/ListViewBase.h"
#include "Engine/Texture2D.h"

bool UBusinessItemWrapperBase::IsDepleted() const
{
	return GetItemCount() <= 0;
}

int32 UBusinessItemWrapperBase::GetItemCount() const
{
	return ItemCount;
}

void UBusinessItemWrapperBase::SetItemCount(const int32 InItemCount)
{
	ItemCount = FMath::Max(0, InItemCount);
}

UTexture2D* UBusinessItemWrapperBase::GetItemIconTexture() const
{
	const FString TextureObjectPath = BuildItemIconTextureObjectPath();
	if (TextureObjectPath.IsEmpty())
	{
		return nullptr;
	}

	return LoadObject<UTexture2D>(nullptr, *TextureObjectPath);
}

FString UBusinessItemWrapperBase::BuildItemIconTextureObjectPath() const
{
	FString CleanImageName = GetItemImageName().TrimStartAndEnd();
	if (CleanImageName.IsEmpty())
	{
		return FString();
	}

	CleanImageName.ReplaceInline(TEXT("\\"), TEXT("/"));
	CleanImageName.RemoveFromStart(TEXT("/"));

	FString CleanDirectoryPath = ItemIconTextureDirectoryPath.TrimStartAndEnd();
	if (CleanDirectoryPath.IsEmpty())
	{
		return FString();
	}

	CleanDirectoryPath.ReplaceInline(TEXT("\\"), TEXT("/"));
	CleanDirectoryPath.RemoveFromEnd(TEXT("/"));

	const FString Extension = FPaths::GetExtension(CleanImageName);
	if (!Extension.IsEmpty())
	{
		CleanImageName.LeftChopInline(Extension.Len() + 1);
	}

	const FString AssetName = FPaths::GetBaseFilename(CleanImageName);
	if (AssetName.IsEmpty())
	{
		return FString();
	}

	return FString::Printf(TEXT("%s/%s.%s"), *CleanDirectoryPath, *CleanImageName, *AssetName);
}

void UBusinessItemWrapperBase::SetItemIconTextureDirectoryPath(const FString& InItemIconTextureDirectoryPath)
{
	ItemIconTextureDirectoryPath = InItemIconTextureDirectoryPath;
}

void UBusinessItemWrapperBase::SetItemRowName(const FName InRowName)
{
	RowName = InRowName;
}

FName UBusinessItemWrapperBase::GetItemRowName() const
{
	return RowName;
}

void UBusinessItemWrapperBase::SetItemCategory(const EBusinessItemType InItemCategory)
{
	ItemCategory = InItemCategory;
}

EBusinessItemType UBusinessItemWrapperBase::GetItemCategory() const
{
	return ItemCategory.GetValue();
}

void UBusinessItemWrapperBase::SetOwningListView(UListViewBase* InOwningListView)
{
	OwningListView = InOwningListView;
}

UListViewBase* UBusinessItemWrapperBase::GetOwningListView() const
{
	return OwningListView.Get();
}

FName UBusinessItemWrapperBase::GetItemDisplayName() const
{
	return NAME_None;
}

FText UBusinessItemWrapperBase::GetItemDescription() const
{
	return FText::GetEmpty();
}

FString UBusinessItemWrapperBase::GetItemImageName() const
{
	return FString();
}

UBusinessItemWrapperBase* UBusinessItemWrapperBase::CreateCopy(UObject* Outer) const
{
	UBusinessItemWrapperBase* NewWrapper = NewObject<UBusinessItemWrapperBase>(Outer, GetClass());
	if (!IsValid(NewWrapper))
	{
		return nullptr;
	}

	NewWrapper->RowName = RowName;
	NewWrapper->ItemCategory = ItemCategory;
	NewWrapper->ItemIconTextureDirectoryPath = ItemIconTextureDirectoryPath;
	NewWrapper->SetItemCount(GetItemCount());
	NewWrapper->SetOwningListView(GetOwningListView());

	return NewWrapper;
}
