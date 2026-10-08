/*
* [261001] 미니게임 시작 상태에 따라 편집 가능한 라벨 문구 적용
* @date 2026-10-01
* [260922] WBP_IncomeWidget C++ 부모 클래스 신규 작성: Is Variable 컴포넌트 BindWidget 노출
* [260922] SetMoneyText 추가: Controller가 값을 넣어주면 표시만 하는 View 전용 함수
*/

#include "IncomeWidget.h"

#include "Components/TextBlock.h"

void UIncomeWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	UpdateLabel();
}

void UIncomeWidget::SetMoneyText(const FText& InText, bool bInMiniGameStarted)
{
	bMiniGameStarted = bInMiniGameStarted;
	UpdateLabel();

	if (Text_Value)
	{
		Text_Value->SetText(InText);
	}
}

void UIncomeWidget::UpdateLabel()
{
	if (Text_Label)
	{
		Text_Label->SetText(bMiniGameStarted ? AfterMiniGameLabel : BeforeMiniGameLabel);
	}
}
