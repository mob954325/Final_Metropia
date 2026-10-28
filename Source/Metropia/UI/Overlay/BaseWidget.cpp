/*
* [261023] 공통 대화상자 클래스 로드 및 스택 추가 전 메시지와 콜백 초기화
* @date 2026-10-23
* [260729] PlayConversation 구현. WidgetStack_GameHUDStack에 대화 위젯을 올리고 PlayScene을 호출한다
* [260729] OnConversationFinished에 HandleConversationFinished 연결. 대사가 끝나면 위젯을 비활성화한다
* [260921] 시스템 메뉴와 대화 제어를 컨트롤러로 이동하고 UMG 스택 접근자만 유지
* @date 2026-07-29
* @date 2026-09-21
*/

#include "BaseWidget.h"

#include "Metropia/UI/Common/SystemDialog/MetropiaSystemDialogWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

UBaseWidget::UBaseWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SystemDialogClass = TSoftClassPtr<UMetropiaSystemDialogWidget>(FSoftObjectPath(
		TEXT("/Game/Blueprints/UI/Common/SystemDialog/WBP_SystemDialog.WBP_SystemDialog_C")));
}

UMetropiaSystemDialogWidget* UBaseWidget::ShowSystemDialog(UCommonActivatableWidgetStack* InStack,
	const FText& InMessage, FSimpleDelegate InConfirmed, FSimpleDelegate InCancelled)
{
	UClass* DialogClass = SystemDialogClass.LoadSynchronous();
	if (!IsValid(InStack) || !DialogClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("ShowSystemDialog: 스택 또는 대화상자 클래스가 유효하지 않습니다."));
		return nullptr;
	}

	return InStack->AddWidget<UMetropiaSystemDialogWidget>(DialogClass,
		[&](UMetropiaSystemDialogWidget& Dialog)
		{
			Dialog.ConfigureDialog(InMessage, MoveTemp(InConfirmed), MoveTemp(InCancelled));
		});
}

UCommonActivatableWidgetStack* UBaseWidget::GetMenuWidgetStack() const
{
	return WidgetStack_MenuStack.Get();
}

UCommonActivatableWidgetStack* UBaseWidget::GetGameHUDWidgetStack() const
{
	return WidgetStack_GameHUDStack.Get();
}
