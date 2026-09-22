/*
* [260921] 시스템 위젯 컨트롤러 헤더 경로를 통일
* @date 2026-09-21
*/

#include "TitleMainWidget.h"

#include "CommonActivatableWidget.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UTitleMainWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 타이틀 로고 추가
	if (IsValid(TitleLogoWidget))
	{
		WidgetStack_MenuStack->AddWidget(TitleLogoWidget);
	}
	else
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("NativeConstruct::TitleLogoWidget Not Found!!"));
	}

	// 인풋모드 변경
	if (UMetropiaSystemWidgetController* PC =
		UMetropiaWidgetFunctionLibrary::GetWidgetControllerComponent(GetOwningPlayer()))
	{
		PC->SetInputMode(EMetropiaInputMode::UIOnly);
	}
}
