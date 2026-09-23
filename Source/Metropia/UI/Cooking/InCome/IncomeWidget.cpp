/*
* [260922] WBP_IncomeWidget C++ 부모 클래스 신규 작성: Is Variable 컴포넌트 BindWidget 노출
* [260922] SetMoneyText 추가: Controller가 값을 넣어주면 표시만 하는 View 전용 함수
*/

#include "IncomeWidget.h"

#include "Components/TextBlock.h"

void UIncomeWidget::SetMoneyText(const FText& InText)
{
	if (Text_Value)
	{
		Text_Value->SetText(InText);
	}
}
