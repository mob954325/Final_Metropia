#include "MetropiaDescriptorBaseWidget.h"

#include "Engine/AssetManager.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "MetropiaDescriptorContent.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Brushes/SlateImageBrush.h"
#include "Misc/Paths.h"

void UMetropiaDescriptorBaseWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	CancelPendingDescriptionImageLoad();
	CurrentRowIndex = 0;
	DescriptionRowNames.Reset();
	ClearActiveDescriptionWidget();

	if (IsValid(DescriptionTable))
	{
		DescriptionRowNames = DescriptionTable->GetRowNames();
		DescriptionRowNames.Sort([](const FName& Left, const FName& Right)
		{
			return Left.LexicalLess(Right);
		});
	}

	CreateNextDescriptionWidget();
}

void UMetropiaDescriptorBaseWidget::NativeOnDeactivated()
{
	CancelPendingDescriptionImageLoad();
	ClearActiveDescriptionWidget();

	Super::NativeOnDeactivated();
}

void UMetropiaDescriptorBaseWidget::CreateDescriptionWidget(
	UCommonActivatableWidget* CreatedWidget,
	const FDescriptionTableRow& DescriptionRow,
	UTexture2D* LoadedTexture)
{
	CutSceneContent = Cast<UMetropiaDescriptorContent>(CreatedWidget);
	if (!IsValid(CutSceneContent))
	{
		return;
	}

	if (DescriptionRow.bUseImage)
	{
		if (!IsValid(LoadedTexture))
		{
			if (IsValid(CutSceneContent->Border_Image))
			{
				CutSceneContent->Border_Image->SetBrushColor(FLinearColor::Transparent);
			}

			UE_LOG(LogTemp, Warning, TEXT("CreateDescriptionWidget skipped image setup. Texture is not loaded: %s"), *DescriptionRow.ImageName);
			return;
		}

		if (IsValid(CutSceneContent->Border_Image))
		{
			CutSceneContent->Border_Image->SetBrushFromTexture(LoadedTexture);
			CutSceneContent->Border_Image->SetBrushColor(FLinearColor::White);
		}

		if (IsValid(CutSceneContent->VerticalBox_Description))
		{
			CutSceneContent->VerticalBox_Description->SetVisibility(ESlateVisibility::Hidden);
		}
	}
	else
	{
		if (IsValid(CutSceneContent->TextBlock_Description))
		{
			CutSceneContent->TextBlock_Description->SetText(DescriptionRow.Description);
		}

		if (IsValid(CutSceneContent->VerticalBox_Description))
		{
			CutSceneContent->VerticalBox_Description->SetVisibility(ESlateVisibility::Visible);
		}

		if (IsValid(CutSceneContent->Border_Image))
		{
			CutSceneContent->Border_Image->SetBrushColor(FLinearColor::Transparent);
		}
	}
}

void UMetropiaDescriptorBaseWidget::OnEndDescriptionWidget_Implementation()
{
}

UTexture2D* UMetropiaDescriptorBaseWidget::GetImageTextureByName(const FString& ImageName) const
{
	const FString TextureObjectPath = BuildImageTextureObjectPath(ImageName);
	if (TextureObjectPath.IsEmpty())
	{
		return nullptr;
	}

	return Cast<UTexture2D>(FSoftObjectPath(TextureObjectPath).ResolveObject());
}

void UMetropiaDescriptorBaseWidget::CreateNextDescriptionWidget()
{
	ClearActiveDescriptionWidget();

	if (!IsValid(CommonActivatableWidgetStack) || !ContentWidgetClass)
	{
		OnEndDescriptionWidget();
		return;
	}

	while (DescriptionRowNames.IsValidIndex(CurrentRowIndex))
	{
		const FName RowName = DescriptionRowNames[CurrentRowIndex];
		const FDescriptionTableRow* DescriptionRow = IsValid(DescriptionTable)
			? DescriptionTable->FindRow<FDescriptionTableRow>(RowName, TEXT("IntroCutSceneDescription"))
			: nullptr;

		if (!DescriptionRow)
		{
			++CurrentRowIndex;
			continue;
		}

		if (DescriptionRow->bUseImage)
		{
			if (RequestAsyncCreateDescriptionWidget(*DescriptionRow))
			{
				return;
			}
		}
		else if (CreateLoadedDescriptionWidget(*DescriptionRow, nullptr))
		{
			return;
		}

		++CurrentRowIndex;
	}

	OnEndDescriptionWidget();
}

