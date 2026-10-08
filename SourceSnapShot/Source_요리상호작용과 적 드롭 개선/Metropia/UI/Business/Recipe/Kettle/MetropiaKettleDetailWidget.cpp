#include "MetropiaKettleDetailWidget.h"

#include "Components/TextBlock.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessIngredientWrapper.h"
#include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"

void UMetropiaKettleDetailWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 재료가 없는 기본 상태는 지상/지하 어느 쪽도 치우치지 않은 중립값으로 표시합니다.
	SetOriginDetail(0.5f, FText::FromString(TEXT("지하/지상")));
}

void UMetropiaKettleDetailWidget::UpdateOriginDetail(const TArray<FKettleIngredientEntry>& KettleIngredientEntries)
{
	int32 UpgroundCount = 0;
	int32 UndergroundCount = 0;

	for (const FKettleIngredientEntry& KettleIngredientEntry : KettleIngredientEntries)
	{
		if (!IsValid(KettleIngredientEntry.IngredientWrapper))
		{
			continue;
		}

		for (const FName OriginName : KettleIngredientEntry.IngredientWrapper->RowData.Origin)
		{
			if (IsUndergroundOrigin(OriginName))
			{
				++UndergroundCount;
				continue;
			}

			if (IsUpgroundOrigin(OriginName))
			{
				++UpgroundCount;
			}
		}
	}

	const int32 OriginCount = UpgroundCount + UndergroundCount;
	if (OriginCount <= 0)
	{
		SetOriginDetail(0.5f, FText::FromString(TEXT("지하/지상")));
		return;
	}

	const float OriginPercent = static_cast<float>(UpgroundCount) / static_cast<float>(OriginCount);
	if (UpgroundCount > UndergroundCount)
	{
		SetOriginDetail(OriginPercent, FText::FromString(TEXT("지상")));
		return;
	}

	if (UndergroundCount > UpgroundCount)
	{
		SetOriginDetail(OriginPercent, FText::FromString(TEXT("지하")));
		return;
	}

	SetOriginDetail(OriginPercent, FText::FromString(TEXT("지하/지상")));
}

void UMetropiaKettleDetailWidget::SetOriginDetail(const float OriginPercent, const FText& OriginDisplayText) const
{
	if (IsValid(WBP_GuageBar))
	{
		WBP_GuageBar->SetValue(OriginPercent);
	}

	if (IsValid(OriginText))
	{
		OriginText->SetText(OriginDisplayText);
	}
}

bool UMetropiaKettleDetailWidget::IsUpgroundOrigin(const FName OriginName) const
{
	const FString OriginString = OriginName.ToString().ToLower();
	return OriginString.Contains(TEXT("지상")) ||
		OriginString.Contains(TEXT("upground")) ||
		OriginString.Contains(TEXT("aboveground")) ||
		OriginString.Contains(TEXT("surface"));
}

bool UMetropiaKettleDetailWidget::IsUndergroundOrigin(const FName OriginName) const
{
	const FString OriginString = OriginName.ToString().ToLower();
	return OriginString.Contains(TEXT("지하")) ||
		OriginString.Contains(TEXT("underground")) ||
		OriginString.Contains(TEXT("under"));
}
