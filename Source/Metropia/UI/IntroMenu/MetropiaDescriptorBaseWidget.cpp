/*
* [261104] 설명 텍스트 설정을 콘텐츠 위젯의 SetDescriptionText로 위임하여 타자 연출 적용, TextBlock 대신 RichTextBlock 헤더 사용
* @date 2026-11-04
* [261016] 설명 이미지를 UImage로 갱신하고 텍스처 원본 크기를 ScaleBox 비율 기준으로 사용
* @date 2026-10-16
* [261002] 설명 문자열의 \n 표기를 실제 개행으로 변환하여 강제 줄바꿈 지원
* @date 2026-10-02
* [260730] bUseImage 폐지. Description 유무로 설명 박스 Collapse, 이미지 로드 실패 시 행은 유지하고 이미지만 비운다
* [260730] 활성화 시 데이터테이블 이미지 일괄 프리로드 추가. 로그를 PrintStringWithClass로 교체
* [260730] 설명 컨테이너를 VerticalBox_Description에서 CanvasPanel_Description으로 교체
* @date 2026-07-30
*/

#include "MetropiaDescriptorBaseWidget.h"

#include "Engine/AssetManager.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "MetropiaDescriptorContent.h"
#include "Components/Image.h"
#include "Components/RichTextBlock.h"
#include "Components/CanvasPanel.h"
#include "Brushes/SlateImageBrush.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Misc/Paths.h"

void UMetropiaDescriptorBaseWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	CancelPendingDescriptionImageLoad();
	ReleaseDescriptionImagePreload();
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

	RequestPreloadDescriptionImages();

	CreateNextDescriptionWidget();
}

void UMetropiaDescriptorBaseWidget::NativeOnDeactivated()
{
	CancelPendingDescriptionImageLoad();
	ReleaseDescriptionImagePreload();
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

	if (IsValid(CutSceneContent->TextBlock_Description))
	{
		FText DescriptionText = DescriptionRow.Description;
		FString DescriptionString = DescriptionText.ToString();
		// 데이터테이블에 입력한 문자 그대로의 \n을 실제 개행으로 변환한다.
		if (DescriptionString.ReplaceInline(TEXT("\\n"), TEXT("\n"), ESearchCase::CaseSensitive) > 0)
		{
			DescriptionText = FText::FromString(DescriptionString);
		}
		CutSceneContent->SetDescriptionText(DescriptionText);
	}

	// 설명이 비어있으면 자리까지 차지하지 않도록 Collapse한다
	if (IsValid(CutSceneContent->CanvasPanel_Description))
	{
		CutSceneContent->CanvasPanel_Description->SetVisibility(
			DescriptionRow.Description.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}

	// 텍스처가 없으면 이전 페이지 이미지가 남지 않게 브러시를 비운다. Visibility는 건드리지 않는다
	if (IsValid(CutSceneContent->Border_Image))
	{
		CutSceneContent->Border_Image->SetBrushFromTexture(LoadedTexture, true);
		CutSceneContent->Border_Image->SetColorAndOpacity(
			IsValid(LoadedTexture) ? FLinearColor::White : FLinearColor::Transparent);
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

		const bool bHasImageName = !DescriptionRow->ImageName.TrimStartAndEnd().IsEmpty();

		// 설명도 이미지도 없는 행은 보여줄 게 없으므로 건너뛴다
		if (DescriptionRow->Description.IsEmpty() && !bHasImageName)
		{
			++CurrentRowIndex;
			continue;
		}

		if (bHasImageName && RequestAsyncCreateDescriptionWidget(*DescriptionRow))
		{
			return;
		}

		// 이미지를 찾지 못해도 행 자체는 재생하고 이미지만 비운 상태로 둔다
		if (CreateLoadedDescriptionWidget(*DescriptionRow, nullptr))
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
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this,
			FString::Printf(TEXT("RequestAsyncCreateDescriptionWidget : ImageName이 잘못되었습니다 : %s"), *DescriptionRow.ImageName));
		return false;
	}

	const FSoftObjectPath TexturePath(TextureObjectPath);
	if (!TexturePath.IsValid())
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this,
			FString::Printf(TEXT("RequestAsyncCreateDescriptionWidget : 텍스처 경로가 잘못되었습니다 : %s"), *TextureObjectPath));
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
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this,
			FString::Printf(TEXT("RequestAsyncCreateDescriptionWidget : RequestAsyncLoad가 잘못된 핸들을 반환했습니다 : %s"), *TextureObjectPath));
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
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this,
			FString::Printf(TEXT("HandleDescriptionImageLoaded : 텍스처를 로드하지 못했습니다. 이미지 없이 재생합니다 : %s"), *TexturePath.ToString()));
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

void UMetropiaDescriptorBaseWidget::RequestPreloadDescriptionImages()
{
	if (!IsValid(DescriptionTable))
	{
		return;
	}

	TArray<FSoftObjectPath> PreloadPaths;
	for (const FName& RowName : DescriptionRowNames)
	{
		const FDescriptionTableRow* DescriptionRow = DescriptionTable->FindRow<FDescriptionTableRow>(RowName, TEXT("IntroCutScenePreload"));
		if (!DescriptionRow)
		{
			continue;
		}

		const FSoftObjectPath TexturePath(BuildImageTextureObjectPath(DescriptionRow->ImageName));
		if (TexturePath.IsValid())
		{
			PreloadPaths.AddUnique(TexturePath);
		}
	}

	if (PreloadPaths.Num() <= 0)
	{
		return;
	}

	// 완료 콜백은 필요 없다. 이 핸들은 로드를 미리 시작하고 재생 중 언로드를 막는 역할만 한다
	DescriptionImagePreloadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(PreloadPaths);
}

void UMetropiaDescriptorBaseWidget::ReleaseDescriptionImagePreload()
{
	if (DescriptionImagePreloadHandle.IsValid())
	{
		DescriptionImagePreloadHandle->ReleaseHandle();
		DescriptionImagePreloadHandle.Reset();
	}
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

