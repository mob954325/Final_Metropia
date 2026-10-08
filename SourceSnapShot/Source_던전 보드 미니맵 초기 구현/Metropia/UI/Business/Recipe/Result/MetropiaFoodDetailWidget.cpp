#include "MetropiaFoodDetailWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"

void UMetropiaFoodDetailWidget::SetNameText(FText& ItemName)
{
	ResultNameText->SetText(ItemName);
}

void UMetropiaFoodDetailWidget::SetDescriptionText(FText& Description)
{
	ResultDescriptionText->SetText(Description);
}

void UMetropiaFoodDetailWidget::SetImage(UTexture2D* ItemImage)
{
	ResultIconImage->SetBrushFromTexture(ItemImage);
}
