/*
* [261030] 장사 종료 시 남은 시간 바 숨김
* @date 2026-10-30
*/

/*
* [261020] 손님 번호에 해당하는 디자이너 고정 주문 위젯 조회
* @date 2026-10-20
*/

/*
* [261001] 수익 위젯의 라벨 전환을 위해 미니게임 시작 상태 전달
* @date 2026-10-01
* [261001] 남은 시간 바의 게이지 비활성화에 맞춰 게이지 갱신 호출 주석 처리
* @date 2026-10-01
*/

/*
* [260922] 수익 BindWidget을 통한 표시 갱신 구현
* [260922] 남은 시간 BindWidget을 통한 표시 갱신 구현
* [260922] 남은 시간 게이지 BindWidget을 통한 표시 갱신 구현
* @date 2026-09-22
* [260923] 주문 프레젠터용 ListView 접근 함수 구현
* @date 2026-09-23
* [260928] NativeConstruct에서 등장 애니메이션(Animation_Intro) 재생
* [260928] 재생 시점을 미니게임 시작(PlayIntroAnimation)으로 옮기고, 그 전까지 Overlay_0·남은 시간 바 숨김
* @date 2026-09-28
*/

#include "CookingMainWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Overlay.h"
#include "Metropia/UI/Cooking/MainOverlay/Order/MetropiaOrderEntryWidget.h"
#include "Metropia/UI/Cooking/InCome/IncomeWidget.h"
#include "Metropia/UI/Cooking/Timer/RemainTimeBar.h"

void UCookingMainWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 디자이너 미리보기에서는 숨기지 않는다.
	if (IsDesignTime())
	{
		return;
	}

	OrdersDefaultVisibility = Overlay_Orders->GetVisibility();
	RemainTimeDefaultVisibility = WBP_RemainTimeBar->GetVisibility();
	Overlay_Orders->SetVisibility(ESlateVisibility::Hidden);
	WBP_RemainTimeBar->SetVisibility(ESlateVisibility::Hidden);
}

void UCookingMainWidget::PlayIntroAnimation()
{
	Overlay_Orders->SetVisibility(OrdersDefaultVisibility);
	WBP_RemainTimeBar->SetVisibility(RemainTimeDefaultVisibility);

	if (Animation_Intro)
	{
		PlayAnimation(Animation_Intro);
	}
}

void UCookingMainWidget::SetIncomeText(const FText& InText, bool bMiniGameStarted)
{
	if (IsValid(WBP_IncomeWidget))
	{
		WBP_IncomeWidget->SetMoneyText(InText, bMiniGameStarted);
	}
}

void UCookingMainWidget::SetIncomeAmount(int32 Amount, bool bMiniGameStarted, int32 PositiveGain)
{
	if (IsValid(WBP_IncomeWidget))
	{
		WBP_IncomeWidget->SetMoneyAmount(Amount, bMiniGameStarted, PositiveGain);
	}
}

void UCookingMainWidget::FinishIncomeFeedback()
{
	if (IsValid(WBP_IncomeWidget))
	{
		WBP_IncomeWidget->FinishFeedback();
	}
}

void UCookingMainWidget::SetRemainTimeText(const FText& InText)
{
	if (IsValid(WBP_RemainTimeBar))
	{
		WBP_RemainTimeBar->SetTimerText(InText);
	}
}

void UCookingMainWidget::HideRemainTime()
{
	if (IsValid(WBP_RemainTimeBar))
	{
		WBP_RemainTimeBar->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UCookingMainWidget::SetRemainTimeProgress(float Progress)
{
	// if (IsValid(WBP_RemainTimeBar))
	// {
	// 	WBP_RemainTimeBar->SetTimerProgress(Progress);
	// }
}

UMetropiaOrderEntryWidget* UCookingMainWidget::GetOrderWidget(int32 CustomerNumber) const
{
	switch (CustomerNumber)
	{
	case 1: return WBP_OrderEntryWidget_1.Get();
	case 2: return WBP_OrderEntryWidget_2.Get();
	case 3: return WBP_OrderEntryWidget_3.Get();
	default: return nullptr;
	}
}
