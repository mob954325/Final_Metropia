/*
* [260922] 수익 BindWidget을 통한 표시 갱신 구현
* [260922] 남은 시간 BindWidget을 통한 표시 갱신 구현
* [260922] 남은 시간 게이지 BindWidget을 통한 표시 갱신 구현
* @date 2026-09-22
* [260923] 주문 프레젠터용 ListView 접근 함수 구현
* @date 2026-09-23
*/

#include "CookingMainWidget.h"

#include "CommonListView.h"
#include "Metropia/UI/Cooking/InCome/IncomeWidget.h"
#include "Metropia/UI/Cooking/Timer/RemainTimeBar.h"

void UCookingMainWidget::SetIncomeText(const FText& InText)
{
	if (IsValid(WBP_IncomeWidget))
	{
		WBP_IncomeWidget->SetMoneyText(InText);
	}
}

void UCookingMainWidget::SetRemainTimeText(const FText& InText)
{
	if (IsValid(WBP_RemainTimeBar))
	{
		WBP_RemainTimeBar->SetTimerText(InText);
	}
}

void UCookingMainWidget::SetRemainTimeProgress(float Progress)
{
	if (IsValid(WBP_RemainTimeBar))
	{
		WBP_RemainTimeBar->SetTimerProgress(Progress);
	}
}

UCommonListView* UCookingMainWidget::GetOrdersListView() const
{
	return CommonListView_Orders.Get();
}
