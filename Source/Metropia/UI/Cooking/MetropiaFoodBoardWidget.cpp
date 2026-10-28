/*
* [261027] 가격 포맷 인수로 UnitText를 전달하도록 수정
* @date 2026-10-27
*/
/*
* [261022] 음식 게시판 RowName 입력 및 카탈로그 기반 이미지·텍스트 갱신
* @date 2026-10-22
*/
#include "MetropiaFoodBoardWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"

UMetropiaFoodBoardWidget::UMetropiaFoodBoardWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	FoodRowNames.SetNum(FoodModuleCount);
}

void UMetropiaFoodBoardWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	RefreshFoodBoard();
}

bool UMetropiaFoodBoardWidget::SetFoodRows(UDataTable* InItemCatalogDataTable, const TArray<FName>& InRowNames)
{
	if (InRowNames.Num() != FoodModuleCount)
	{
		UE_LOG(LogTemp, Warning, TEXT("FoodBoard requires exactly %d RowNames. Received=%d"),
			FoodModuleCount, InRowNames.Num());
		return false;
	}

	if (!IsValid(InItemCatalogDataTable)
		|| InItemCatalogDataTable->GetRowStruct() != FInv_ItemCatalogRow::StaticStruct())
	{
		UE_LOG(LogTemp, Warning, TEXT("FoodBoard requires an FInv_ItemCatalogRow DataTable."));
		return false;
	}

	ItemCatalogDataTable = InItemCatalogDataTable;
	FoodRowNames = InRowNames;
	RefreshFoodBoard();
	return true;
}

void UMetropiaFoodBoardWidget::RefreshFoodBoard()
{
	UImage* IconImages[] = { IconImage_01, IconImage_02, IconImage_03, IconImage_04, IconImage_05, IconImage_06 };
	UTextBlock* DisplayNameTexts[] = { DisplayNameText_01, DisplayNameText_02, DisplayNameText_03, DisplayNameText_04, DisplayNameText_05, DisplayNameText_06 };
	UTextBlock* DescriptionTexts[] = { DescriptionText_01, DescriptionText_02, DescriptionText_03, DescriptionText_04, DescriptionText_05, DescriptionText_06 };
	UTextBlock* PriceTexts[] = { PriceText_01, PriceText_02, PriceText_03, PriceText_04, PriceText_05, PriceText_06 };

	const bool bHasCatalog = IsValid(ItemCatalogDataTable)
		&& ItemCatalogDataTable->GetRowStruct() == FInv_ItemCatalogRow::StaticStruct();

	for (int32 Index = 0; Index < FoodModuleCount; ++Index)
	{
		const FName RowName = FoodRowNames.IsValidIndex(Index) ? FoodRowNames[Index] : NAME_None;
		const FInv_ItemCatalogRow* Row = bHasCatalog && !RowName.IsNone()
			? ItemCatalogDataTable->FindRow<FInv_ItemCatalogRow>(RowName, TEXT("FoodBoard"), false)
			: nullptr;

		if (bHasCatalog && !RowName.IsNone() && !Row)
		{
			UE_LOG(LogTemp, Warning, TEXT("FoodBoard catalog row was not found. Module=%d RowName=%s"),
				Index + 1, *RowName.ToString());
		}

		if (DisplayNameTexts[Index])
		{
			DisplayNameTexts[Index]->SetText(Row ? Row->DisplayName : FText::GetEmpty());
		}
		if (DescriptionTexts[Index])
		{
			DescriptionTexts[Index]->SetText(Row ? Row->Description : FText::GetEmpty());
		}
		if (PriceTexts[Index])
		{
			PriceTexts[Index]->SetText(Row
				? FText::Format(NSLOCTEXT("MetropiaFoodBoard", "Price", "{0}{1}"), FText::AsNumber(Row->Price), UnitText)
				: FText::GetEmpty());
		}
		if (IconImages[Index])
		{
			UTexture2D* Texture = Row ? Row->IconTexture.LoadSynchronous() : nullptr;
			FSlateBrush Brush = IconImages[Index]->GetBrush();
			Brush.SetResourceObject(Texture);
			// 회색 임시 브러시의 색을 해제하고 디자이너에서 지정한 이미지 크기는 유지한다.
			Brush.TintColor = FSlateColor(FLinearColor::White);
			IconImages[Index]->SetBrush(Brush);
			IconImages[Index]->SetRenderOpacity(Texture ? 1.0f : 0.0f);
		}
	}
}