bool UMetropiaDescriptorBaseWidget::CreateLoadedDescriptionWidget(
	const FDescriptionTableRow& DescriptionRow,
	UTexture2D* LoadedTexture)
{
	UCommonActivatableWidget* DescriptionWidget = CommonActivatableWidgetStack->AddWidget<UCommonActivatableWidget>(ContentWidgetClass);
	if (!IsValid(DescriptionWidget))
	{
		return false;
	}

	ActiveDescriptionWidget = DescriptionWidget;
	DescriptionWidgetDeactivatedHandle = DescriptionWidget->OnDeactivated().AddUObject(
		this,
		&UMetropiaDescriptorBaseWidget::HandleDescriptionWidgetDeactivated
	);

	CreateDescriptionWidget(DescriptionWidget, DescriptionRow, LoadedTexture);
	return true;
}

bool UMetropiaDescriptorBaseWidget::RequestAsyncCreateDescriptionWidget(const FDescriptionTableRow& DescriptionRow)
{
	const FString TextureObjectPath = BuildImageTextureObjectPath(DescriptionRow.ImageName);
	if (TextureObjectPath.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("RequestAsyncCreateDescriptionWidget failed. ImageName is invalid: %s"), *DescriptionRow.ImageName);
		return false;
	}

	const FSoftObjectPath TexturePath(TextureObjectPath);
	if (!TexturePath.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("RequestAsyncCreateDescriptionWidget failed. Texture path is invalid: %s"), *TextureObjectPath);
		return false;
	}

	CancelPendingDescriptionImageLoad();

	PendingDescriptionRowIndex = CurrentRowIndex;
	DescriptionImageLoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		TexturePath,
		FStreamableDelegate::CreateUObject(
			this,
			&UMetropiaDescriptorBaseWidget::HandleDescriptionImageLoaded,
			DescriptionRow,
			TexturePath,
			CurrentRowIndex)
	);

	if (!DescriptionImageLoadHandle.IsValid())
	{
		PendingDescriptionRowIndex = INDEX_NONE;
		UE_LOG(LogTemp, Warning, TEXT("RequestAsyncCreateDescriptionWidget failed. RequestAsyncLoad returned an invalid handle: %s"), *TextureObjectPath);
		return false;
	}

	return true;
}

void UMetropiaDescriptorBaseWidget::HandleDescriptionImageLoaded(
	FDescriptionTableRow DescriptionRow,
	FSoftObjectPath TexturePath,
	int32 RequestedRowIndex)
{
	if (PendingDescriptionRowIndex != RequestedRowIndex || CurrentRowIndex != RequestedRowIndex)
	{
		return;
	}

	DescriptionImageLoadHandle.Reset();
	PendingDescriptionRowIndex = INDEX_NONE;

	UTexture2D* LoadedTexture = Cast<UTexture2D>(TexturePath.ResolveObject());
	if (!IsValid(LoadedTexture))
	{
		UE_LOG(LogTemp, Warning, TEXT("HandleDescriptionImageLoaded failed. Texture was not loaded: %s"), *TexturePath.ToString());
		++CurrentRowIndex;
		CreateNextDescriptionWidget();
		return;
	}

	if (!CreateLoadedDescriptionWidget(DescriptionRow, LoadedTexture))
	{
		++CurrentRowIndex;
		CreateNextDescriptionWidget();
	}
}

void UMetropiaDescriptorBaseWidget::HandleDescriptionWidgetDeactivated()
{
	ClearActiveDescriptionWidget();
	++CurrentRowIndex;

	CreateNextDescriptionWidget();
}

void UMetropiaDescriptorBaseWidget::ClearActiveDescriptionWidget()
{
	if (UCommonActivatableWidget* DescriptionWidget = ActiveDescriptionWidget.Get())
	{
		if (DescriptionWidgetDeactivatedHandle.IsValid())
		{
			DescriptionWidget->OnDeactivated().Remove(DescriptionWidgetDeactivatedHandle);
		}
	}

	ActiveDescriptionWidget.Reset();
	DescriptionWidgetDeactivatedHandle.Reset();
}

void UMetropiaDescriptorBaseWidget::CancelPendingDescriptionImageLoad()
{
	if (DescriptionImageLoadHandle.IsValid())
	{
		DescriptionImageLoadHandle->CancelHandle();
		DescriptionImageLoadHandle.Reset();
	}

	PendingDescriptionRowIndex = INDEX_NONE;
}

FString UMetropiaDescriptorBaseWidget::BuildImageTextureObjectPath(const FString& ImageName) const
{
	FString CleanImageName = ImageName.TrimStartAndEnd();
	if (CleanImageName.IsEmpty())
	{
		return FString();
	}

	CleanImageName.ReplaceInline(TEXT("\\"), TEXT("/"));
	CleanImageName.RemoveFromStart(TEXT("/"));

	FString CleanImagePath = ImagePath.TrimStartAndEnd();
	if (CleanImagePath.IsEmpty())
	{
		return FString();
	}

	CleanImagePath.ReplaceInline(TEXT("\\"), TEXT("/"));
	CleanImagePath.RemoveFromEnd(TEXT("/"));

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

	return FString::Printf(TEXT("%s/%s.%s"), *CleanImagePath, *CleanImageName, *AssetName);
}

