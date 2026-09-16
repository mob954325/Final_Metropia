#include "MetropiaCookingPlayerHeldWidget.h"

#include "WorldIconWidget.h"

/**
 * 
 * @param InTexture 사용할 텍스쳐
 * @param orderIndex 순서 (0~2)
 */
void UMetropiaCookingPlayerHeldWidget::SetIcon(UTexture2D* InTexture, int32 orderIndex)
{
	if (orderIndex >= MaxCount || orderIndex < 0)
	{
		UE_LOG(LogTemp, Error, TEXT("orderIndex is out of range"));
		return;
	}
	
	if (InTexture == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("InTexture is nullptr"));
		return;
	}
	
	if (orderIndex == 0)
	{
		ItemIcon1->SetIcon(InTexture);
		ItemIcon1->SetVisibility(ESlateVisibility::Visible);
	}
	else if (orderIndex == 1)
	{
		ItemIcon2->SetIcon(InTexture);		
		ItemIcon2->SetVisibility(ESlateVisibility::Visible);
	}
	else if (orderIndex == 2)
	{
		ItemIcon3->SetIcon(InTexture);				
		ItemIcon3->SetVisibility(ESlateVisibility::Visible);
	}
}

void UMetropiaCookingPlayerHeldWidget::ClearIcon(int32 orderIndex)
{
	if (orderIndex == 0)
	{
		ItemIcon1->SetVisibility(ESlateVisibility::Collapsed);
	}
	else if (orderIndex == 1)
	{
		ItemIcon2->SetVisibility(ESlateVisibility::Collapsed);
	}
	else if (orderIndex == 2)
	{
		ItemIcon3->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMetropiaCookingPlayerHeldWidget::ClearAllIcons()
{
	ItemIcon1->SetVisibility(ESlateVisibility::Collapsed);
	ItemIcon2->SetVisibility(ESlateVisibility::Collapsed);
	ItemIcon3->SetVisibility(ESlateVisibility::Collapsed);
}
