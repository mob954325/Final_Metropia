#include "MetropiaFoodDetailWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Styling/SlateBrush.h"

void UMetropiaFoodDetailWidget::SetIngredientData(const FBusinessIngredientData& IngredientData, UTexture2D* ItemIconTexture)
{
	const FText ItemName = FText::FromName(IngredientData.Name);
	SetNameText(ItemName);
	SetDescriptionText(IngredientData.Description);
	SetImage(ItemIconTexture);
	SetIconImageVisibility(true);
}

void UMetropiaFoodDetailWidget::SetFoodData(const FBusinessFoodData& FoodData, UTexture2D* ItemIconTexture)
{
	const FText ItemName = FText::FromName(FoodData.Name);
	SetNameText(ItemName);
	SetDescriptionText(FoodData.Description);
	SetImage(ItemIconTexture);
	SetIconImageVisibility(true);
}

void UMetropiaFoodDetailWidget::ClearData()
{
	SetNameText(FText::GetEmpty());
	SetDescriptionText(FText::GetEmpty());
	SetImage(nullptr);
	SetIconImageVisibility(false);
}

void UMetropiaFoodDetailWidget::SetNameText(const FText& ItemName)
{
	if (IsValid(ResultNameText))
	{
		ResultNameText->SetText(ItemName);
	}
}

void UMetropiaFoodDetailWidget::SetDescriptionText(const FText& Description)
{
	if (IsValid(ResultDescriptionText))
	{
		ResultDescriptionText->SetText(Description);
	}
}

void UMetropiaFoodDetailWidget::SetImage(UTexture2D* ItemImage)
{
	if (!IsValid(ResultIconImage))
	{
		return;
	}

	if (IsValid(ItemImage))
	{
		ResultIconImage->SetBrushFromTexture(ItemImage);
	}
	else
	{
		ResultIconImage->SetBrush(FSlateBrush());
	}
}

void UMetropiaFoodDetailWidget::SetIconImageVisibility(const bool bVisible)
{
	if (IsValid(ResultIconImage))
	{
		ResultIconImage->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}
