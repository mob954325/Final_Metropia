/*
* [260729] PlayConversation 구현. WidgetStack_GameHUDStack에 대화 위젯을 올리고 PlayScene을 호출한다
* [260729] OnConversationFinished에 HandleConversationFinished 연결. 대사가 끝나면 위젯을 비활성화한다
* [260921] 시스템 메뉴와 대화 제어를 컨트롤러로 이동하고 UMG 스택 접근자만 유지
* @date 2026-07-29
* @date 2026-09-21
*/

#include "BaseWidget.h"

UCommonActivatableWidgetStack* UBaseWidget::GetMenuWidgetStack() const
{
	return WidgetStack_MenuStack.Get();
}

UCommonActivatableWidgetStack* UBaseWidget::GetGameHUDWidgetStack() const
{
	return WidgetStack_GameHUDStack.Get();
}
