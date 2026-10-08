/*
* [261006] 아이콘 우측 하단에 보유 재고 개수를 표시하는 월드 아이콘 위젯 추가
*/
#include "MetropiaCookingStockIconWidget.h"

#include "Components/TextBlock.h"

void UMetropiaCookingStockIconWidget::SetStockCount(const int32 InCount)
{
	if (StockCountText)
	{
		StockCountText->SetText(FText::AsNumber(InCount));
	}
}

void UMetropiaCookingStockIconWidget::SetStockCountVisible(const bool bInVisible)
{
	if (StockCountText)
	{
		StockCountText->SetVisibility(bInVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
