#include "WorldIconWidget.h"

#include "Components/Image.h"

void UWorldIconWidget::SetIcon(UTexture2D* InTexture)
{
	if (IconImage)
	{
		IconImage->SetBrushFromTexture(InTexture, false);
	}
}
