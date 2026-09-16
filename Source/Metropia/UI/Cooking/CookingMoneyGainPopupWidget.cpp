#include "CookingMoneyGainPopupWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/TextBlock.h"

void UCookingMoneyGainPopupWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(RiseAndFade))
	{
		FWidgetAnimationDynamicEvent FinishedEvent;
		FinishedEvent.BindDynamic(this, &ThisClass::HandleRiseAndFadeFinished);
		BindToAnimationFinished(RiseAndFade, FinishedEvent);
	}
}

void UCookingMoneyGainPopupWidget::ShowGain(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}
	
	if (!IsValid(RiseAndFade))
	{
		return;
	}
	
	SetVisibility(ESlateVisibility::HitTestInvisible); // 위젯 키기

	if (IsValid(DeltaText))
	{
		DeltaText->SetText(FText::Format(
			NSLOCTEXT("CookingMoney", "GainFormat", "+{0}"),
			FText::AsNumber(Amount)));
	}

	PlayAnimation(RiseAndFade);
}

void UCookingMoneyGainPopupWidget::HandleRiseAndFadeFinished()
{
	if (bRemoveFromParentOnFinish)
	{
		RemoveFromParent();
		return;
	}

	SetVisibility(ESlateVisibility::Collapsed);
}
