#include "MetropiaRecipeResultWidget.h"

#include "MetropiaFoodDetailWidget.h"
#include "MetropiaInfluenceGuageWidget.h"
#include "MetropiaParameterGuageContainer.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessIngredientWrapper.h"
#include "Metropia/UI/Business/Recipe/Kettle/MetropiaKettleWidget.h"

void UMetropiaRecipeResultWidget::NativeDestruct()
{
	// 바인드 해제
	if (KettleWidget)
	{
		KettleWidget->OnKettleUpdated.RemoveDynamic(this, &UMetropiaRecipeResultWidget::HandleKettleUpdated);
		KettleWidget->OnCurrentFoodUpdated.RemoveDynamic(this, &UMetropiaRecipeResultWidget::UpdateFoodResult);
	}
	else
	{
		UKismetSystemLibrary::PrintString(GetWorld(), TEXT("UMetropiaRecipeResultWidget::KettleWidget Not Bound !!"));
	}
	
	Super::NativeDestruct();
}

// 파라미터 계산때리는 함수
void UMetropiaRecipeResultWidget::UpdateParameters(const TArray<FKettleIngredientEntry>& KettleIngredientEntries)
{
	ApplyParameters(KettleIngredientEntries, 1.0f, 1.0f);
}

void UMetropiaRecipeResultWidget::UpdateStrangeParameters(const TArray<FKettleIngredientEntry>& KettleIngredientEntries)
{
	ApplyParameters(KettleIngredientEntries, 0.5f, 0.5f);
}

void UMetropiaRecipeResultWidget::HandleKettleUpdated(const TArray<FKettleIngredientEntry>& KettleIngredientEntries)
{
	if (IsValid(KettleWidget) && KettleWidget->IsCurrentFoodFailFood())
	{
		UpdateStrangeParameters(KettleIngredientEntries);
		return;
	}

	UpdateParameters(KettleIngredientEntries);
}

void UMetropiaRecipeResultWidget::ApplyParameters(const TArray<FKettleIngredientEntry>& KettleIngredientEntries, const float TasteScale, const float NutrientScale)
{
	int32 ValidIngredientCount = 0;
	for (const FKettleIngredientEntry& IngredientEntry : KettleIngredientEntries)
	{
		if (IsValid(IngredientEntry.IngredientWrapper))
		{
			++ValidIngredientCount;
		}
	}

	float nutrientValue = 0.0f;
	float tasteValue = 0.0f;
	float influenceSum = 0.0f;

	const float UsageRatio = ValidIngredientCount > 0 ? 1.0f / static_cast<float>(ValidIngredientCount) : 0.0f;
	for (const FKettleIngredientEntry& IngredientEntry : KettleIngredientEntries)
	{
		if (!IsValid(IngredientEntry.IngredientWrapper))
		{
			continue;
		}

		// 맛/영양가 = 각 재료 파라미터 값 * 사용 비율의 합
		nutrientValue += IngredientEntry.IngredientWrapper->RowData.Nutrient * UsageRatio;
		tasteValue += IngredientEntry.IngredientWrapper->RowData.Taste * UsageRatio;
		influenceSum += IngredientEntry.IngredientWrapper->RowData.Influence;
	}
	
	// 임시 로그
	// UKismetSystemLibrary::PrintString(GetWorld(), 
	// 	FString::Printf(TEXT("파라미터 업데이트! %f, %f, %f"), nutrientSum, tasteSum, influenceSum));
	
	// 파라미터 업데이트
	if (IsValid(WBP_ParameterContainer))
	{
		WBP_ParameterContainer->SetInfluenceLevel((influenceSum / MaxInfluence) * WBP_ParameterContainer->GetMaxInfluenceLevel());
	
		if (!WBP_ParameterContainer->SetParameterPercent(TEXT("맛"), (MaxTaste > 0.0f ? tasteValue / MaxTaste : 0.0f) * TasteScale))
			UKismetSystemLibrary::PrintString(GetWorld(), TEXT("파라미터 변경실패!!"));
	
		if (!WBP_ParameterContainer->SetParameterPercent(TEXT("영양가"), (MaxNutrient > 0.0f ? nutrientValue / MaxNutrient : 0.0f) * NutrientScale))
			UKismetSystemLibrary::PrintString(GetWorld(), TEXT("파라미터 변경실패!!"));
	}

	UpdateFoodResult();
}

void UMetropiaRecipeResultWidget::SetKettleWidget(UMetropiaKettleWidget* InKettleWidget)
{
	if (InKettleWidget)
		KettleWidget = InKettleWidget;
	
	// 바인딩
	if (KettleWidget)
	{
		KettleWidget->OnKettleUpdated.AddUniqueDynamic(this, &UMetropiaRecipeResultWidget::HandleKettleUpdated);
		KettleWidget->OnCurrentFoodUpdated.AddUniqueDynamic(this, &UMetropiaRecipeResultWidget::UpdateFoodResult);
		HandleKettleUpdated(KettleWidget->GetDroppedIngredients());
		UpdateFoodResult();
	}
	else
	{
		UKismetSystemLibrary::PrintString(GetWorld(), TEXT("UMetropiaRecipeResultWidget::KettleWidget Not Bound !!"));
	}
}

void UMetropiaRecipeResultWidget::UpdateFoodResult()
{
	if (!IsValid(WBP_FoodDetailContainer))
	{
		return;
	}

	if (!IsValid(KettleWidget) || !KettleWidget->HasCurrentFood())
	{
		WBP_FoodDetailContainer->ClearData();
		return;
	}

	WBP_FoodDetailContainer->SetFoodData(KettleWidget->GetCurrentFoodData(), KettleWidget->GetCurrentFoodIconTexture());
	WBP_FoodDetailContainer->SetIconImageVisibility(!KettleWidget->GetCurrentFoodRowName().IsNone());
}
