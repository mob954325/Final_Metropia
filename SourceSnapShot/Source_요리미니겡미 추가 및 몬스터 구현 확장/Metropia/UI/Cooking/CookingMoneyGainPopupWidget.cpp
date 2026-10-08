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

	// RiseAndFade가 없으면 HandleRiseAndFadeFinished가 걸릴 일도 없어 이 위젯을 다시
	// 숨길 방법이 없다. 그러니 애니메이션이 없는 경우엔 아예 보이지 않는 채로 끝낸다 —
	// 켠 채로 방치하면 직전 서빙 금액이 테이블 위에 눌러붙는다(KAN-423 리뷰).
	if (!IsValid(RiseAndFade))
	{
		return;
	}

	// 켜는 책임을 여기로 옮겼다. 예전엔 호출부(CompleteServing)가 먼저 켜고 이 함수는
	// 끄는 쪽만 맡았는데, Amount<=0 등으로 애니메이션이 재생되지 않으면 아무도 끄지
	// 않아 이전 값이 그대로 남았다. 이제 두 가드를 통과한 뒤에만 보이게 해 켜는
	// 주체와 끄는 주체(HandleRiseAndFadeFinished)를 한 객체로 모은다.
	SetVisibility(ESlateVisibility::HitTestInvisible);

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
