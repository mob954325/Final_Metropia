#include "MetropiaTutorialImagePopupWidget.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Engine/Texture2D.h"
#include "Input/Reply.h"

void UMetropiaTutorialImagePopupWidget::SetTutorialTexture(UTexture2D* Texture)
{
	if (!Image_Tutorial || !Texture)
	{
		return;
	}

	Image_Tutorial->SetBrushFromTexture(Texture, true);
}

void UMetropiaTutorialImagePopupWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Button_Close)
	{
		Button_Close->OnClicked.AddDynamic(this, &UMetropiaTutorialImagePopupWidget::HandleCloseButtonClicked);
	}
}

void UMetropiaTutorialImagePopupWidget::HandleCloseButtonClicked()
{
	OnTutorialWidgetClicked.Broadcast();
}

FReply UMetropiaTutorialImagePopupWidget::NativeOnMouseButtonDown(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent
)
{
	OnTutorialWidgetClicked.Broadcast();

	return FReply::Handled();
}
