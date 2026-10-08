/*
* [261001] 시간 텍스트 갱신만 유지하고 게이지 관련 include와 동작 주석 처리
* @date 2026-10-01
*/

/*
* [260922] WBP_RemainTimeBar C++ 부모 클래스 신규 작성: Is Variable 컴포넌트 BindWidget 노출
* [260922] 타이머 텍스트 널 검사 및 const 참조 적용
* [260922] 남은 시간 비율을 게이지바에 반영하는 함수 추가
* @date 2026-09-22
*/

#include "RemainTimeBar.h"

#include "Components/TextBlock.h"
// #include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
// #include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"

void URemainTimeBar::SetTimerText(const FText& Text)
{
	if (IsValid(TextBlock_Time))
	{
		TextBlock_Time->SetText(Text);
	}
}

// void URemainTimeBar::SetTimerProgress(float Progress)
// {
// 	if (IsValid(GuageBar_Remain))
// 	{
// 		GuageBar_Remain->SetValue(FMath::Clamp(Progress, 0.0f, 1.0f));
// 	}
// }

// UMetropiaGuageBar* URemainTimeBar::GetGuageBar_Remain()
// {
// 	if (GuageBar_Remain)
// 		return GuageBar_Remain.Get();
//
// 	UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("GetGuageBar_Remain::GuageBar_Remain Not Exist!!"));
// 	return nullptr;
// }
